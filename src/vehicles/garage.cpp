#include "vehicles/garage.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "characters/poses.h"
#include "vehicles/car_build.h"
#include "vehicles/car_file.h"
#include "world/world.h"

// ---- wheels ----
enum WheelStyle { WS_COVER, WS_POLICE, WS_FIVE, WS_MULTI, WS_AERO, WS_MUSCLE, WS_EXOTIC, WS_SIX, WS_TRUCK, WS_LIMO, WS_BUS, WS_N };
// Centred on the hub, outer face towards +z. lod 0 near, 1 middle, 2 near but spinning too fast to see the spokes.
static void buildWheel(Mesh &o, float R_, float W, int st, int lod) {
  static const float ra[WS_N] = {.60f, .60f, .64f, .66f, .60f, .60f, .70f, .62f, .56f, .60f, .60f};
  const float rr = R_ * ra[st], h = W * .5f;
  Pen k(&o);
  k.hy = 0;
  MB &m = k.m;
  const bool mid = lod == 1;
  const Finish alloy = S(0xb6bbc0, M_METAL, .26f, 0, .88f), chr = S(0xd2d6da, M_METAL, .12f, 0, .97f), dk = S(0x0b0c0d, M_PLAIN, .95f);
  m.st = S(0x18181a, M_RUBBER, .9f);
  static const vec2 full[] = {{0, -.86f},     {.35f, -1.02f}, {.86f, -.98f}, {.975f, -.86f}, {1, -.66f},    {1, -.36f}, {.955f, -.33f},
                              {.955f, -.27f}, {1, -.24f},     {1, .24f},     {.955f, .27f},  {.955f, .33f}, {1, .36f},  {1, .66f},
                              {.975f, .86f},  {.86f, .98f},   {.35f, 1.02f}, {.06f, .95f},   {0, .86f}},
                    few[] = {{0, -.86f}, {.9f, -.95f}, {1, -.6f}, {1, .6f}, {.9f, .95f}, {.3f, 1}, {0, .86f}};
  const vec2 *pr = mid ? few : full;
  int np = mid ? 7 : 19, seg = mid ? 14 : 44;
  std::vector<vec2> pv(pr, pr + np);
  auto tyre = [&](float a, float j) {
    int i = std::max(0, std::min(np - 2, (int)j));
    float f = j - i;
    vec2 p = pv[i] + (pv[i + 1] - pv[i]) * f;
    float r = lerp(rr, R_, p.x);
    if (!mid && fabsf(p.y) > .5f && fabsf(p.y) < .9f && p.x > .9f) r -= ((int)(a / TAU * seg + .5f) & 1) ? R_ * .018f : 0;
    return vec3{cosf(a) * r, sinf(a) * r, p.y * h};
  };
  Cuts V;
  for (int i = 0; i < np; i++) V.push_back((float)i);
  k.grid(lin(0, TAU, seg), V, tyre);
  if (st == WS_LIMO) {
    m.st = S(0xe6e4dc, M_PLAIN, .8f);
    k.turn({0, 0, 0}, {0, 0, 1}, {{lerp(rr, R_, .62f), h * 1.012f}, {lerp(rr, R_, .28f), h * 1.03f}}, seg);
  }
  if (st == WS_MUSCLE && !mid) {
    m.st = S(0xd8d6ce, M_PLAIN, .8f);
    for (int e = 0; e < 2; e++)
      for (int i = 0; i < 7; i++) {
        float a = e * PI + .7f + i * .15f, r = lerp(rr, R_, .55f);
        mat4 X = m.X;
        m.X = mTrans({cosf(a) * r, sinf(a) * r, h * 1.025f}) * mQuat(qaxis({0, 0, 1}, a));
        m.box({0, 0, 0}, {.013f, i % 3 == 1 ? .005f : .008f, .001f});
        if (i % 2) m.box({.009f, .003f, 0}, {.004f, .011f, .001f});
        m.X = X;
      }
  }
  auto turn = [&](Tab p, int s_) { k.turn({0, 0, 0}, {0, 0, 1}, p, s_); };
  Finish face = st == WS_POLICE                    ? S(0x1a1b1d, M_METAL, .5f, 0, .2f)
                : st == WS_TRUCK                   ? S(0xd8d8d2, M_PLAIN, .5f)
                : st == WS_LIMO || st == WS_MUSCLE ? chr
                                                   : alloy;
  if (mid) {
    bool sp = st == WS_FIVE || st == WS_EXOTIC || st == WS_SIX || st == WS_MUSCLE || st == WS_MULTI;
    m.st = face;
    turn({{rr, h * .86f}, {rr * .88f, h * .62f}, {rr * .30f, h * .62f}, {.0005f, h * .70f}}, 14);
    if (sp) {
      m.st = dk;
      int c = st == WS_SIX ? 6 : 5;
      for (int i = 0; i < c; i++) {
        float a = TAU * i / c, w = .42f;
        vec3 a0{cosf(a - w) * rr * .84f, sinf(a - w) * rr * .84f, h * .66f}, a1{cosf(a + w) * rr * .84f, sinf(a + w) * rr * .84f, h * .66f},
            b{cosf(a) * rr * .36f, sinf(a) * rr * .36f, h * .66f};
        vec3 nz{0, 0, 1};
        uint32_t v = m.vert(a0, nz, {0, 0});
        m.vert(a1, nz, {0, 0});
        m.vert(b, nz, {0, 0});
        m.tri(v, v + 1, v + 2);
      }
    }
    return;
  }
  m.st = face;
  turn({{rr, h * .86f}, {rr + .004f, h * .92f}, {rr - .004f, h * .93f}, {rr - .014f, h * .84f}, {rr - .02f, h * .3f}, {rr - .02f, -h * .5f}}, 32);
  m.st = dk;
  turn({{rr - .02f, -h * .15f}, {.001f, -h * .15f}}, 16);
  auto spoke = [&](float a, float r0, float r1, float w0, float w1, float z0, float z1, float th, float bend = 0) {
    k.grid({0, .35f, .7f, 1}, {-1, -.62f, .62f, 1}, [&](float t, float c) {
      float r = lerp(r0, r1, t), w = lerp(w0, w1, t) * c, z = lerp(z0, z1, t * t) - (fabsf(c) > .63f ? th * (fabsf(c) - .62f) / .38f : 0);
      float b = a + bend * t;
      vec3 e{cosf(b), sinf(b), 0}, f{-sinf(b), cosf(b), 0};
      return e * r + f * w + vec3{0, 0, z};
    });
  };
  auto lugs = [&](int c, float r, float z, float s_) {
    m.st = chr;
    for (int i = 0; i < c; i++) {
      float a = TAU * (i + .5f) / c;
      vec3 p{cosf(a) * r, sinf(a) * r, z};
      m.cyl(p, p + vec3{0, 0, .014f}, s_, s_ * .8f, 6);
    }
  };
  auto hub = [&](float r, float z, Finish f) {
    m.st = f;
    turn({{r, z - .05f}, {r, z - .004f}, {r * .92f, z}, {r * .5f, z + .004f}, {.001f, z + .005f}}, 16);
  };
  auto rotor = [&] {
    m.st = S(0x8a8c8e, M_METAL, .35f, 0, .8f);
    turn({{rr * .80f, h * .02f}, {rr * .80f, h * .10f}, {rr * .35f, h * .10f}}, 24);
  };
  if (lod == 2) {
    m.st = S(face.col * .55f, face.mat, .5f, 0, face.param * .7f);
    turn({{rr - .016f, h * .55f}, {rr * .8f, h * .50f}, {rr * .34f, h * .52f}}, 24);
    hub(rr * .34f, h * .60f, face);
    return;
  }
  switch (st) {
    case WS_COVER:
      m.st = alloy;
      turn({{rr - .008f, h * .84f},
            {rr * .90f, h * .90f},
            {rr * .80f, h * .80f},
            {rr * .46f, h * .86f},
            {rr * .40f, h * .98f},
            {rr * .30f, h * 1.02f},
            {.001f, h * 1.04f}},
           32);
      m.st = S(0x2a2c2f, M_PLAIN, .7f);
      for (int i = 0; i < 16; i++) {
        float a = TAU * i / 16;
        mat4 X = m.X;
        m.X = mQuat(qaxis({0, 0, 1}, a));
        m.quad({rr * .52f, -.010f, h * .862f}, {rr * .74f, -.015f, h * .828f}, {rr * .74f, .015f, h * .828f}, {rr * .52f, .010f, h * .862f});
        m.X = X;
      }
      break;
    case WS_AERO:
      m.st = S(0x9ea4a9, M_METAL, .34f, 0, .7f);
      turn({{rr - .008f, h * .84f}, {rr * .92f, h * .92f}, {rr * .5f, h * .98f}, {.001f, h * 1.04f}}, 32);
      m.st = S(0x222427, M_PLAIN, .7f);
      for (int i = 0; i < 8; i++) {
        mat4 X = m.X;
        m.X = mQuat(qaxis({0, 0, 1}, TAU * i / 8));
        m.quad({rr * .42f, -.018f, h * .995f}, {rr * .86f, .012f, h * .942f}, {rr * .84f, .046f, h * .945f}, {rr * .44f, .004f, h * .995f});
        m.X = X;
      }
      break;
    case WS_POLICE:
    case WS_TRUCK:
    case WS_BUS: {
      bool big = st != WS_POLICE;
      float zc = big ? h * .20f : h * .62f;
      m.st = st == WS_BUS ? S(0xb8bcc0, M_METAL, .34f, 0, .8f) : face;
      turn({{rr - .018f, h * .55f}, {rr * .84f, big ? h * .10f : h * .42f}, {rr * .66f, zc}, {rr * .30f, zc}, {rr * .28f, zc + .01f}}, 32);
      m.st = dk;
      int c = big ? 8 : 10;
      for (int i = 0; i < c; i++) {
        float a = TAU * i / c, r = rr * .75f;
        vec3 p{cosf(a) * r, sinf(a) * r, (big ? h * .10f : h * .42f) * .5f + zc * .5f + .003f};
        m.cyl(p, p + vec3{0, 0, .003f}, rr * .075f, rr * .075f, 8);
      }
      if (big) {
        lugs(8, rr * .47f, zc, .013f);
        hub(rr * .26f, zc + .09f, S(st == WS_BUS ? 0x9aa0a4 : 0x5a3a2a, M_METAL, .4f, 0, .6f));
      } else {
        m.st = chr;
        turn({{rr * .46f, zc}, {rr * .42f, zc + .022f}, {rr * .25f, zc + .035f}, {.001f, zc + .038f}}, 20);
      }
      break;
    }
    case WS_FIVE:
    case WS_SIX:
      rotor();
      m.st = face;
      for (int i = 0; i < (st == WS_SIX ? 6 : 5); i++)
        spoke(TAU * i / (st == WS_SIX ? 6 : 5), rr * .18f, rr - .012f, rr * (st == WS_SIX ? .15f : .17f), rr * (st == WS_SIX ? .17f : .20f), h * .78f, h * .82f,
              .035f);
      lugs(5, rr * .30f, h * .76f, .011f);
      hub(rr * .20f, h * .84f, S(0x6d7276, M_METAL, .4f, 0, .7f));
      break;
    case WS_MULTI:
    case WS_LIMO:
      rotor();
      m.st = face;
      for (int i = 0; i < 14; i++) spoke(TAU * i / 14, rr * .22f, rr - .012f, rr * .05f, rr * .07f, h * .74f, h * .82f, .03f);
      hub(rr * .27f, h * .84f, face);
      break;
    case WS_MUSCLE:
      rotor();
      m.st = S(0x55595d, M_METAL, .4f, 0, .6f);
      for (int i = 0; i < 5; i++) spoke(TAU * i / 5, rr * .16f, rr * .86f, rr * .12f, rr * .21f, h * .56f, h * .38f, .04f);
      lugs(5, rr * .27f, h * .54f, .012f);
      hub(rr * .17f, h * .70f, chr);
      break;
    case WS_EXOTIC:
      rotor();
      m.st = S(0x9a9ea3, M_METAL, .22f, 0, .92f);
      for (int i = 0; i < 10; i++)
        spoke(TAU * (i / 2) / 5 + (i & 1 ? .17f : -.17f), rr * .20f, rr - .010f, rr * .055f, rr * .065f, h * .52f, h * .84f, .03f, i & 1 ? .06f : -.06f);
      lugs(5, rr * .24f, h * .52f, .010f);
      hub(rr * .15f, h * .60f, S(0x1c1d20, M_METAL, .3f, 0, .5f));
      break;
    default:
      break;
  }
}
void CarArt::wheelsFor(int k, std::vector<int> &w) {
  static const std::vector<int> t[] = {{WS_COVER, WS_POLICE},
                                       {WS_FIVE, WS_AERO, WS_MULTI},
                                       {WS_AERO, WS_FIVE, WS_MULTI},
                                       {WS_EXOTIC, WS_FIVE},
                                       {WS_MUSCLE, WS_FIVE},
                                       {WS_SIX, WS_FIVE},
                                       {WS_LIMO},
                                       {WS_POLICE},
                                       {WS_POLICE, WS_COVER},
                                       {WS_TRUCK},
                                       {WS_BUS}};
  w = t[k];
}

