// Renderer: shadows and the passes that make one picture.

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

#include "core/math.h"
#include "render/environment.h"
#include "render/device.h"
#include "render/gpu.h"
#include "render/mesh.h"
#include "render/renderer.h"

// ---- shadows ---------------------------------------------------------------
mat4 Renderer::sunView(vec3 ctr, vec3 sn, float r) {
  const float D = r > 300 ? 2200.f : 420.f;
  mat4 L = mLook(ctr + sn * D, ctr, {0, 1, 0});
  float tx = 2 * r / SM;
  vec3 o = xform(L, {0, 0, 0});
  L.m[12] -= fmodf(o.x, tx);
  L.m[13] -= fmodf(o.y, tx);
  return mOrtho(-r, r, -r, r, 1, D * 2 + 60) * L;
}

void Renderer::cast(const mat4 &vp, bool still_, const std::vector<Batch> *moving, float fine) {
  Cull cu(vp, false);
  static std::vector<const GpuMesh *> dy;
  dy = {&dyn, &bodies.mesh};
  for (int k = 0; k < 2; k++) {
    if (k ? !moving : !still_) continue;
    see(cu, k ? dy : statics, {0, 0, 0}, 0, k ? 0 : fine);
    for (int cut = 0; cut < 2; cut++) {
      Prog &p = cut ? depthCut : depth;
      p.use();
      p.m("uVP", vp);
      p.f("uGust", gTime);
      for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_CUT})
        if ((f == FM_CUT) == (cut == 1)) {
          dev::state({dev::SOLID, true, true, solidSides(f, false), true});
          play(f);
          if (k) play(*moving, f);
        }
    }
  }
}

// ---- profiling, and the resolution the main loop should use ----------------
void Renderer::clockStart() {
  if (tqTurn = (tqTurn + 1) & 3; tqTurn) return;
  if (float ms = 0; tq[tqAt].read(ms) && ms > .05f && ms < 400) {
    gpuMs = gpuMs == 0 ? ms : lerp(gpuMs, ms, .2f);
    pace();
  }
  tq[tqAt].start();
}

void Renderer::clockStop() {
  if (tqTurn) return;
  tq[tqAt].stop();
  tqAt = (tqAt + 1) & 3;
}

void Renderer::pace() {
  if (fixed) {
    scale = 1;
    lite = false;
    return;
  }
  if (dozing) calm = 0;
  if (++calm < 12) return;
  float s = scale;
  if (gpuMs > budget) {
    if (scale > .55f)
      s = std::max(.55f, scale * .88f);
    else if (!lite && gpuMs > budget * 1.1f) {
      lite = true;
      calm = 0;
    }
  } else if (gpuMs < budget * .62f && calm > 60) {
    if (scale < 1)
      s = std::min(1.f, scale / .88f);
    else if (lite && gpuMs < budget * .3f) {
      lite = false;
      calm = 0;
    }
  }
  if (s != scale) {
    gpuMs *= s * s / (scale * scale);
    scale = s;
    calm = 0;
  }
}

static const float REACH[Renderer::CASC] = {12, 48, 175, 760};  // metres from the middle of each shadow map to its edges

float Renderer::TX(int c) const {
  const float crude = lite ? 6.f : 3.f;
  return REACH[c] / SM * crude;
}


