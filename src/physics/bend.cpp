#include "physics/bend.h"

#include <cmath>
#include <cstring>

#include "audio/synth.h"
#include "render/fx.h"
#include "render/mesh.h"
#include "vehicles/garage.h"
#include "world/world.h"
#include "world/world_types.h"

// ---- bending -----------------------------------------------------------------
float nodeNoise(uint32_t gen, int n, int ch) {
  uint32_t h = gen * 73856093u ^ (uint32_t)n * 19349663u ^ (uint32_t)ch * 83492791u;
  h ^= h >> 13;
  h *= 0x5bd1e995u;
  h ^= h >> 15;
  return (h & 0xffff) / 32768.f - 1;
}

float dent(Vehicle &c, int node, vec3 at, vec3 m, float depth, float &full) {
  const Hull &h = gHull[c.kind];
  if (depth <= 0) return 0;
  auto used = [&](int n) {
    vec3 d = c.d[n];
    float cap =
        fabsf(m.x) * (m.x > 0 ? h.hi[n].x : -h.lo[n].x) + fabsf(m.y) * (m.y > 0 ? h.hi[n].y : -h.lo[n].y) + fabsf(m.z) * (m.z > 0 ? h.hi[n].z : -h.lo[n].z);
    return dot(d, m) / std::max(.05f, cap);
  };
  auto fold = [&](int n, float a) {  // a panel pushed from its end folds: the next row of nodes rises and swells out
    int i = n / (LY * LZ), j = n / LZ % LY, k = n % LZ;
    if (fabsf(m.x) > .6f) {
      int q = i + (m.x > 0 ? 1 : -1);
      if (q < 0 || q >= LX) return;
      int b = (q * LY + j) * LZ + k;
      float r = .70f + .30f * nodeNoise(c.gen, b, 1);
      if (j == 2) c.d[b].y += a * .66f * r * (k == 0 || k == LZ - 1 ? .55f : 1);
      if (k == 0 || k == LZ - 1) c.d[b].z += (k ? 1 : -1) * a * .20f * r;
      c.d[b] = clampNode(h, b, c.d[b]);
    } else if (m.y < -.6f && j == 2)
      for (int e : {0, LZ - 1}) {
        int b = (i * LY + 1) * LZ + e;
        c.d[b].z += (e ? 1 : -1) * a * .16f;
        c.d[b] = clampNode(h, b, c.d[b]);
      }
    vec3 t{0, nodeNoise(c.gen, n, 2), nodeNoise(c.gen, n, 3)};
    c.d[n] = clampNode(h, n, c.d[n] + projPlane(t, m) * (a * .20f));
  };
  c.soft = true;
  c.crushT = 0;
  if (node >= 0) {
    vec3 o = c.d[node];
    c.d[node] = clampNode(h, node, o + m * depth);
    c.pin[node] = 1;
    float got = dot(c.d[node] - o, m);
    fold(node, got);
    full = std::max(full, used(node));
    return got;
  }
  float ww = 0, w[LN];
  vec3 q0 = latticeAt(c.s(), c.d, at);
  for (int k = 0; k < h.n; k++) {
    int n = h.skin[k];
    vec3 e = h.shape[n] - at;
    e.y *= .45f;
    w[n] = expf(-dot(e, e) / .30f);
    if (dot(e, m) > .5f) w[n] = 0;
  }  // a deep narrow dent: only the near side moves
  for (int it = 0; it < 2; it++) {
    vec3 D[LN];
    for (int n = 0; n < LN; n++) D[n] = {0, 0, 0};
    for (int k = 0; k < h.n; k++) D[h.skin[k]] = m * w[h.skin[k]];
    ww = std::max(.12f, dot(latticeAt(c.s(), D, at), m));
    float left = depth - dot(latticeAt(c.s(), c.d, at) - q0, m);
    if (left < .002f) break;
    for (int k = 0; k < h.n; k++) {
      int n = h.skin[k];
      if (w[n] < .02f) continue;
      float a = std::min(left * w[n] / ww, depth * 1.6f);
      c.d[n] = clampNode(h, n, c.d[n] + m * a);
      if (w[n] > .5f) c.pin[n] = 1;
      if (w[n] > .35f && !it) {
        fold(n, a * .7f);
        full = std::max(full, used(n) * w[n]);
      }
    }
  }
  return std::max(0.f, dot(latticeAt(c.s(), c.d, at) - q0, m));
}