void CarArt::init() {
  struct Out {
    Mesh far;
    CarModel m[2];
    Mesh w[3][3];
  };
  std::vector<Out> out(VK_SPORTBIKE);
  World::parallel(VK_SPORTBIKE, [&](int k) {
    Out &q = out[k];
    CarDef d = CarBuild::defOf(k);
    for (int l = 0; l < 2; l++) {
      CarBuild b(k, l, d, q.m[l]);
      b.build();
    }
    CarModel f;
    CarBuild(k, 1, d, f).silhouette(q.far);
    std::vector<int> ws;
    wheelsFor(k, ws);
    for (size_t i = 0; i < ws.size(); i++)
      for (int l = 0; l < 3; l++) buildWheel(q.w[i][l], VEH[k].wheelR, VEH[k].wheelW, ws[i], l);
    if (Mesh w[3]; k == VK_CAB && loadCar("taxi", q.m[0], q.m[1], w))
      for (size_t i = 0; i < ws.size(); i++)
        for (int l = 0; l < 3; l++) q.w[i][l] = w[l];
  });
  for (int k = 0; k < VK_SPORTBIKE; k++) {
    Out &q = out[k];
    for (int l = 0; l < 2; l++) {
      CarModel &m = q.m[l];
      m.body = road(m.body, VEH[k].wheelR);
      for (auto &a : m.part) a = road(a, VEH[k].wheelR);
      Lod &g = lod[k][l];
      Mesh w = m.body, p;
      g.body.upload(m.body);
      for (int i = 0; i < VP_N; i++) {
        if (!m.part[i].i.empty()) {
          g.part[i].upload(m.part[i]);
          addMesh(w, m.part[i]);
        }
        if (!m.pane[i].i.empty()) {
          g.pane[i].upload(m.pane[i]);
          addMesh(p, m.pane[i]);
        }
      }
      for (int i = 0; i < 4; i++)
        if (!m.dpane[i].i.empty()) {
          g.dpane[i].upload(m.dpane[i]);
          addMesh(p, m.dpane[i]);
        }
      g.whole.upload(w);
      if (!p.i.empty()) g.glass.upload(p);
      if (!l) {
        Mesh a = w;
        addMesh(a, p);
        survey(k, a);
      }
      if (l) {
        addMesh(w, p);
        for (int i = 0; i < 4; i++) {
          Mesh t = q.w[0][1];
          vec3 h = hub(k, i, SUSP_REST);
          for (auto &v : t.v) {
            if (!(i & 1)) {
              v.p.x = -v.p.x;
              v.p.z = -v.p.z;
              v.n.x = -v.n.x;
              v.n.z = -v.n.z;
            }
            v.p += h;
          }
          addMesh(w, t);
        }
        mids[k].upload(w);
      }
    }
    CarModel &m = q.m[0];
    husk[k].body.upload(burnt(m.body));
    husk[k].wheel.upload(burnt(q.w[0][1]));
    if (!m.guts.i.empty()) husk[k].guts.upload(burnt(m.guts));
    for (int i = 0; i < VP_N; i++)
      if (!m.part[i].i.empty()) husk[k].part[i].upload(burnt(m.part[i]));
    for (int i = 0; i < LT_N; i++)
      if (!m.lit[i].i.empty()) lit[k][i].upload(m.lit[i]);
    if (!m.guts.i.empty()) guts[k].upload(m.guts);
    far[k].upload(q.far);
    shape[k] = q.far;
    std::vector<int> ws;
    wheelsFor(k, ws);
    wheels[k] = (int)ws.size();
    for (size_t i = 0; i < ws.size(); i++)
      for (int l = 0; l < 3; l++) wheel[k][i][l].upload(q.w[i][l]);
    for (int i = 0; i < VP_N; i++) {
      const Mesh &a = m.part[i].v.empty() ? m.pane[i] : m.part[i];
      vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
      for (auto &v : a.v) {
        lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
        hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
      }
      if (i >= VP_WHEEL_FL && i <= VP_WHEEL_RR) {
        const VehSpec &s = VEH[k];
        int c = i - VP_WHEEL_FL;
        vec3 h{c < 2 ? s.axF : s.axR, s.wheelR, c & 1 ? s.track : -s.track};
        lo = h - vec3{s.wheelR, s.wheelR, s.wheelW * .5f};
        hi = h + vec3{s.wheelR, s.wheelR, s.wheelW * .5f};
      }
      if (lo.x > hi.x) lo = hi = {0, VEH[k].cy, 0};
      mid[k][i] = (lo + hi) * .5f;
      size[k][i] = (hi - lo) * .5f;
      pivot[k][i] = len(m.pivot[i]) > 0 ? m.pivot[i] : mid[k][i];
    }
    for (int i = 0; i < 4; i++)
      if (!m.livery[i].i.empty()) livery[k][i].upload(m.livery[i]);
    for (int i = 0; i < 8; i++) {
      const Mesh &a = i < 4 ? m.pane[VP_GLASS_F + i] : m.dpane[i - 4];
      if (!a.i.empty()) {
        crack[k][i].upload(printed(a, i < 2, CarSigns::crack));
        shard[k][i].upload(printed(a, i < 2, CarSigns::shard));
      }
    }
    info[k] = {m.helm, m.head, m.tail, m.helmR, m.helmTilt, m.floorY, m.roofY, {m.plate[0], m.plate[1]}, {m.plateOn[0], m.plateOn[1]}};
  }
  {
    Mesh m;
    MB b(&m);
    b.st = S(0x131415, M_PLAIN, .55f);
    std::vector<vec3> r;
    const int N = 26;
    uint32_t v0 = 0;
    for (int i = 0; i <= N; i++)
      for (int j = 0; j <= 7; j++) {
        float a = TAU * i / N, c = TAU * j / 7;
        vec3 e{0, cosf(a), sinf(a)}, n = e * cosf(c) + vec3{sinf(c), 0, 0};
        uint32_t k = b.vert(e + n * .075f, n, {0, 0});
        if (!i && !j) v0 = k;
      }
    for (int i = 0; i < N; i++)
      for (int j = 0; j < 7; j++) {
        uint32_t k = v0 + i * 8 + j;
        b.tri(k, k + 1, k + 9);
        b.tri(k, k + 9, k + 8);
      }
    b.roundBox({.10f, 0, 0}, {.10f, .30f, .36f}, .08f);
    for (float a : {.25f, PI - .25f, -PI / 2}) {
      vec3 e{0, sinf(a), cosf(a)};
      b.cyl(vec3{.06f, 0, 0} + e * .25f, e * .98f, .09f, .06f, 7, false);
    }
    helm.upload(m);
  }
  for (int c = 0; c < CREW; c++)
    for (int e = 0; e < 2; e++) {
      Mesh m;
      MB b(&m);
      drawPerson(b, sit(info[VK_CAB], VEH[VK_CAB].seat, 0, e), crewLook(c * 31 + 5, c == CREW - 1 ? DR_COP : DR_CIVIL), 2);
      for (auto &v : m.v) v.p -= VEH[VK_CAB].seat;
      sitter[e][c].upload(m);
    }
  for (int i = 0; i < CarSigns::PLATES; i++) {
    Mesh m;
    MB b(&m);
    b.st = S(0x8a8e92, M_METAL, .4f, 0, .7f);
    b.box({0, 0, -.002f}, {.156f, .079f, .002f});
    CarBuild::flag(b, mTrans({0, 0, .0015f}), .305f, .152f, CarSigns::plate[i], .01f);
    plate[i].upload(m);
  }
}