void Renderer::render(const View &v, vec3 focus, const dev::Surface &out) {
  clockStart();
  mat4 P = mPersp(v.fov, (float)W / H, nearZ, farZ);
  const vec3 fwd = norm(v.at - v.eye), upv = v.roll != 0 ? qrot(qaxis(fwd, v.roll), v.up) : v.up;
  const mat4 Vm = facing(v), VP = P * Vm;
  environment();
  lampLights(v.eye);
  airLights(v.eye, fwd);
  gridLights(v.eye);
  lights.clear();
  sortInsts();
  const bool lit = sunCol.y > .002f;
  bool redo[CASC] = {true, false, false, false};
  planShadows(v, focus, fwd, lit, redo);
  const bool raining = gEnv.rain > .02f || gEnv.wet > .02f;
  vec3 ra{floorf(v.eye.x / 10) * 10, 0, floorf(v.eye.z / 10) * 10};
  fr.rainM = mOrtho(-45, 45, -45, 45, 1, 460) * mLook(ra + vec3{0, 420, 0}, ra, {0, 0, -1});
  fr.rainP = {fr.envA.x * smooth(.2f, .45f, v.vhs) * .9f, 0, 0, 0};
  plane = mirrorPlane(v.eye, fwd);
  int rc[4];
  const bool mirror = mirrorRect(VP, v.eye, rc) && !lite;
  mat4 M;
  M.m[5] = -1;
  M.m[13] = 2 * plane;
  mat4 RVP = P * Vm * M;
  vec3 rcam{v.eye.x, 2 * plane - v.eye.y, v.eye.z};
  const float px = 2 * tanf(v.fov * .5f) / H * (lite ? 2.8f : 1.6f);
  const Cull view(VP, true);
  if (!hung) hang(view, VP, v.eye);
  hung = false;
  std::vector<Batch> inMain = pick(view, v.eye, px, 0, 1e9f, &veil, 0), inMirror, inSh[3], inThin[3];
  bool any = false;
  for (auto &q : insts) any |= q.thin > 0;
  if (any)
    for (int k = 0; k < 3; k++) inThin[k] = pick(view, v.eye, px, 0, 1e9f, nullptr, k + 1);
  if (mirror) inMirror = pick(Cull(RVP, true), rcam, px * 3, 0, 130);
  if (lit)
    for (int c = 0; c < 3; c++) inSh[c] = pick(Cull(fr.sh[c], false), v.eye, c ? .004f : 0.f, TX(c));
  upload();
  bodies.make();

  drawShadows(lit, redo, inSh, raining, ra);

  if (!parts.empty()) dev::writeBuffer(partVb, parts.data(), parts.size() * sizeof(PartV), true);
  all = statics;
  all.push_back(&dyn);
  all.push_back(&bodies.mesh);
  for (auto &q : fades)
    if (!q.rest) all.erase(std::find(all.begin(), all.end(), q.m));
  if (mirror) drawMirror(RVP, rcam, rc, px, inMirror);
  mainView(v, VP, view, px, inMain, inThin, any);
  // post
  vec3 sp = v.eye + sun * 100.f;
  const float *m = VP.m;
  float cw = m[3] * sp.x + m[7] * sp.y + m[11] * sp.z + m[15];
  vec3 c = xform(VP, sp);
  vec3 ss{0, 0, 0};
  if (cw > 0 && sunCol.x > .3f) ss = {c.x / cw * .5f + .5f, c.y / cw * .5f + .5f, sat(dot(fwd, sun) * 2.f - .4f) * sat(sunCol.x)};
  dev::state({});
  dev::onto(zT.fb);
  linz.use();
  dev::texture(TU_C, msDep);
  linz.m("uP", P);
  dev::drawBare(3);
  dev::texture(TU_B, zT.tex);
  dev::texture(TU_A, hdr.tex);
  reflectionsAndBeams(v, VP, fwd, upv, raining);
  adapt(v);
  occlusion(v, P, ss);
  glow();
  grade(v, ss, out);
  clockStop();
}

// which shadow maps need work: the sun moves in steps of a thirtieth of a degree, the big maps take turns
void Renderer::planShadows(const View &v, vec3 focus, vec3 fwd, bool lit, bool *redo) {
  static const float SNAP[CASC] = {0, 8, 24, 110};
  static const int WAIT[CASC] = {0, 0, 14, 45};
  vec3 ls = norm(vec3{sun.x, std::max(sun.y, .055f), sun.z});
  if (len(ls - shSun) > .0005f) shSun = ls;
  int budget = 1;
  for (int c = 0; c < CASC; c++) {
    Casc &k = cs[c];
    float g = SNAP[c];
    vec3 a = c == 0 ? focus : v.eye + flat(fwd) * (c == 1 ? 16.f : c == 2 ? 40.f : 0.f);
    if (c) a = {floorf(a.x / g + .5f) * g, c == 1 ? floorf(a.y / 6) * 6 : 0.f, floorf(a.z / g + .5f) * g};
    k.age++;
    bool moved = len(a - k.at) > .01f, far = len(a - k.at) > REACH[c] * .4f;
    if (c) {
      redo[c] = lit && (far || ((moved || k.ver != statVer || len(k.sun - shSun) > 1e-6f) && k.age > WAIT[c]));
      if (c >= 2 && redo[c] && !far && budget-- <= 0) redo[c] = false;
    }
    if (redo[c]) {
      k.at = a;
      k.sun = shSun;
      k.ver = statVer;
      k.age = 0;
      k.M = sunView(a, shSun, REACH[c]);
    }
    fr.sh[c] = k.M;
  }
}