void bendStep(Vehicle &c, vec3 kick, float dt) {
  const Hull &h = gHull[c.kind];
  vec3 was[LN];
  memcpy(was, c.d, sizeof was);
  c.crushT += dt;
  float big = 0;
  for (int n = 0; n < LN; n++) {
    if (c.pin[n]) {
      c.dv[n] = {0, 0, 0};
      continue;
    }
    float g = h.give[n], w = lerp(54.f, 27.f, g);
    c.dv[n] += (c.set[n] - c.d[n]) * (w * w * dt) - kick * (.20f * g);
    c.dv[n] *= 1 / (1 + 2 * .30f * w * dt);
    float l = len(c.dv[n]);
    if (l > 22) c.dv[n] *= 22 / l;
    c.d[n] += c.dv[n] * dt;
  }
  for (int it = 0; it < 2; it++)
    for (auto &e : gLinks.l) {
      vec3 r = h.rest[e.a] - h.rest[e.b], a = r + c.d[e.a] - c.d[e.b], b = r + c.set[e.a] - c.set[e.b];
      float la = len(a), lb = len(b), l0 = len(r);
      if (la < 1e-4f) continue;
      float k = e.k, x = la - lb;
      if (la > l0 * 1.08f) {
        k = .45f;
        x = std::max(x, la - l0 * 1.08f);
      }
      if (la < l0 * .24f) {
        k = .5f;
        x = la - l0 * .24f;
      }
      float ga = c.pin[e.a] ? .02f : h.give[e.a], gb = c.pin[e.b] ? .02f : h.give[e.b];
      vec3 q = a * (x * k / (la * (ga + gb)));
      c.d[e.a] -= q * ga;
      c.d[e.b] += q * gb;
    }
  for (int i = 0; i + 1 < LX; i++)
    for (int j = 0; j < LY * LZ; j++) {
      int a = i * LY * LZ + j, b = a + LY * LZ;
      float r = h.rest[b].x - h.rest[a].x, g = r + c.d[b].x - c.d[a].x;
      if (g < r * .16f) {
        float q = (r * .16f - g), t = c.pin[a] == c.pin[b] ? h.give[a] / (h.give[a] + h.give[b]) : c.pin[b];
        c.d[a].x -= q * t;
        c.d[b].x += q * (1 - t);
      }
    }  // rows never pass through each other
  for (int n = 0; n < LN; n++) {
    c.d[n] = clampNode(h, n, c.d[n]);
    vec3 e = c.d[n] - c.set[n];
    float l = len(e), y = lerp(.034f, .046f, h.give[n]);
    if (l > y) c.set[n] += e * (1 - y / l);
    vec3 nv = (c.d[n] - was[n]) / dt;
    c.dv[n] = lerp(c.dv[n], nv, .5f);
    float lv = len(c.dv[n]);
    if (lv > 22) c.dv[n] *= 22 / lv;
    big = std::max(big, std::max(l * 6, lv));
    c.pin[n] = 0;
  }
  if (c.crushT > .35f && big < .06f) {
    memcpy(c.d, c.set, sizeof c.d);
    for (vec3 &v : c.dv) v = {0, 0, 0};
    c.soft = false;
  }
  float move = 0;
  if (c.dent >= 0) {
    const Dent &k = gDents.d[c.dent];
    for (int n = 0; n < LN; n++) {
      vec3 e = c.d[n] - k.d[n];
      move = std::max(move, dot(e, e));
    }
  } else
    for (vec3 &d : c.d) move = std::max(move, dot(d, d) * .5f);
  if (move > .004f * .004f || (!c.soft && move > 1e-8f)) {
    c.dent = gDents.put(c.d);
    c.dentAt = gDents.puts;
    for (int w = 0; w < 4; w++) {
      float cam;
      wheelBend(c.kind, w, c.d, c.toe[w], cam);
    }
  }
}