Mesh CarArt::printed(Mesh a, bool across, vec4 uv) {
  vec3 lo = a.v[0].p, hi = lo;
  for (auto &v : a.v) {
    lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
    hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
  }
  for (auto &v : a.v) {
    float u = across ? (v.p.z - lo.z) / (hi.z - lo.z) : (v.p.x - lo.x) / (hi.x - lo.x);
    v.uv = {lerp(uv.x, uv.z, clampf(u, .004f, .996f)), lerp(uv.y, uv.w, clampf((v.p.y - lo.y) / (hi.y - lo.y), .004f, .996f))};
    v.p += v.n * .003f;
    v.m[0] = M_SIGN;
    v.m[1] = MB::b8(.2f);
    v.m[2] = v.m[3] = 0;
    v.c[0] = v.c[1] = v.c[2] = 255;
  }
  return a;
}

Mesh CarArt::burnt(Mesh a) {
  for (auto &v : a.v) {
    vec3 q = v.p * 2.3f;
    float f = sat(.5f + .5f * sinf(q.x * 1.7f + sinf(q.y * 3.1f + q.z)) * sinf(q.z * 2.3f + q.y * 1.3f));
    vec3 c = lerp(vec3{.045f, .040f, .038f}, v.m[0] == M_CARPAINT ? vec3{.27f, .16f, .10f} : vec3{.10f, .085f, .075f}, f * f);
    v.c[0] = MB::b8(c.x);
    v.c[1] = MB::b8(c.y);
    v.c[2] = MB::b8(c.z);
    v.m[0] = M_PLAIN;
    v.m[1] = MB::b8(.92f);
    v.m[2] = v.m[3] = 0;
  }
  return a;
}