void Renderer::upload() {
  dev::writeBuffer(ivb, iv.data(), iv.size() * sizeof(InstV), true);
  if (defN) dev::writeTexture(defTex, LN + 1, defN, defs.data());
  defN = 0;
  dev::writeBuffer(ubo, &fr, sizeof fr, true);
  dev::uniforms(ubo);
  dev::texture(TU_DEF, defTex);
  dev::texture(TU_NOISE, noise);
  dev::texture(TU_ATLAS, atlas);
  dev::texture(TU_WEAR, wear);
  dev::texture(TU_WAVE, wave);
  dev::texture(TU_LEAF, leaf);
  dev::texture(TU_SURF, surf);
  dev::texture(TU_SURFN, surfN);
  dev::texture(TU_WORDS, words);
  dev::texture(TU_LDAT, lDat);
  dev::texture(TU_LIDX, lIdx);
  dev::texture(TU_REFL, noise);
}

void Renderer::drawShadows(bool lit, const bool *redo, const std::vector<Batch> *inSh, bool raining, vec3 ra) {
  dev::noTexture(TU_SHADOW);
  if (lit)
    for (int c = 0; c < CASC; c++) {
      const mat4 &M_ = fr.sh[c];
      if (c == 0 || c == 3) {
        if (!redo[c]) continue;
        dev::onto(smFb[c]);
        dev::clear(false, true, 1);
        cast(M_, true, c ? nullptr : &inSh[0], TX(c));
        continue;
      }
      if (redo[c]) {
        dev::onto(keepFb[c - 1]);
        dev::clear(false, true, 1);
        cast(M_, true, nullptr, TX(c));
      }
      if (c == 2 && !redo[2] && (farTurn = !farTurn)) continue;  // what moves more than fifty metres away may do so every other picture
      dev::copy(keepFb[c - 1], smFb[c], true);
      dev::onto(smFb[c]);
      cast(M_, false, &inSh[c], 0);
    }
  if (raining && (len(ra - roofAt) > .1f || roofVer != statVer)) {
    roofAt = ra;
    roofVer = statVer;
    dev::onto(roofFb);
    dev::clear(false, true, 1);
    cast(fr.rainM, true, nullptr, .6f);
  }  // what shelters the ground from the rain
  dev::texture(TU_SHADOW, smTex);
  dev::texture(TU_E, roofTex);
}

void Renderer::drawParts(const mat4 &vp, vec3 cam, float w, float h) {
  if (parts.empty()) return;
  common(part, cam, w, h);
  part.m("uVP", vp);
  static const dev::Layout L = dev::makeLayout({{0, 4, dev::F32, 0}, {1, 4, dev::U8, 16}, {2, 2, dev::F32, 20}, {3, 2, dev::F32, 28}}, sizeof(PartV));
  dev::vertices(L, partVb);
  dev::draw(0, (int)parts.size());
}

void Renderer::drawSky(const mat4 &vp, vec3 cam, float w, float h) {
  common(sky, cam, w, h);
  sky.m("uIVP", mInv(vp));
  dev::state({dev::SOLID, true});
  dev::drawBare(3);
}