void partBox(int kind, int part, vec3 &c, vec3 &h) {
  const VehSpec &s = VEH[kind];
  vec3 b = s.half;
  float lo = s.cy - b.y;
  const Hull &hl = gHull[kind];
  auto top = [&](float x) {
    float u = clampf((x / b.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
    int i = (int)u;
    return lo + 2 * b.y * lerp(hl.top[i], hl.top[i + 1], u - i);
  };
  switch (part) {
    case VP_BUMP_F:
      c = {b.x - .08f, lo + .30f, 0};
      h = {.10f, .13f, b.z * .97f};
      break;
    case VP_BUMP_R:
      c = {-b.x + .08f, lo + .32f, 0};
      h = {.10f, .13f, b.z * .97f};
      break;
    case VP_HOOD:
      c = {b.x * .70f, top(b.x * .7f), 0};
      h = {b.x * .24f, .035f, b.z * .84f};
      break;
    case VP_TRUNK:
      c = {-b.x * .82f, top(-b.x * .82f), 0};
      h = {b.x * .15f, .035f, b.z * .82f};
      break;
    case VP_DOOR_FL:
    case VP_DOOR_FR:
    case VP_DOOR_RL:
    case VP_DOOR_RR: {
      bool r = part == VP_DOOR_FR || part == VP_DOOR_RR, back = part >= VP_DOOR_RL;
      c = {s.door.x + (back ? -1.05f : .12f), lerp(lo, top(s.door.x), .55f), r ? b.z - .03f : -b.z + .03f};
      h = {.52f, b.y * .82f, .05f};
      break;
    }
    case VP_WHEEL_FL:
    case VP_WHEEL_FR:
    case VP_WHEEL_RL:
    case VP_WHEEL_RR:
      c = wheelHub(kind, part - VP_WHEEL_FL, SUSP_REST, nullptr);
      h = {s.wheelR, s.wheelR, s.wheelW * .5f};
      break;
    case VP_LAMP_L:
    case VP_LAMP_R:
      c = {b.x - .05f, lerp(lo, top(b.x), .72f), part == VP_LAMP_R ? b.z * .74f : -b.z * .74f};
      h = {.06f, .08f, .16f};
      break;
    case VP_GLASS_F:
      c = {s.seat.x + .75f, top(0) - .28f, 0};
      h = {.25f, .22f, b.z * .7f};
      break;
    case VP_GLASS_R:
      c = {s.seat.x - 1.6f, top(0) - .28f, 0};
      h = {.25f, .2f, b.z * .7f};
      break;
    default:
      c = {s.seat.x - .2f, top(0) - .25f, part == VP_GLASS_RT ? b.z * .86f : -b.z * .86f};
      h = {.8f, .2f, .04f};
      break;
  }
}

bool hasPart(int kind, int part) {
  if (part == VP_DOOR_RL || part == VP_DOOR_RR)
    return kind != VK_COMPACT && kind != VK_SPORT && kind != VK_MUSCLE && kind != VK_BUS && kind != VK_TRUCK && kind != VK_VAN;
  if (kind == VK_BUS) return part != VP_HOOD && part != VP_TRUNK && part != VP_DOOR_FL && part != VP_DOOR_FR;
  if (part == VP_TRUNK || part == VP_HOOD) return kind != VK_TRUCK && !(kind == VK_VAN && part == VP_TRUNK);
  return true;
}

void Debris::add(int mesh, vec3 origin, quat q, vec3 off, vec3 h, float m, vec3 v, vec3 w, vec3 col, int dent) {
  int k = -1;
  float worst = -1;
  for (int i = 0; i < DEB_N; i++) {
    if (!b[i].on) {
      k = i;
      break;
    }
    float q0 = b[i].t + len(b[i].c - hero.p) * .5f;
    if (q0 > worst) {
      worst = q0;
      k = i;
    }
  }
  Bit n;
  n.on = true;
  n.mesh = mesh;
  n.dent = dent;
  n.dentAt = gDents.puts;
  n.col = col;
  n.q = q;
  n.off = off;
  n.h = h;
  n.c = origin + qrot(q, off);
  n.v = v;
  n.w = w;
  n.m = m;
  b[k] = n;
}

void Debris::prop(int id, vec3 v, vec3 hitAt) {
  const Prop q = W.props[id];
  const PropDef &d = PROPS[q.kind];
  vec3 h{d.r, d.h * .5f, d.r}, off{0, d.h * .5f, 0};
  if (q.kind == PR_BENCH || q.kind == PR_SAWHORSE || q.kind == PR_HOTDOG || q.kind == PR_BIKERACK) h.z = d.r * .45f;
  if (q.kind == PR_SHED) {
    h = {1.9f, 1.75f, 1.5f};
    off.x = 1.95f;
  }
  if (q.kind == PR_TOLLARM) {
    h = {.1f, .5f, 1.6f};
    off.z = -1.6f;
  }
  const quat face = qaxis({0, 1, 0}, -q.yaw);
  vec3 c = q.p + qrot(face, off), arm = hitAt - c;
  vec3 ax = cross(arm, v);
  float k = d.h > 2.5f ? .55f : 1.f;
  add(q.kind, q.p, face, off, h, d.mass, v * k, ax * (1.4f / (h.y * h.y + .15f)) * (d.h > 2.5f ? .8f : .35f) + r.dir() * (d.h > 2.5f ? .2f : 2.f), {1, 1, 1},
      -1);
}

void Debris::step(float dt) {
  for (Bit &o : b) {
    if (!o.on) continue;
    o.t += dt;
    if (o.t > 240 || len(o.c - hero.p) > 190) {
      o.on = false;
      continue;
    }
    if (o.dent >= 0 && gDents.puts - o.dentAt > DentPool::N * 2 / 5) {
      const Dent k = gDents.d[o.dent];
      o.dent = gDents.put(k.d);
      o.dentAt = gDents.puts;
    }
    if (o.still) continue;
    o.v.y -= CAR_G * dt;
    o.v *= 1 - .12f * dt;
    o.w *= 1 - .5f * dt;
    if (o.mesh >= 100 && o.t < 3 && o.h.z > 3 * o.h.y && o.h.z > 1.5f * o.h.x) {
      const vec3 L = qrot(o.q, {0, 0, 1}), T = cross(L, vec3{0, 1, 0});
      o.w -= T * ((L.y * 34 + dot(o.w, T) * 7) * dt / std::max(.05f, dot(T, T)));
    }
    float lw = len(o.w);
    if (lw > 24) o.w *= 24 / lw;  // a bumper tumbles about its length and turns flat, it does not go end over end
    o.c += o.v * dt;
    lw = len(o.w);
    if (lw > 1e-4f) o.q = qnorm(qmul(qaxis(o.w / lw, lw * dt), o.q));
    float I = (o.h.x * o.h.x + o.h.y * o.h.y + o.h.z * o.h.z) * .36f, lift = 0;
    int down = 0;
    vec3 n;
    vec3 c0 = o.c;
    c0.y -= std::min(o.h.x, std::min(o.h.y, o.h.z));
    if (W.collide(c0, .12f, .25f, .3f, n)) {
      o.c += vec3{c0.x - o.c.x, 0, c0.z - o.c.z};
      float vn = dot(o.v, n);
      if (vn < 0) {
        o.v -= n * (vn * 1.35f);
        if (vn < -4) noiseAt(SX_THUD, o.c, .3f, 1.3f);
      }
    }
    float gy = W.ground(o.c.x, o.c.z, o.c.y + .4f).y;
    float R = len(o.h);
    if (o.c.y - R > gy + .3f) continue;
    for (int k = 0; k < 8; k++) {
      vec3 a = qrot(o.q, {k & 1 ? o.h.x : -o.h.x, k & 2 ? o.h.y : -o.h.y, k & 4 ? o.h.z : -o.h.z}), p = o.c + a;
      float g = R > .9f ? W.ground(p.x, p.z, p.y + .5f).y : gy;
      if (p.y >= g) continue;
      down++;
      lift = std::max(lift, g - p.y);
      vec3 v = o.v + cross(o.w, a);
      if (v.y >= 0) continue;
      vec3 ra = cross(a, vec3{0, 1, 0});
      float kn = 1 / (1 + dot(ra, ra) / I), j = -v.y * (v.y < -1.2f ? 1.32f : 1) * kn;
      o.v.y += j;
      o.w += ra * (j / I);
      if (v.y < -2.2f && o.m > 6) noiseAt(o.mesh >= 100 ? SX_CLANK : SX_THUD, p, sat(-v.y / 14) * .5f, o.mesh >= 100 ? .8f : 1.2f);
      vec3 t = flat(o.v + cross(o.w, a));
      float tl = len(t);
      if (tl > .02f) {
        t = t / tl;
        vec3 rt = cross(a, t);
        float kt = 1 / (1 + dot(rt, rt) / I), f = std::min(tl * kt, .5f * j + .25f * CAR_G * dt);
        o.v -= t * f;
        o.w -= rt * (f / I);
        if (tl > 5 && o.mesh >= 100 && r.chance(.12f)) fx.sparks(p, t * tl, 2);
      }
    }
    o.c.y += lift * .6f;
    if (down && len(o.v) < .35f && len(o.w) < .6f) {
      o.rest += dt;
      o.v *= .9f;
      o.w *= .85f;
      if (o.rest > .5f) o.still = true;
    } else
      o.rest = 0;
  }
}

void Debris::kick(const Shell &s) {
  float sp = len(s.c->v);
  if (sp < 1) return;
  for (Bit &o : b) {
    if (!o.on || o.t < .25f || o.m > 90 || o.c.x < s.lo.x - .3f || o.c.x > s.hi.x + .3f || o.c.z < s.lo.z - .3f || o.c.z > s.hi.z + .3f ||
        o.c.y > s.hi.y + .3f || o.c.y < s.lo.y - .4f)
      continue;
    vec3 n;
    float d;
    if (!s.inside(s.local(o.c), s.turnIn(o.v - s.vel(o.c)), std::min(.3f, std::min(o.h.x, o.h.z)), n, d, true)) continue;
    n = s.X * n.x + s.Z * n.z;
    vec3 rv = o.v - s.vel(o.c);
    float vn = dot(rv, n);
    if (vn < 0) {
      o.v += n * (-vn * 1.25f) + vec3{0, std::min(3.f, -vn * .22f), 0};
      o.w += r.dir() * std::min(9.f, -vn);
      if (vn < -3) noiseAt(SX_THUD, o.c, sat(-vn / 16) * .6f, 1.25f);
    }
    o.c += n * std::min(d, .3f);
    o.still = false;
    o.rest = 0;
  }
}

void Debris::write(Snap &s) const {
  for (int i = 0; i < DEB_N; i++) {
    const Bit &o = b[i];
    DebS &d = s.deb[i];
    d.mesh = o.on ? (int16_t)o.mesh : (int16_t)-1;
    if (!o.on) continue;
    d.q = o.q;
    d.p = o.c - qrot(o.q, o.off);
    d.dent = (int16_t)o.dent;
    d.col = o.col;
  }
}

static const char PART_KG[VP_N] = {9, 9, 16, 14, 22, 22, 20, 20, 0, 0, 0, 0, 24, 24, 24, 24, 0, 0};
void tearOff(Vehicle &c, int part, vec3 kick) {
  if (c.broken >> part & 1 || !hasPart(c.kind, part)) return;
  c.broken |= 1u << part;
  c.loose &= ~(1u << part);
  vec3 m, h;
  partBox(c.kind, part, m, h);
  vec3 at = c.at(m + latticeAt(c.s(), c.d, m)), v = c.v + cross(c.w, at - c.cg());
  if (part >= VP_GLASS_F && part <= VP_GLASS_RT) {
    for (int i = 0; i < 3; i++) fx.shards(c.at(m + latticeAt(c.s(), c.d, m) + vec3{0, 0, h.z * (i - 1) * .6f}), v + kick * .5f, 16);
    if (c.sndT[2] <= 0) {
      noiseAt(SX_GLASS, at, .8f, debris.r.r(.92f, 1.1f));
      c.sndT[2] = .12f;
    }
    return;
  }
  if (part == VP_LAMP_L || part == VP_LAMP_R) {
    fx.shards(at, v + kick * .4f, 14);
    if (c.sndT[2] <= 0) {
      noiseAt(SX_GLASS, at, .35f, 1.35f);
      c.sndT[2] = .12f;
    }
    return;
  }
  if (const vec3 z = carArt.size[c.kind][part]; z.x > 0)
    m = carArt.mid[c.kind][part],
    h = {std::max(z.x, .03f), std::max(z.y, .03f), std::max(z.z, .03f)};  // the real shape: a bumper wraps round the corners and lies flat
  debris.add(100 + c.kind * VP_N + part, c.p, c.q, m, h, PART_KG[part], v + kick, c.w + debris.r.dir() * (2 + len(kick)), c.col, c.dent);
}

// ---- impulses ----------------------------------------------------------------
void resolve(std::vector<Hit> &hits, float dt) {
  for (Hit &h : hits) {
    Shell &a = *h.a, *b = h.b;
    vec3 ra = h.p - a.G, rb = b ? h.p - b->G : vec3{0, 0, 0};
    if (h.level) {
      const float even = lerp(.75f, .30f, smooth(16, 30, dot(b->c->v - a.c->v, h.n)));
      ra.y = lerp(h.mid - a.G.y, -.08f * a.c->s().cgY, even);
      rb.y = lerp(h.mid - b->G.y, -.08f * b->c->s().cgY, even);
      if (const float dive = .16f * smooth(5, 22, dot(b->c->v - a.c->v, h.n)); dive > 0)
        ra.y -= dive * fabsf(dot(h.n, a.X)), rb.y -= dive * fabsf(dot(h.n, b->X));
    }  // bumpers, sills and crossmembers take a push over their whole height, so it goes in near the middle of mass and not at the lowest node, or the struck
       // car would be tipped over the nose of the other. At real speed it still may be, and whatever is hit on the nose lifts its tail
    vec3 rel = a.c->v + cross(a.c->w, ra) - (b ? b->c->v + cross(b->c->w, rb) : vec3{0, 0, 0});
    h.v0 = -dot(rel, h.n);
    vec3 tv = rel + h.n * h.v0;
    h.vt = len(tv);
    h.t = h.vt > .01f ? tv / h.vt : norm(cross(h.n, vec3{.31f, .2f, .93f}));
    h.an = cross(ra, h.n);
    h.at = cross(ra, h.t);
    h.ian = a.spin(h.an);
    h.iat = a.spin(h.at);
    float kn = a.im + dot(h.an, h.ian), kt = a.im + dot(h.at, h.iat);
    if (b) {
      h.bn = cross(rb, h.n);
      h.bt = cross(rb, h.t);
      h.ibn = b->spin(h.bn);
      h.ibt = b->spin(h.bt);
      kn += b->im + dot(h.bn, h.ibn);
      kt += b->im + dot(h.bt, h.ibt);
    }
    h.mn = kn > 0 ? 1 / kn : 0;
    h.mt = kt > 0 ? 1 / kt : 0;
    h.left = h.depth - .012f;
    bool ca = a.c->s().cls == VC_CAR, cb = b && b->c->s().cls == VC_CAR;
    if (h.v0 < 1.1f || !(ca || cb)) {
      h.e = h.v0 > 1 ? .12f : 0;
      h.part = b ? .5f : 1;
      continue;
    }
    float ya = ca ? a.h->yield : 1e9f, yb = cb ? b->h->yield : 1e9f;
    if (ca && cb) {
      const float A = ya, B = yb;
      if (fabsf(dot(h.n, a.Z)) > .7f) ya = std::min(A, B * 3.5f);
      if (fabsf(dot(h.n, b->Z)) > .7f) yb = std::min(B, A * 3.5f);
    }  // the flank of a bus is sheet metal too
    h.soft = true;
    h.part = b ? yb / (ya + yb) : 1;
    float full = 0, took = 0;
    const vec3 la = a.local(h.p), ma = a.turnIn(h.n), lb = b ? b->local(h.p) : la, mb = b ? b->turnIn(-h.n) : ma;
    if (ca) took += dent(*a.c, h.na, la, ma, h.depth * h.part, full);
    if (cb) took += dent(*b->c, h.nb, lb, mb, h.depth * (1 - h.part), full);
    if (ca && cb && h.depth - took > .02f) {
      took += dent(*a.c, h.na, la, ma, h.depth - took, full);
      if (h.depth - took > .02f) took += dent(*b->c, h.nb, lb, mb, h.depth - took, full);
    }  // what one of them cannot take any more the other one has to
    h.left = h.depth - took;
    if (h.left < .03f)
      h.cap = std::min(ya, yb) * dt * h.wide * (b ? ca && cb ? .62f : .24f : 1) * (1 + 2.6f * full * full);
    else
      h.e = .08f;
  }
  int n = (int)hits.size();
  for (int it = 0; it < 10; it++)
    for (int q = 0; q < n; q++) {
      Hit &h = hits[it & 1 ? n - 1 - q : q];
      Vehicle &a = *h.a->c, *b = h.b ? h.b->c : nullptr;
      float vn = dot(a.v, h.n) + dot(a.w, h.an), ima = h.a->im, imb = b ? h.b->im : 0;
      if (b) vn -= dot(b->v, h.n) + dot(b->w, h.bn);
      float j = clampf(h.jn + (h.e * h.v0 - vn) * h.mn * .8f, 0, h.cap), d = j - h.jn;
      h.jn = j;
      a.v += h.n * (d * ima);
      a.w += h.ian * d;
      if (b) {
        b->v -= h.n * (d * imb);
        b->w -= h.ibn * d;
      }
      float vt = dot(a.v, h.t) + dot(a.w, h.at);
      if (b) vt -= dot(b->v, h.t) + dot(b->w, h.bt);
      float mx = h.grip * h.jn;
      j = clampf(h.jt - vt * h.mt * .8f, -mx, mx);
      d = j - h.jt;
      h.jt = j;
      a.v += h.t * (d * ima);
      a.w += h.iat * d;
      if (b) {
        b->v -= h.t * (d * imb);
        b->w -= h.ibt * d;
      }
    }
  for (Hit &h : hits)
    if (h.jn > 0) {
      Shell &a = *h.a, *b = h.b;
      float v1 = -(dot(a.c->v, h.n) + dot(a.c->w, h.an) - (b ? dot(b->c->v, h.n) + dot(b->c->w, h.bn) : 0)),
            e = h.v0 > 1.6f ? h.jn * std::max(0.f, h.v0 + v1) * .5f : 0;
      a.work += e * h.part * a.im;
      if (b) b->work += e * (1 - h.part) * b->im;
      for (Shell *s : {h.a, h.b})
        if (s) {
          const vec3 l = s->local(h.p);
          s->l0 = {std::min(s->l0.x, l.x), std::min(s->l0.y, l.y), std::min(s->l0.z, l.z)};
          s->l1 = {std::max(s->l1.x, l.x), std::max(s->l1.y, l.y), std::max(s->l1.z, l.z)};
          if (h.v0 > s->bang) {
            s->bang = h.v0;
            s->at = h.p;
            s->away = s == h.a ? h.n : -h.n;
            s->foe = s == h.a ? (b ? b->c->id : -1) : a.c->id;
          }
          if (h.vt > 2.2f && h.vt > s->slide) {
            s->slide = h.vt;
            s->slideP = h.p;
            s->slideV = h.t * (s == h.a ? h.vt : -h.vt);
          }
        }
    }
  for (Hit &h : hits)
    if (h.b && h.left > .45f) h.a->deep = h.b->deep = true;  // one inside the other: only a car put down on top of another gets there
  for (int it = 0; it < 3; it++)
    for (Hit &h : hits) {
      float im = h.a->im + (h.b ? h.b->im : 0), d = h.left - dot(h.a->move - (h.b ? h.b->move : vec3{0, 0, 0}), h.n);
      if (d <= 0 || im <= 0) continue;
      d = std::min(d * .45f, .22f) / im;
      h.a->move += h.n * (d * h.a->im);
      if (h.b) h.b->move -= h.n * (d * h.b->im);
    }
}

bool gives(int kind, float v, float m, float *lim) {
  static const float need[] = {5,  6,    4,    3,   1.4f, .7f, 3, 1.6f, 0,    .8f,  2.5f, 99, 99, 99,   99, 5.5f,
                               99, 2.6f, 2.2f, .4f, .2f,  2,   6, 4.5f, 1.4f, 1.4f, 1.4f, 6,  99, 2.4f, 3,  .3f};
  static_assert(sizeof need / sizeof *need == PR_COUNT, "one per kind of prop");
  float l = need[kind] * sqrtf(1700 / m);
  if (lim) *lim = l;
  return PROPS[kind].mass > 0 && v >= l;
}

void topple(int pi, vec3 at, vec3 n, float v, vec3 vc, int by) {
  const Prop q = W.props[pi];
  const PropDef &d = PROPS[q.kind];
  const bool heavy = d.mass > 50;
  W.breakProp(pi);
  debris.prop(pi, vc * .85f + n * (-v * .35f) + vec3{0, clampf(v * .16f, .5f, 3.2f), 0}, at);
  gEvents.push(EV_PROP, at, v, pi, by);
  noiseAt(heavy ? SX_CRASH : SX_THUD, at, sat(v / 16) * (heavy ? .8f : .6f), heavy ? 1.25f : 1.15f);
  if (v > 5 && d.mass > 25) fx.sparks(at, vc * .5f, 10);
  if (q.kind == PR_HYDRANT) fx.geyser(q.p);
  if (q.kind == PR_PHONE || q.kind == PR_NEWSBOX || (q.kind >= PR_NEWS2 && q.kind <= PR_NEWS4) || q.kind == PR_CART) fx.shards(at, vc * .4f, 14);
  if (q.kind == PR_LAMP || q.kind == PR_SIGNAL || q.kind == PR_SIGNAL_B || q.kind == PR_SIGPOLE) fx.sparks(q.p + vec3{0, d.h * .7f, 0}, vc * .2f, 16);
}

void kickCones(vec3 p, vec3 v, int by) {
  if (dot(v, v) < 1) return;
  int hit = -1;
  W.near(p.x, p.z, .3f, [&](int, const Solid &s) {
    if (!W.cone(s) || fabsf(s.y0 - p.y) > .5f) return false;
    vec3 d = vec3{s.cx, p.y, s.cz} - p;
    if (dot(d, d) > .16f || dot(d, v) < 0) return false;
    hit = s.prop;
    return true;
  });
  if (hit >= 0) topple(hit, W.props[hit].p + vec3{0, .35f, 0}, norm(v) * -1.f, std::min(6.f, len(v)), v, by);
}

// Street furniture gives way when it is hit hard enough, and costs speed by its weight.
bool Contacts::knock(Shell &s, int id, int from) {
  int pi = W.sol[id].prop;
  const Prop &q = W.props[pi];
  const PropDef &d = PROPS[q.kind];
  if (q.broken) return false;
  float v = 0, lim;
  int b = from;
  for (int i = from; i < (int)hit.size(); i++) {
    float x = -dot(s.vel(hit[i].p), hit[i].n);
    if (x > v) {
      v = x;
      b = i;
    }
  }
  const float m = s.c->s().mass;
  if (!gives(q.kind, v, m, &lim)) return false;
  Hit h = hit[b];
  vec3 vc = s.vel(h.p);
  s.push(h.p, h.n * (v * d.mass * m / (d.mass + m) * .9f + m * lim * .22f));
  float full = 0;
  if (v > 4 && s.c->s().cls == VC_CAR && d.mass > 12) dent(*s.c, h.na, s.local(h.p), s.turnIn(h.n), clampf(v * d.mass / m * .30f, .02f, .22f), full);
  s.work += v * v * .5f * d.mass / m;
  if (d.mass > 12 && v > s.bang) {
    s.bang = std::min(v, 3 + v * d.mass / 200);
    s.at = h.p;
    s.away = h.n;
  }
  topple(pi, h.p, h.n, v, vc, s.c->driver);
  return true;
}