void CarArt::survey(int k, const Mesh &whole) {
  const vec3 h = VEH[k].half;
  const float dx = 2 * h.x / TOPX, dz = 2 * h.z / TOPZ;
  std::vector<float> a(TOPX * TOPZ, -1), b;
  for (size_t t = 0; t + 2 < whole.i.size(); t += 3) {
    const vec3 p = whole.v[whole.i[t]].p, q = whole.v[whole.i[t + 1]].p, r = whole.v[whole.i[t + 2]].p;
    const float area = (q.x - p.x) * (r.z - p.z) - (q.z - p.z) * (r.x - p.x);
    if (fabsf(area) < 1e-9f) continue;
    auto cell = [](float v, float d, int n) { return std::max(0, std::min(n, (int)ceilf(v / d - .5f))); };
    const int i0 = cell(std::min(p.x, std::min(q.x, r.x)) + h.x, dx, TOPX), i1 = cell(std::max(p.x, std::max(q.x, r.x)) + h.x, dx, TOPX),
              j0 = cell(std::min(p.z, std::min(q.z, r.z)) + h.z, dz, TOPZ), j1 = cell(std::max(p.z, std::max(q.z, r.z)) + h.z, dz, TOPZ);
    for (int i = i0; i < i1; i++)
      for (int j = j0; j < j1; j++) {
        const float x = (i + .5f) * dx - h.x, z = (j + .5f) * dz - h.z, u = ((x - p.x) * (r.z - p.z) - (z - p.z) * (r.x - p.x)) / area,
                    v = ((q.x - p.x) * (z - p.z) - (q.z - p.z) * (x - p.x)) / area;
        if (u < -1e-4f || v < -1e-4f || u + v > 1.0001f) continue;
        float &y = a[i * TOPZ + j];
        y = std::max(y, p.y + (q.y - p.y) * u + (r.y - p.y) * v);
      }
  }
  // the middle one of nine takes out antennas and wipers; round corners, where there is nothing, get the height beside them
  auto around = [&](int i, int j) {
    std::vector<float> n;
    for (int x = std::max(0, i - 1); x <= std::min(TOPX - 1, i + 1); x++)
      for (int z = std::max(0, j - 1); z <= std::min(TOPZ - 1, j + 1); z++)
        if (a[x * TOPZ + z] >= 0) n.push_back(a[x * TOPZ + z]);
    std::sort(n.begin(), n.end());
    return n.empty() ? -1 : n[n.size() / 2];
  };
  b = a;
  for (int i = 0; i < TOPX; i++)
    for (int j = 0; j < TOPZ; j++)
      if (a[i * TOPZ + j] >= 0) b[i * TOPZ + j] = around(i, j);
  a = b;
  for (int n = 0; n < TOPZ; n++, a = b)
    for (int i = 0; i < TOPX; i++)
      for (int j = 0; j < TOPZ; j++)
        if (a[i * TOPZ + j] < 0) b[i * TOPZ + j] = around(i, j);
  tops[k] = a;
}