void Renderer::opaque(Prog *pr, const mat4 &vp, vec3 cam, float w, float h, const std::vector<Batch> &b, uint8_t samples) {
  for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_GROUND, (int)FM_CUT}) {
    dev::State s{f == FM_CUT ? dev::CUT : dev::SOLID, true, true, solidSides(f, pr == low)};
    s.clip = pr == low;
    s.alphaCover = f == FM_CUT && pr == scene;
    s.samples = samples;
    dev::state(s);
    Prog &p = pr[f];
    common(p, cam, w, h);
    p.m("uVP", vp);
    p.f("uPlane", plane);
    p.f("uGust", gTime);
    play(f);
    play(b, f);
  }
}

// mirrored scene for the puddles; only the part of the screen that shows them is worth drawing
void Renderer::drawMirror(const mat4 &RVP, vec3 rcam, const int *rc, float px, const std::vector<Batch> &inMirror) {
  dev::onto(refl.fb);
  dev::window(rc[0], rc[1], rc[2], rc[3]);
  dev::clear(true, true);
  see(Cull(RVP, true), all, rcam, px * 3, 0, 260);
  float w = (float)refl.w, h = (float)refl.h;
  opaque(low, RVP, rcam, w, h, inMirror);
  drawSky(RVP, rcam, w, h);
  dev::state({dev::LAYER, true});
  drawParts(RVP, rcam, w, h);
  dev::anywhere();
  dev::texture(TU_REFL, refl.tex);
}

void Renderer::mainView(const View &v, const mat4 &VP, const Cull &view, float px, const std::vector<Batch> &inMain, const std::vector<Batch> *inThin,
                        bool any) {
  const float fw = (float)W, fh = (float)H;
  dev::onto(msFb);
  dev::clear(true, true);
  see(view, all, v.eye, px, 0, 1e9f, &veil);
  // First only the distances, which costs little: afterwards each pixel is painted once and not again for every wall behind it. Not for what has holes.
  depth.use();
  depth.m("uVP", VP);
  depth.f("uGust", gTime);
  for (int f : {(int)FM_WALL, (int)FM_BASE, (int)FM_RICH, (int)FM_GROUND}) {
    dev::state({dev::SOLID, true, true, solidSides(f, false)});
    play(f);
    play(inMain, f);
  }
  opaque(scene, VP, v.eye, fw, fh, inMain);
  for (auto &q : fades) {
    static const uint8_t some[] = {0, 1, 9, 11, 15};
    const uint8_t b = some[(int)(q.k * 4 + .5f)];
    see(view, {q.m}, v.eye, px, 0, 1e9f, &veil);
    opaque(scene, VP, v.eye, fw, fh, {}, q.rest ? 15 & ~b : b);
  }
  auto thinly = [&](const std::function<void(const std::vector<Batch> &, uint8_t)> &draw) {
    static const uint8_t some[] = {11, 9, 1};
    if (!any) return;
    for (int k = 0; k < 3; k++)
      if (!inThin[k].empty()) draw(inThin[k], some[k]);
  };
  thinly([&](const std::vector<Batch> &b, uint8_t samples) {
    see(view, {}, v.eye, px);
    opaque(scene, VP, v.eye, fw, fh, b, samples);
  });
  drawSky(VP, v.eye, fw, fh);
  dev::State glass{dev::GLASS, true};
  dev::state(glass);
  see(view, glassy, v.eye, px, 0, 1e9f, &veil);
  common(scene[FM_PANE], v.eye, fw, fh);
  scene[FM_PANE].m("uVP", VP);
  play(FM_PANE);
  play(inMain, FM_PANE);
  thinly([&](const std::vector<Batch> &b, uint8_t samples) {
    glass.samples = samples;
    dev::state(glass);
    play(b, FM_PANE);
  });
  dev::state({dev::SMOKE, true});
  drawParts(VP, v.eye, fw, fh);
  if (gEnv.rain > .02f) {
    common(rainP, v.eye, fw, fh);
    rainP.m("uVP", VP);
    dev::drawBare(6 * 14000);
  }
  dev::copy(msFb, hdr.fb, false);
}