float CarArt::top(int k, float x, float z) const {
  const std::vector<float> &a = tops[k];
  if (a.empty()) return -1;
  const float u = clampf((x / VEH[k].half.x + 1) * .5f * TOPX - .5f, 0, TOPX - 1.001f), v = clampf((z / VEH[k].half.z + 1) * .5f * TOPZ - .5f, 0, TOPZ - 1.001f);
  const int i = (int)u, j = (int)v;
  auto at = [&](int p, int q) { return a[p * TOPZ + q]; };
  return lerp(lerp(at(i, j), at(i, j + 1), v - j), lerp(at(i + 1, j), at(i + 1, j + 1), v - j), u - i);
}

Mesh CarArt::road(Mesh a, float r) {
  for (auto &v : a.v)
    if (v.m[0] == M_CARPAINT) {
      float k = smooth(r * 1.7f, r * .5f, v.p.y);
      for (int i = 0; i < 3; i++) v.c[i] = MB::b8(v.c[i] / 255.f * lerp(1.f, i == 0 ? .74f : i == 1 ? .69f : .62f, k));
    }
  return a;
}

Skel CarArt::sit(const Info &f, vec3 hip, float steer, bool ride) {
  float rec = .30f;
  while (rec < .54f && hip.y + .36f * cosf(rec) + .45f > f.roofY) rec += .04f;
  hip.y = std::min(hip.y, f.roofY - .36f * cosf(rec) - .45f);
  BodyIn b;
  b.up = norm(vec3{-.25f, 1, 0});
  b.hipR = b.shR = {0, 0, 1};
  b.spine = {-sinf(rec), cosf(rec), 0};
  if (!ride)
    for (int i = 0; i < 4; i++) {
      const vec3 rim = f.helm + vec3{sinf(f.helmTilt) * .32f * f.helmR - .03f, cosf(f.helmTilt) * .32f * f.helmR, f.helmR},
                 sh = hip + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + vec3{0, 0, .185f};
      hip.x += clampf(len(rim - sh) - .49f, 0, .08f);
    }
  b.pelvis = hip;  // near enough to hold the wheel
  b.look = norm(vec3{1, -.06f, ride ? .3f : 0});
  float fx = ride ? hip.x + .52f : f.helm.x + .20f, fy = ride ? hip.y - .30f : f.floorY + ANKLE + .02f;
  vec3 e1{sinf(f.helmTilt), cosf(f.helmTilt), 0}, ax{cosf(f.helmTilt), -sinf(f.helmTilt), 0};
  for (int q = 0; q < 2; q++) {
    float o = q ? 1.f : -1.f;
    vec3 an{fx - (q ? 0 : .04f), fy, hip.z + o * .12f};
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + norm(vec3{1, .25f, o * .15f}) * .15f;
    (q ? b.upR : b.upL) = norm(vec3{-.25f, 1, 0});
    (q ? b.kneeR : b.kneeL) = {.35f, 1, o * .22f};
    float a = o * 1.25f + clampf(steer, -.7f, .7f);
    vec3 h = ride ? hip + vec3{.26f, .11f, o * .08f} : f.helm + (e1 * cosf(a) + vec3{0, 0, sinf(a)}) * f.helmR - ax * .035f;
    (q ? b.haR : b.haL) = h;
    (q ? b.pmR : b.pmL) = ride ? vec3{0, -.07f, 0} : ax * .108f;
    (q ? b.elbR : b.elbL) = {-.3f, -1, o * .7f};
  }
  return solveBody(b);
}