void Renderer::reflectionsAndBeams(const View &v, const mat4 &VP, vec3 fwd, vec3 upv, bool raining) {
  const bool river = v.eye.x < -150 || v.eye.x > 1500 || v.eye.y > 25;
  const float th = tanf(v.fov * .5f);
  const vec3 rt = norm(cross(fwd, upv)), rgt = rt * (th * W / H), top = cross(rt, fwd) * th;
  auto rays = [&](Prog &p) {
    p.v3("uFwd", fwd);
    p.v3("uRight", rgt);
    p.v3("uUp", top);
  };
  if (screenMirrors && (raining || ((river || fr.envA.x > .05f) && !lite))) {  // wet streets, open water and, after dark, polished asphalt mirror what is on the screen
    dev::makeLevels(hdr.tex);
    dev::state({});
    dev::onto(ssrT.fb);
    common(ssr, v.eye, (float)ssrT.w, (float)ssrT.h);
    ssr.m("uVP", VP);
    rays(ssr);
    dev::drawBare(3);
    dev::onto(hdr.fb);
    dev::texture(TU_D, ssrT.tex);
    ssrMix.use();
    dev::state({dev::MIRROR});
    dev::readOwn();  // the alpha of the very pixel it paints on
    dev::drawBare(3);
  }
  if (!air_.empty() && !lite) {
    dev::state({});
    dev::onto(airT.fb);
    common(air, v.eye, (float)airT.w, (float)airT.h);
    rays(air);
    air.v4("uL", air_.data(), (int)air_.size());
    air.i("uN", (int)air_.size() / 3);
    air.f("uDens", .010f + .018f * fr.envA.z + .10f * sat(gEnv.fog));
    dev::drawBare(3);
    dev::onto(hdr.fb);
    dev::texture(TU_A, airT.tex);
    copy.use();
    dev::state({dev::LIGHT});
    dev::drawBare(3);
    dev::texture(TU_A, hdr.tex);
  }
}

void Renderer::adapt(const View &v) {
  const bool cut = len(v.eye - lastEye) > 12 || fabsf(gEnv.hour - lastHour) > .2f;
  const float dt = clampf(gTime - lastT, 0, .1f);
  lastEye = v.eye;
  lastHour = gEnv.hour;
  lastT = gTime;
  dev::onto(eyeT.fb);
  common(meter, v.eye, 1, 1);
  meter.f("uRate", cut ? 1.f : 1 - expf(-1.4f * dt));
  dev::state({cut ? dev::SOLID : dev::EASE});
  dev::drawBare(3);
  dev::texture(TU_METER, eyeT.tex);
}

void Renderer::occlusion(const View &v, const mat4 &P, vec3 ss) {
  dev::state({});
  dev::onto(aoT.fb);
  common(ao, v.eye, (float)aoT.w, (float)aoT.h);
  ao.m("uP", P);
  dev::drawBare(3);
  dev::onto(aoB.fb);
  common(blur, v.eye, (float)aoT.w, (float)aoT.h);
  dev::texture(TU_A, aoT.tex);
  blur.v3("uSunS", ss);
  dev::drawBare(3);
}

void Renderer::glow() {
  dev::state({});
  down.use();
  for (int i = 0; i < BL; i++) {
    dev::onto(bloom[i].fb);
    dev::texture(TU_A, i ? bloom[i - 1].tex : hdr.tex);
    down.f("uFirst", i ? 0 : 1);
    dev::drawBare(3);
  }
  up.use();
  dev::state({dev::GLOW});
  for (int i = BL - 1; i > 0; i--) {
    dev::onto(bloom[i - 1].fb);
    dev::texture(TU_A, bloom[i].tex);
    dev::drawBare(3);
  }
}

void Renderer::grade(const View &v, vec3 ss, const dev::Surface &out) {
  dev::state({});
  dev::onto(out);
  common(post, v.eye, (float)out.w, (float)out.h);
  dev::texture(TU_A, hdr.tex);
  dev::texture(TU_D, bloom[0].tex);
  dev::texture(TU_E, aoB.tex);
  post.v3("uSunS", ss);
  post.f("uVhs", v.vhs);
  post.f("uDof", v.dof);
  post.f("uFocus", v.focus);
  post.f("uFade", v.fade);
  post.f("uSat", v.sat);
  post.f("uNear", nearZ);
  post.f("uFar", farZ);
  dev::drawBare(3);
}