Look CarArt::crewLook(uint32_t gen, int driver) {
  Rng r(gen * 7 + 3);
  Look l = randomLook(r);
  l.bag = l.hold = 0;
  l.skirt = false;
  if (l.topT == 3) l.topT = 2;
  if (l.hatT > 2) l.hatT = 0;
  if (driver == DR_PLAYER) return skaterLook();
  if (driver == DR_COP) {
    l.fem = false;
    l.topT = 0;
    l.longS = true;
    l.top = l.top2 = rgb(0x16203a);
    l.pants = rgb(0x12182c);
    l.hatT = 2;
    l.hat = rgb(0x10182e);
    l.phones = l.open = l.stripes = l.capBack = false;
    l.hairT = 0;
    l.baggy = 1.1f;
    l.belly *= .5f;
    l.shoe = rgb(0x121214);
    l.shoeT = 1;
  } else if (driver == DR_GANG) {
    l.topT = 1;
    l.top = rgb(0x1a1a1e);
    l.hatT = 1;
    l.hat = rgb(0x121214);
    l.glasses = true;
  }
  return l;
}

Skel driverSkel(const VehS &o) {
  Skel k = CarArt::sit(carArt.info[o.kind], VEH[o.kind].seat, o.steer * 3, false);
  vec3 push{0, 0, 0};
  if (o.dent >= 0) push = latticeAt(VEH[o.kind], gDents.d[o.dent].d, VEH[o.kind].seat);
  for (auto &j : k.j) j = o.p + qrot(o.q, j + push);
  return k;
}

void Garage::init() {
  gDents.init();
  for (int i = 0; i < VEH_MAX; i++) v[i].id = i;
  carArt.init();
}

int Garage::spawn(int kind, vec3 p, float yaw, VehMode m, vec3 col) {
  for (int i = 0; i < VEH_MAX; i++)
    if (!v[i].on) {
      Vehicle n;
      n.on = true;
      n.id = i;
      n.kind = kind;
      n.gen = ++gens;
      n.p = p;
      n.q = qaxis({0, 1, 0}, -yaw);
      n.mode = m;
      n.col = col.x < 0 ? paintFor(kind) : col;
      n.engine = m != VM_PARKED;
      v[i] = n;
      return i;
    }
  return -1;
}

vec3 Garage::paintFor(int kind) {
  static const unsigned c[] = {0x23402f, 0xa9aeb2, 0x1b2436, 0xd8d6cc, 0x15161a, 0x7a1f24, 0x3c5a7a, 0x8a7a5a, 0x4a2a4a, 0x2a5a6a},
                        hot[] = {0xd8201a, 0xf2b01a, 0x1a4fd8, 0x101214, 0xf0f0ec, 0xf0641a, 0x1a9a4a};
  if (kind == VK_CAB) return rgb(0xf2b21a);
  if (kind == VK_POLICE || kind == VK_BUS) return rgb(0xeef0f2);
  if (kind == VK_LIMO) return rgb(0x0c0d10);
  if (kind == VK_SPORT || kind == VK_MUSCLE || kind >= VK_SPORTBIKE) return rgb(hot[r.i(7)]);
  return rgb(c[r.i(10)]);
}

int Garage::nearest(vec3 p, float maxD, const std::function<bool(const Vehicle &)> &ok) const {
  int b = -1;
  float bd = maxD;
  for (auto &c : v)
    if (c.on && (!ok || ok(c))) {
      vec3 l = c.local(p), h = c.s().half;
      float d = len(vec3{std::max(0.f, fabsf(l.x) - h.x), std::max(0.f, fabsf(l.y - c.s().cy) - h.y), std::max(0.f, fabsf(l.z) - h.z)});
      if (d < bd) {
        bd = d;
        b = c.id;
      }
    }
  return b;
}
