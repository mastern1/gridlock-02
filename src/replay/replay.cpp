#include "replay/replay.h"

#include <cstdint>
#include <cstring>

#include "audio/audio.h"
#include "audio/synth.h"
#include "characters/person.h"
#include "characters/ragdoll.h"
#include "map/map.h"
#include "render/renderer.h"
#include "vehicles/garage.h"
#include "world/world.h"
#include "world/world_types.h"

vec3 Curve::at(double t) const {
  double x = (t - t0) / STEP;
  int i = (int)floor(x);
  float f = (float)(x - i), g = 1 - f;
  return (k(i - 1) * (g * g * g) + k(i) * (3 * f * f * f - 6 * f * f + 4) + k(i + 1) * (3 * g * g * g - 6 * g * g + 4) + k(i + 2) * (f * f * f)) / 6.f;
}

void Curve::soften(int r, int passes) {
  while (passes--) {
    std::vector<vec3> o = v;
    for (int i = 0; i < (int)v.size(); i++) {
      vec3 s;
      for (int j = -r; j <= r; j++) s += o[std::max(0, std::min(i + j, (int)o.size() - 1))];
      v[i] = s / (2.f * r + 1);
    }
  }
}

struct Body {
  vec3 c, v;
  float k, rest;
  int veh;
};  // middle, speed, size (1: a man on a board), height of the middle above the ground at rest, vehicle slot or -1
static Body bodyAt(const Star &w, long i) {
  if (w.veh == -2) {
    vec3 c = w.at;
    if (w.sub > -2) {
      vec3 d = bodyAt({w.sub, w.at}, i).c - w.at;
      float L = len(d);
      if (L < 25) c += d * (std::min(L, 4.5f) / (L + .01f) * .6f);
    }
    return {c, w.dir, w.k, 1, -1};
  }
  const Snap &s = recd.head(i);
  int id = w.veh >= 0 ? w.veh : s.mode == PM_CAR || s.mode == PM_BIKE ? s.veh : -1;
  if (id >= 0 && recd.veh(i, id).kind >= 0) {
    const VehS &o = recd.veh(i, id), &p = recd.veh(i - 4, id), &n = recd.veh(i + 4, id);
    const VehSpec &q = VEH[o.kind];
    bool car = q.cls == VC_CAR;
    float h = car ? q.cy : .80f;
    vec3 v;
    if (p.gen == o.gen && n.gen == o.gen && p.kind >= 0 && n.kind >= 0) v = (n.p - p.p) * 15.f;
    vec3 m = o.p + qrot(o.q, {0, h, 0});
    m.y = std::max(m.y, waterY(m.x, m.z) + .35f);
    return {m, v, car ? .75f + q.half.x * .62f : q.cls == VC_MOTO ? 1.4f : 1.2f, h, id};
  }
  if (w.veh >= 0) return {w.at, {0, 0, 0}, 2.2f, .8f, -1};
  bool rides = s.mode == PM_BOARD && !(s.flags & SNF_BAIL);
  return {rides ? (s.sk.j[J_HEAD] + vec3{0, .1f, 0} + s.boardP) * .5f : s.sk.j[J_PELVIS] + vec3{0, .1f, 0}, s.flags & SNF_BAIL ? s.vel * .05f : s.vel, 1, .9f,
          -1};
}
void Motion::build(double a_, double b_, const Star &w) {
  who = w;
  a = a_;
  b = b_;
  body.t0 = dir.t0 = floor.t0 = size.t0 = a;
  body.v.clear();
  dir.v.clear();
  floor.v.clear();
  size.v.clear();
  vec3 l = w.veh == -2 ? norm(flat(w.dir)) : yawDir(recd.head((long)a).heading), d = l;
  float big = 1;
  bool found = false;
  for (double t = a; t <= b + Curve::STEP; t += Curve::STEP) {
    Body p = bodyAt(w, (long)std::min(t, b));
    vec3 f = flat(p.v);
    body.v.push_back(p.c);
    if (len(f) > .8f)
      d = f;
    else
      d = norm(d) * .05f;
    if (!found && len(f) > .8f) {
      found = true;
      l = norm(f);
    }
    dir.v.push_back(d);
    floor.v.push_back({0, W.ground(p.c.x, p.c.z, p.c.y).y, 0});
    size.v.push_back({p.k, p.rest, 0});
    big = std::max(big, p.k);
  }
  body.soften(big > 1.1f ? 1 : 2, big > 1.1f ? 1 : 2);
  dir.soften(6, 2);
  floor.soften(3, 2);
  size.soften(3, 1);
  calm = body;
  calm.soften(9, 3);
  for (auto &q : dir.v) {
    if (len(q) > .02f) l = norm(q);
    q = l;
  }
}

// ---- time ----
float Replay::rate(double q, const std::vector<Ramp> &r, float pace) {
  float v = 1;
  for (auto &w : r) v = std::min(v, lerp(1, w.s, smooth(-w.in, w.in * .45f, (float)(q - w.a)) * (1 - smooth(-w.out * .4f, w.out, (float)(q - w.b)))));
  return powf(v, pace);
}

float Replay::playLen(double a, double b, const std::vector<Ramp> &r, float pace) {
  float s = 0;
  for (double q = a; q < b; q += 3) s += (float)std::min(3.0, b - q) / (120 * rate(q, r, pace));
  return s;
}

void Replay::mount(const Shot &s, const VehS &o, vec3 &e, vec3 &a) {
  const VehSpec &q = VEH[o.kind];
  vec3 h = q.half;
  float z = s.side;
  bool car = q.cls == VC_CAR;
  const auto &f = carArt.info[o.kind];
  if (s.type == SH_CABIN) {
    vec3 st = q.seat;
    if (s.v == 0)
      e = {st.x + .98f, st.y + .46f, .16f}, a = {st.x - .3f, st.y + .56f, st.z * .9f};
    else if (s.v == 1)
      e = {st.x + .30f, st.y + .60f, -st.z + .12f}, a = {st.x + .06f, st.y + .55f, st.z};
    else
      e = {st.x - .30f, st.y + .64f, .03f}, a = {st.x + 2, st.y + .36f, -.04f};
    e.y = std::min(e.y, f.roofY - .16f);
  } else if (!car) {
    if (s.type == SH_NOSE)
      e = {h.x + .55f, .42f, z * .55f}, a = {-.2f, .95f, 0};
    else
      e = {-h.x - .35f, .36f, z * .62f}, a = {.7f, .75f, 0};
  } else if (s.type == SH_NOSE) {
    if (s.v == 0)
      e = {h.x + .10f, .40f, z * h.z * .5f}, a = {h.x + 9, .55f, 0};
    else
      e = {h.x + 1.0f, .46f, z * (h.z + .75f)}, a = {-h.x * .4f, q.cy * .95f, z * h.z * .2f};
  } else {
    if (s.v == 0)
      e = {q.axF - 1.45f, .40f, z * (h.z + .50f)}, a = {q.axF + .6f, .48f, z * (h.z * .9f)};
    else if (s.v == 1)
      e = {q.axR + 1.55f, .42f, z * (h.z + .55f)}, a = {q.axR - .8f, .55f, z * (h.z * .85f)};
    else
      e = {-h.x - .9f, .55f, z * (h.z + .55f)}, a = {h.x * .8f, q.cy * .9f, z * h.z * .45f};
  }
  e = o.p + qrot(o.q, e);
  a = o.p + qrot(o.q, a);
}

vec3 Replay::eyeAt(const Shot &s, double q) const {
  if (!bolted(s.type)) return s.eye.at(q);
  vec3 e, a;
  Body b = bodyAt(cast[s.who].who, (long)q);
  if (b.veh < 0) return b.c;
  mount(s, recd.veh((long)q, b.veh), e, a);
  return e;
}

vec3 Replay::aimAt(const Shot &s, double q) const {
  if (!bolted(s.type)) return s.aim.at(q);
  vec3 e, a;
  Body b = bodyAt(cast[s.who].who, (long)q);
  if (b.veh < 0) return b.c;
  mount(s, recd.veh((long)q, b.veh), e, a);
  return a;
}

vec3 Replay::ideal(const Shot &s, double q) const {
  const Motion &mo = cast[s.who];
  float u = clampf((float)((q - s.a) / (s.b - s.a)), -.15f, 1.15f), k = mo.k(q);
  bool car = k > 1.6f;
  vec3 p = mo.body.at(q), d = s.type == SH_ORBIT ? s.dir : mo.dirAt(q), r = rightOf(d) * s.side, g{p.x, 0, p.z};
  float fl = mo.floor.at(q).y, air = std::max(0.f, p.y - fl - mo.size.at(q).y);
  switch (s.type) {
    case SH_FOLLOW:
      return g - d * ((lerp(2.3f, 1.85f, u) + s.w * .5f) * k) + r * (lerp(.45f, .8f, s.w) * k) +
             vec3{0, fl + (car ? .62f : .38f) + air * .6f + (s.w > 1.5f ? 1.3f * k : 0), 0};
    case SH_LEAD:
      return g + d * (lerp(2.6f, 2.f, u) * k) + r * (lerp(.75f, 1.3f, s.w) * k) + vec3{0, fl + (car ? .50f : .34f) + air * .55f, 0};
    case SH_DOLLY:
      return g + r * (lerp(2.5f, 3.3f, s.w) * k * (car ? .82f : 1)) + d * (lerp(s.a0, s.a1, u) * k) + vec3{0, fl + (car ? .62f : .48f) + air * .6f, 0};
    case SH_ORBIT: {
      float a = lerp(s.a0, s.a1, u), R = lerp(2.95f, 2.5f, u) * k * (car ? .80f : 1);
      return g + (d * cosf(a) + r * sinf(a)) * R + vec3{0, std::max(fl + .32f, p.y - lerp(.75f, .05f, u) + (car ? s.w * 1.1f : 0)), 0};
    }
    case SH_CRANE:
      return s.fix + s.dir * (u * 1.1f * k) + vec3{0, lerp(0, 2.5f, smooth(-.1f, 1.1f, u)) * std::min(k, 1.9f), 0};
    case SH_HELI: {
      float a = lerp(s.a0, s.a1, u);
      vec3 c = mo.calm.at(q), rr = rightOf(s.dir) * s.side;
      return c + (s.dir * cosf(a) + rr * sinf(a)) * s.w + vec3{0, s.fix.y, 0};
    }
    case SH_TOP: {
      vec3 c = mo.calm.at(q);
      return c - s.dir * (s.w * .12f) + vec3{0, s.w * lerp(1.f, .8f, u), 0};
    }
    default:
      return s.fix;
  }
}

void Replay::bake(Shot &s) const {
  if (bolted(s.type)) return;
  const Motion &mo = cast[s.who];
  const int S = Curve::STEP;
  s.eye.t0 = s.aim.t0 = s.a - 3 * S;
  s.eye.v.clear();
  s.aim.v.clear();
  float lead = s.type == SH_DOLLY ? .30f : s.type == SH_LONG ? .12f : 0;
  for (double q = s.a - 3 * S; q <= s.b + 4 * S; q += S) {
    s.eye.v.push_back(ideal(s, q));
    s.aim.v.push_back(mo.body.at(q) + mo.dirAt(q) * (lead * mo.k(q)));
  }
  if (s.type == SH_KERB || s.type == SH_LONG) return;
  s.eye.soften(1, 2);
  int n = (int)s.eye.v.size();
  Curve up;
  up.v.resize(n);  // keep the lens above whatever it glides over
  for (int i = 0; i < n; i++) {
    vec3 e = s.eye.v[i];
    up.v[i].y = std::max(0.f, std::max(W.ground(e.x, e.z, std::max(e.y, mo.body.at(s.eye.t0 + i * S).y) + .45f).y + .26f, waterY(e.x, e.z) + .45f) - e.y);
  }
  Curve hi = up;
  for (int i = 0; i < n; i++)
    for (int j = -2; j <= 2; j++) hi.v[i].y = std::max(hi.v[i].y, up.k(i + j).y);
  hi.soften(2, 1);
  for (int i = 0; i < n; i++) s.eye.v[i].y += hi.v[i].y;
}

bool Replay::boxed(const VehS &o, vec3 e, vec3 p, float pad) {
  vec3 m = o.p - (e + p) * .5f;
  const VehSpec &q = VEH[o.kind];
  float R = q.half.x + pad + len(p - e) * .5f;
  if (dot(m, m) > R * R + 4) return false;
  quat c = qconj(o.q);
  const vec3 A = qrot(c, e - o.p) - vec3{0, q.cy, 0}, d = qrot(c, p - e);
  bool tall = q.cls != VC_CAR || o.kind == VK_BUS || o.kind == VK_TRUCK || o.kind == VK_VAN;
  float deck = tall ? 0 : clampf(std::max(bodyTop(o.kind, q.half.x * .78f), bodyTop(o.kind, -q.half.x * .85f)) - q.cy, -q.half.y * .5f, q.half.y);
  for (int k = 0; k < (tall ? 1 : 2); k++) {
    vec3 a = A, h = q.half;
    if (!tall && !k) {
      float t = (h.y + deck) * .5f;
      a.y += h.y - t;
      h.y = t;
    }
    if (k) h.x *= .52f, a.x += .25f;
    float t0 = 0, t1 = 1;
    for (int i = 0; i < 3 && t0 < t1; i++) {
      float x = (&a.x)[i], v = (&d.x)[i], w = (&h.x)[i] + pad;
      if (fabsf(v) < 1e-5f) {
        if (fabsf(x) > w) t1 = -1;
        continue;
      }
      float l = (-w - x) / v, r = (w - x) / v;
      if (l > r) std::swap(l, r);
      t0 = std::max(t0, l);
      t1 = std::min(t1, r);
    }
    if (t0 < t1) return true;
  }
  return false;
}

bool Replay::screened(vec3 e, vec3 p, long i, int self) {
  vec3 d = p - e;
  float L2 = dot(flat(d), flat(d)) + 1e-4f;
  auto near = [&](vec3 c, float r, float lo, float hi) {
    float k = sat(dot(flat(c - e), flat(d)) / L2);
    vec3 q = e + d * k;
    return len(flat(q - c)) < r && q.y > lo && q.y < hi;
  };
  const bool brolly = recd.extra(i).rain > .15f;
  for (int k = 0; k < NPC_ALL; k++)
    if (const NpcS &n = recd.npc(i, k); n.id >= 0)
      if (near(n.p, brolly ? .55f : .36f, n.p.y, n.p.y + (brolly ? 2.2f : 1.85f)) || len(flat(n.p - e)) < .75f) return true;
  for (int k = 0; k < VEH_MAX; k++)
    if (const VehS &o = recd.veh(i, k); o.kind >= 0 && k != self && boxed(o, e, p, -.10f)) return true;
  for (int ti : W.list(e, 14))
    if (const Solid &t = W.sol[ti]; t.t == SOL_CYL && t.surf == SF_WOOD && t.yb > 2.5f && near({t.cx, 0, t.cz}, 2.1f, t.yb + .1f, t.yb + 4)) return true;
  static const vec2 CONES[] = {{-5.6f, .9f}, {-5.2f, -.3f}, {-4.9f, .3f}};
  for (auto &c : CONES)
    if (near({c.x, 0, c.y}, .2f, -.1f, .75f)) return true;
  for (auto &m : W.emit)
    if ((m.kind == 0 || m.kind == 2) && (near(m.p, .5f, 0, 3) || len(flat(m.p - e)) < 2.2f)) return true;
  return false;
}

bool Replay::stuck(vec3 e, long i, int self) {
  vec3 c = e - vec3{0, .15f, 0}, no;
  if (W.collide(c, .2f, 0, .3f, no) || W.ground(e.x, e.z, e.y + .1f).y > e.y - .12f || waterY(e.x, e.z) > e.y - .2f) return true;
  if (e.x < BR_X1 && e.x > BR_X2 && fabsf(fabsf(e.z - BR_Z) - 14.4f) < 2.4f && e.y > 20) return true;
  for (int k = 0; k < VEH_MAX; k++)
    if (const VehS &o = recd.veh(i, k); o.kind >= 0 && k != self && dot(o.p - e, o.p - e) < 60 && boxed(o, e, e + vec3{0, .01f, 0}, .35f)) return true;
  return false;
}

float Replay::judge(const Shot &s) const {
  const Motion &mo = cast[s.who];
  const Star &who = mo.who;
  int n = std::min(20, 4 + (int)((s.b - s.a) / 8));
  float sum = 0, all = 0, bad = 0;
  vec3 pd, pe, pb;
  bool rig = bolted(s.type);
  if (rig) {  // fixed to the vehicle, so only its surroundings can spoil it
    for (int i = 0; i < n; i++) {
      double q = s.a + (s.b - s.a) * i / (n - 1);
      Body b = bodyAt(who, (long)q);
      if (b.veh < 0) return 0;
      const VehS &o = recd.veh((long)q, b.veh);
      vec3 e = eyeAt(s, q), f = norm(aimAt(s, q) - e);
      float k = .90f;
      if (s.type == SH_CABIN && (VEH[o.kind].cls != VC_CAR || o.kind == VK_BUS || o.kind == VK_TRUCK)) return 0;
      if (s.type != SH_CABIN && stuck(e, (long)q, b.veh)) k = -1.5f;
      if (qrot(o.q, {0, 1, 0}).y < .75f) k *= .5f;
      if (len(b.v) < 7 && s.type != SH_CABIN) k *= .6f;
      if (i) {
        float T = std::max(.01f, playLen(q - (s.b - s.a) / (n - 1), q, s.ramp, s.pace));
        if (acosf(clampf(dot(f, pd), -1, 1)) / T > 2.2f) k *= .5f;
      }
      pd = f;
      sum += k;
    }
    return std::max(0.f, sum / n);
  }
  for (double q = s.a; q <= s.b; q += Curve::STEP) {
    vec3 e = s.eye.at(q);
    float k = mo.k(q);
    if (stuck(e, (long)q, bodyAt(who, (long)q).veh) || len(e - mo.body.at(q)) < 1.25f * k) bad += 2.5f;
  }
  for (int i = 0; i < n; i++) {
    double q = s.a + (s.b - s.a) * i / (n - 1);
    long ti = (long)q;
    vec3 e = s.eye.at(q), a = s.aim.at(q), f = norm(a - e), bd = mo.body.at(q);
    Body b = bodyAt(who, ti);
    int own = b.veh;
    if (own < 0 && who.veh == -1)
      for (int j = 0; j < VEH_MAX; j++)
        if (const VehS &o = recd.veh(ti, j); o.kind >= 0 && dot(o.p - b.c, o.p - b.c) < 40 && boxed(o, b.c, b.c + vec3{0, .01f, 0}, -.05f)) own = j;
    float k = stuck(e, ti, b.veh) ? 0 : 1, fov = lens(s, q, e), off = .22f;
    struct {
      vec3 p;
      float w;
    } mark[3];
    if (b.veh >= 0) {
      const VehS &o = recd.veh(ti, b.veh);
      vec3 h = VEH[o.kind].half;
      mark[0] = {b.c + qrot(o.q, {0, h.y * .8f, 0}), .4f};
      mark[1] = {b.c + qrot(o.q, {h.x * .8f, 0, 0}), .3f};
      mark[2] = {b.c - qrot(o.q, {h.x * .8f, 0, 0}), .3f};
      off = std::max(.3f, h.z);
    } else if (who.veh == -2) {
      vec3 c = bd + norm(flat(e - bd)) * 1.3f;
      c.y = std::max(c.y - .3f, mo.floor.at(q).y + .5f);
      mark[0] = {c, .5f}, mark[1] = {c + vec3{0, .30f * who.k, 0}, .25f}, mark[2] = {c + rightOf(f) * (.5f * who.k), .25f};
    } else {
      const Snap &p = recd.head(ti);
      mark[0] = {p.sk.j[J_CHEST], .45f};
      mark[1] = {p.sk.j[J_HEAD], .25f};
      mark[2] = {p.mode == PM_BOARD ? p.boardP + vec3{0, .1f, 0} : p.sk.j[J_KNL], .30f};
    }
    for (auto &m : mark) {
      vec3 d = m.p - e;
      float L = len(d);
      d = d / L;
      if (L < .8f || dot(d, f) < cosf(fov * .40f) || W.ray(e, d, L - off, true) < L - off - .01f) k -= m.w;
    }
    auto hides = [&](vec3 p) {
      return screened(e, p, ti, own) || (own >= 0 && b.veh < 0 && boxed(recd.veh(ti, own), e, p + norm(e - p) * .6f, -.10f));
    };  // the car he lies on may hide him too, seen from its far side
    if (k > 0 && hides(mark[0].p))
      k *= .15f;
    else if (k > 0 && who.veh == -1 && b.veh < 0)
      for (int j : {1, 2})
        if (hides(mark[j].p)) k -= mark[j].w * .7f;
    if (k > 0)
      for (int j = 0; j < VEH_MAX; j++)
        if (const VehS &o = recd.veh(ti, j); o.kind >= 0 && j != own) {
          vec3 d = o.p + vec3{0, VEH[o.kind].cy, 0} - e;
          float L = len(d);
          if (L < 3 + VEH[o.kind].half.x * .5f && dot(d, f) > L * .55f && len(d) < len(bd - e) * .8f) {
            k *= .5f;
            break;
          }
        }
    if (i) {
      float T = std::max(.01f, playLen(q - (s.b - s.a) / (n - 1), q, s.ramp, s.pace)), w = acosf(clampf(dot(f, pd), -1, 1)) / T,
            m = std::min(len(e - pe), len((e - bd) - (pe - pb))) / T;
      if (s.type == SH_KERB && b.k > 1.6f) {
        if (w > 5) k *= .6f;
      } else if (w > 1.7f)
        k *= .7f;
      if (m > 11) k *= m > 15 ? 0 : .5f;
    }
    pd = f;
    pe = e;
    pb = bd;
    const double hs = (s.b - s.a) / (n - 1) * .5;
    float w = std::max(.01f, playLen(std::max(s.a, q - hs), std::min(s.b, q + hs), s.ramp, s.pace));
    sum += std::max(0.f, k) * w;
    all += w;
  }  // whip pans and racing cameras cost points too
  return std::max(0.f, sum / all - bad / n);  // weighed by the time each part is on the screen: a slow stretch behind a car is a long one
}

float Replay::lens(const Shot &s, double q, vec3 e) const {
  const Motion &mo = cast[s.who];
  float u = sat((float)((q - s.a) / (s.b - s.a))), L = len(mo.body.at(q) - e);
  if (s.type == SH_LONG) return clampf(2 * atanf(s.tall * lerp(1.08f, .9f, u) * .5f / lerp(L, len(mo.body.at(s.b) - e), .35f)), .12f, .9f);
  if (s.type == SH_HELI || s.type == SH_TOP) return clampf(2 * atanf(s.tall * lerp(1.1f, .88f, u) * .5f / L), .14f, 1.1f);
  if (s.type == SH_KERB) return clampf(2 * atanf(s.tall * .5f / L), mo.k(q) > 1.6f ? .42f : mo.k(q) > 1.1f ? .36f : .6f, 1.3f);
  if (s.type == SH_CRANE) return std::min(s.fov * lerp(1, .93f, u), std::max(.2f, 2 * atanf(2.6f * mo.k(q) / L)));
  return s.fov * lerp(1, .93f, u);  // whoever races away from a fixed camera is followed with the zoom
}

void Replay::add(int who, std::vector<ShotT> types, double a, double b, double key, const std::vector<Ramp> &ramp, float pace, bool flash) {
  if (b - a < 14) return;
  const Motion &mo = cast[who];
  Shot best{};
  float top = -9;
  Rng rn((uint32_t)(rec.t0 * 7 + (long)shots.size() * 131 + variant * 977));
  const bool place = mo.who.veh == -2;
  const float K = mo.k(key);
  const bool car = K > 1.6f;
  vec3 kd = mo.dirAt(std::min(b, key + (car ? -6 : 40))), kp = mo.body.at(key);
  float kf = mo.floor.at(key).y;
  const Snap &ks = recd.head((long)((a + b) * .5));
  vec3 face = cross({0, 1, 0}, ks.sk.j[J_SHR] - ks.sk.j[J_SHL]);
  bool vert = !car && !place && len(flat(mo.body.at(a) - mo.body.at(b))) < 1.6f;
  vec3 pe;
  float pk = 1;
  if (!shots.empty()) {
    const Shot &q = shots.back();
    pe = eyeAt(q, q.b) - cast[q.who].body.at(q.b);
    pk = cast[q.who].k(q.b);
  }
  float type[12] = {};
  for (int i = 0; i < 12; i++)
    for (float w : worn[i]) type[i] += w;
  auto test = [&](Shot &s, float bias) {
    bake(s);
    float q = judge(s);
    vec3 o = eyeAt(s, a) - mo.body.at(a), d = mo.dirAt(a);
    q += bias + rn.f() * (film ? .09f : .03f) + (car || place ? 0 : .05f * s.side * sgn(dot(face, rightOf(mo.dirAt((a + b) * .5)))));
    for (size_t i = 0; i < shots.size(); i++)
      if (shots[i].type == s.type) q -= i + 1 == shots.size() ? .16f : .06f;
    if (!shots.empty() && !(bolted(s.type) && s.type == SH_CABIN)) {
      float x0 = dot(norm(flat(pe)), rightOf(d)), x1 = dot(norm(flat(o)), rightOf(d));
      if (x0 * x1 < 0 && fabsf(x0) > .3f && fabsf(x1) > .3f) q -= .30f;
      if (dot(norm(pe), norm(o)) > .87f && fabsf(len(pe) - len(o)) < 1.6f * pk) q -= flash ? .38f : .22f;
    }
    q -= .20f * std::max(0.f, dot(norm(flat(eyeAt(s, (a + b) * .5) - mo.body.at((a + b) * .5))),
                                  norm(flat(R.sun))));  // hold the line of action, never cut to nearly the same angle, avoid flat frontal sun
    q -= std::min(.45f, worn[s.type][s.v] * .20f + type[s.type] * .13f);
    if (q > top) {
      top = q;
      best = std::move(s);
    }
  };
  for (int round = 0; round < 2 && (round == 0 || top < .62f); round++) {
    if (round)
      types = car || place ? std::vector<ShotT>{SH_HELI, SH_CRANE, SH_DOLLY, SH_FOLLOW, SH_KERB, SH_LONG}
                           : std::vector<ShotT>{SH_FOLLOW, SH_DOLLY, SH_CRANE, SH_HELI, SH_TOP, SH_LEAD, SH_KERB};
    for (size_t k = 0; k < types.size(); k++)
      for (float side : {1.f, -1.f})
        for (int v = 0; v < (types[k] == SH_LONG ? 9 : types[k] == SH_KERB && car ? 5 : 3); v++) {
          Shot s{};
          s.type = types[k];
          s.who = who;
          s.a = a;
          s.b = b;
          s.side = side;
          s.pace = pace;
          s.ramp = ramp;
          s.flash = flash;
          s.v = v;
          s.w = v * .5f;
          s.dir = kd;
          vec3 r = rightOf(kd) * side;
          float bias = (film ? -.045f : -.06f) * k - .01f * v;
          auto on = [&](vec3 q, float h) { return vec3{q.x, W.ground(q.x, q.z, kf + 1.5f).y + h, q.z}; };
          switch (s.type) {
            case SH_FOLLOW:
              s.fov = car ? 1.15f : 1.42f;
              s.dof = .10f;
              s.shake = 1;
              if (round && v == 2) s.w = 2;
              break;
            case SH_LEAD:
              s.fov = car ? 1.05f : 1.36f;
              s.dof = car ? .3f : .14f;
              s.shake = .9f;
              break;
            case SH_DOLLY:
              s.fov = car ? .92f : 1.02f;
              s.dof = .6f;
              s.shake = .5f;
              s.a0 = v == 1 ? .8f : -.7f;
              s.a1 = -s.a0;
              break;
            case SH_ORBIT: {
              static const float A[3][3][2] = {
                  {{2.3f, 1.0f}, {.7f, 1.9f}, {1.9f, .55f}}, {{1.45f, 2.6f}, {2.75f, 1.6f}, {2.2f, 3.0f}}, {{.45f, 1.75f}, {2.5f, 1.1f}, {1.6f, 2.9f}}};
              const auto &q = A[car || place ? 2 : vert];
              s.a0 = q[v][0];
              s.a1 = q[v][1];
              if (vert) s.dir = mo.dirAt(a);
              s.fov = car || place ? 1.05f : .98f;
              s.dof = .85f;
              s.shake = .4f;
            } break;
            case SH_KERB: {
              static const float X[3][2] = {{1.5f, 1.5f}, {.7f, 1.9f}, {2.4f, 1.3f}},
                                 Y[5][2] = {{1.5f, .95f}, {.4f, 1.15f}, {2.6f, .80f}, {-.5f, 1.3f}, {3.4f, 1.6f}};
              const float *q = car || place ? Y[v] : X[v];
              s.fix = on(kp + kd * (q[0] * K) + r * (q[1] * K), car ? .34f : .30f);
              s.fov = 1.22f;
              s.tall = car ? 3.1f * K : 4.4f;
              s.dof = .25f;
              s.shake = car ? .6f : .3f;
            } break;
            case SH_CRANE:
              s.fix = on(kp - kd * ((v == 1 ? -1.6f : .9f) * K) + r * ((v == 2 ? 3.8f : 3.f) * K * (car ? .85f : 1)), car ? 1.3f : .9f);
              s.fov = .92f;
              s.dof = .3f;
              s.shake = .25f;
              break;
            case SH_LONG: {
              float ph = v % 3 == 0 ? .42f : v % 3 == 1 ? .75f : .2f, L = (v < 3 ? 8.5f : v < 6 ? 6.2f : 11.f) * (car || place ? K * 1.35f : K);
              s.fix = on(kp + kd * (cosf(ph) * L + 1.2f * K) + r * sinf(ph) * L, v < 3 ? .8f : .5f);
              if (car) s.fix.y += v < 3 ? .5f : .3f;
              s.fov = .5f;
              s.tall = (wide ? 4.3f : 3.1f) * (car || place ? K * .82f : K);
              s.dof = 1;
              s.shake = .22f;
            } break;
            case SH_HELI: {
              static const float A[3][4] = {{2.5f, 3.4f, 17, 19}, {.6f, 1.5f, 24, 14}, {2.0f, 2.9f, 12, 27}};
              s.a0 = A[v][0];
              s.a1 = A[v][1];
              s.w = A[v][2] * (K < 1.6f ? .8f : 1);
              s.fix.y = A[v][3] * (K < 1.6f ? .8f : 1);
              s.fov = .4f;
              s.tall = (car || place ? 4.2f : 5.2f) * K;
              s.dof = 0;
              s.shake = .35f;
            } break;
            case SH_TOP:
              s.w = (v == 0 ? 11.f : v == 1 ? 16.f : 8.f) * std::max(1.f, K * .55f);
              s.fov = .6f;
              s.tall = 3.4f * K;
              s.shake = .2f;
              break;
            case SH_NOSE:
              if (v == 2) continue;
              s.fov = v ? 1.05f : 1.30f;
              s.shake = 1.1f;
              s.dof = v ? .2f : 0;
              break;
            case SH_WHEEL:
              s.fov = v == 2 ? 1.1f : 1.18f;
              s.dof = .25f;
              s.shake = 1.1f;
              break;
            case SH_CABIN:
              s.side = 1;
              if (side < 0) continue;
              s.fov = v == 2 ? 1.15f : 1.05f;
              s.dof = v == 2 ? .1f : .35f;
              s.shake = .9f;
              break;
          }
          test(s, bias);
        }
  }
  if (!bolted(best.type) && !place) {
    auto seen = [&](double q) {
      vec3 e = best.eye.at(q), d = mo.body.at(q) - e;
      float L = len(d);
      return W.ray(e, d / L, L - .3f, true) >= L - .31f;
    };
    while (best.b - best.a > 60 && best.a < key - 12 && !seen(best.a)) best.a += 6;
    while (best.b - best.a > 60 && best.b > key + 12 && !seen(best.b)) best.b -= 6;
  }  // no take opens or ends on a wall
  if (!shots.empty() && !flash && film && fabs(shots.back().b - a) < 2 && rn.f() < .45f) best.whip = true;
  shots.push_back(std::move(best));
}

// ---- the edit ----
int Replay::actor(double a, double b, const Star &w) {
  for (size_t i = 0; i < cast.size(); i++)
    if (cast[i].who.veh == w.veh && (w.veh != -2 || len(cast[i].who.at - w.at) < .1f)) return (int)i;
  cast.push_back(Motion());
  cast.back().build(a, b, w);
  return (int)cast.size() - 1;
}

bool Replay::start(const Moment &m, int var) {
  if (recd.count < 90) return false;
  if (m.id != shown)
    memset(worn, 0, sizeof worn);
  else
    for (auto &r : worn)
      for (float &w : r) w *= .72f;
  variant = var;
  shots.clear();
  slow.clear();
  cast.clear();
  bump.clear();
  rec = TrickRec();
  film = !m.trick;
  if (!(m.trick ? editTrick(m.rec) : editBeats(m)) || shots.empty()) return false;
  if (!m.trick) {
    rec.valid = true;
    rec.bail = m.bad;
  }
  for (auto &s : shots) worn[s.type][s.v] += 1;
  rec.title = m.title;
  tag = m.tag;
  shown = m.id;
  on = true;
  started++;
  cur = 0;
  t = shots[0].a;
  shotT = total = 0;
  jolt = 9;
  back = 0;
  seed = (float)(m.t1 % 97);
  return true;
}

bool Replay::editTrick(const TrickRec &tr) {
  double lo = (double)recd.oldest() + 30, hi = (double)recd.count - 2, p1 = (double)tr.t1;
  if (tr.bail)
    for (auto &e : tr.ev)
      if (e.type == 4) p1 = std::min(p1, (double)e.t);  // a fall is told around the blow, not around the moment he lies still
  p1 = std::min(hi, p1);
  double p0 = std::max(lo, std::min((double)tr.t0, p1 - (tr.bail ? 60 : 0)));
  if (p1 - p0 < 4) return false;
  double a = std::max(lo, p0 - 130), b = std::min(hi, p1 + (tr.bail ? 230 : 112));
  double ma = std::max(lo, a - 40), mb = std::min(hi, b + 40);
  for (long i = (long)p0; i > (long)ma; i--)
    if (jump(i)) {
      ma = i + 2;
      a = std::max(a, ma);
      break;
    }
  for (long i = (long)p1 + 1; i <= (long)mb; i++)
    if (jump(i)) {
      mb = i - 2;
      b = std::min(b, mb);
      break;
    }  // never show a respawn
  rec = tr;
  const Motion &mo = cast[actor(ma, mb, Star())];
  for (auto &e : tr.ev)
    if (e.type == 3 || e.type == 4) bump.push_back({e.t, 1.f});
  struct Seg {
    int k;
    double a, b;
  };
  std::vector<Seg> sg;  // 0 roll 1 air 2 grind 3 manual 4 bail
  for (long i = (long)p0; i <= (long)p1; i++) {
    int f = recd.head(i).flags, k = f & SNF_BAIL ? 4 : f & SNF_GRIND ? 2 : f & SNF_MANUAL ? 3 : f & SNF_GROUND ? 0 : 1;
    if (sg.empty() || sg.back().k != k) sg.push_back({k, (double)i, (double)i});
    sg.back().b = (double)i;
  }
  for (size_t i = 1; i < sg.size();)
    if (sg[i].b - sg[i].a < 9) {
      sg[i - 1].b = sg[i].b;
      sg.erase(sg.begin() + i);
      if (i < sg.size() && sg[i].k == sg[i - 1].k) {
        sg[i - 1].b = sg[i].b;
        sg.erase(sg.begin() + i);
      }
    } else
      i++;
  int airs = 0, held = 0;
  double air0 = p0, air1 = p1;
  for (auto &s : sg) {
    if (s.k == 1 && s.b - s.a > 30) {
      airs++;
      air0 = s.a;
      air1 = s.b;
    }
    held += s.k == 2 || s.k == 3;
  }
  bool solo = airs == 1 && !held && !tr.bail, lip = len(flat(mo.body.at(air0) - mo.body.at(air1))) < 1.6f;  // lip: straight up and down a quarter pipe
  for (auto &s : sg) {
    float T = (float)(s.b - s.a) / 120;
    if (s.k == 1 && T > .28f) slow.push_back({s.a + 4, s.b - 3, solo ? T / clampf(T * 3.8f, 2.f, 4.4f) : T > .6f ? .38f : .55f});
    if (s.k == 2) slow.push_back({s.a - 4, s.a + 12, .42f});
    if (s.k == 2 || s.k == 3) slow.push_back({s.a, s.b, held == 1 && T < 4 ? .62f : .85f});
  }
  if (tr.bail)
    slow.push_back({p1 - 10, p1 + 62, .30f});
  else if (b - p1 < 150)
    slow.push_back({p1 + 14, b + 60, clampf((float)(b - p1) / 170, .3f, 1)});  // little footage after the landing: let it breathe
  static const ShotT LIST[7][4] = {{SH_FOLLOW, SH_LEAD, SH_DOLLY, SH_LONG}, {SH_ORBIT, SH_KERB, SH_LEAD, SH_DOLLY},  {SH_DOLLY, SH_LEAD, SH_LONG, SH_ORBIT},
                                   {SH_DOLLY, SH_FOLLOW, SH_LEAD, SH_LONG}, {SH_KERB, SH_ORBIT, SH_DOLLY, SH_CRANE}, {SH_LONG, SH_KERB, SH_CRANE, SH_DOLLY},
                                   {SH_FOLLOW, SH_LONG, SH_LEAD, SH_DOLLY}};
  auto list = [&](int k, size_t i) {
    std::vector<ShotT> v(LIST[k], LIST[k] + 4);
    std::rotate(v.begin(), v.begin() + (variant + i) % 3, v.begin() + 3);
    return v;
  };
  bool drop = mo.floor.at(air0 - 6).y - mo.floor.at(p1 + 10).y > .45f;
  if (solo && !lip && variant % 4 == 1) {
    add(0, {SH_DOLLY, SH_LEAD, SH_FOLLOW}, std::max(a, p0 - 80), std::min(b, air1 + 30), (air0 + air1) * .5, slow);
    add(0, {SH_LONG, SH_KERB, SH_CRANE}, std::max(a, p0 - 26), b, air1, slow, .55f);
  } else if (solo && !lip && variant % 4 == 3) {
    add(0, {SH_LEAD, SH_FOLLOW}, a, std::min(b, air1 + 24), air1, slow);
    add(0, {SH_KERB, SH_CRANE, SH_LONG}, lerp((float)air0, (float)air1, .3f), b, air1, slow, .7f);
  } else {
    struct Cut {
      double t;
      int k;
    };
    std::vector<Cut> c{{a, 6}};
    float gap = clampf((float)(p1 - p0) / 120 / 7, 1.15f, 2.4f);
    for (auto &s : sg) {
      double q = s.k == 1 ? s.a + 3 : s.a - 2;
      if (s.k && !(s.k == 1 && s.b - s.a < 34) && playLen(c.back().t, q) > (c.size() == 1 ? .55f : gap) && playLen(q, p1) > .7f) c.push_back({q, s.k});
      double L = s.b - s.a;
      if (L > 400) c.push_back({s.a + L * .5, s.k});
    }
    double q = tr.bail ? p1 - 24 : p1 - 5;
    if (playLen(c.back().t, q) > .7f) c.push_back({q, tr.bail ? 4 : 5});
    if (tr.bail && b - p1 > 130) c.push_back({p1 + 84, 5});
    c.push_back({b, 0});
    double over;
    std::vector<double> end;
    for (size_t i = 0; i + 1 < c.size(); i++) end.push_back(c[i + 1].t);
    for (int it = 0; it < 12 && playLen(a, b) < 5.4f; it++)
      for (auto &s : slow) s.s = std::max(.2f, s.s * .93f);  // short tricks: savour them
    for (int it = 0; it < 40; it++) {
      over = -14.5;
      size_t w = 0;
      float wl = 0;
      for (size_t i = 0; i < end.size(); i++) {
        float L = playLen(c[i].t, end[i]);
        over += L;
        if (L > wl && i + 1 < end.size()) {
          wl = L;
          w = i;
        }
      }
      if (over <= 0 || wl < 1.5f) break;
      for (auto &s : slow) s.s = std::min(1.f, s.s * 1.03f);
      if (it > 5) end[w] -= std::min(24.0, end[w] - c[w].t - 60);
    }  // long combos: less slow motion, then jump cuts
    for (size_t i = 0; i < end.size(); i++) {
      int k = c[i].k;
      auto v = list(k, end.size() > 5 ? i / 2 : 0);
      double key = k == 5 ? (tr.bail ? p1 + 90 : p1 + 6) : k == 4 ? p1 + 20 : k == 6 ? end[i] : (c[i].t + end[i]) * .5;
      wide = k == 1;
      if (solo && drop && k == 1 && variant % 3 == 0) {
        v = {SH_KERB, SH_LONG, SH_ORBIT};
        key = air1 - 6;
      }
      if (solo && drop && k == 5 && variant % 3 == 0) v = {SH_CRANE, SH_LONG, SH_DOLLY};
      add(0, v, c[i].t, end[i], std::min(key, end[i]), slow);
    }
  }
  wide = false;
  if (shots.size() > 1 && judge(shots[0]) < .4f) shots.erase(shots.begin());
  return true;  // a run-up nobody can see is no loss
}

bool Replay::editBeats(const Moment &m) {
  if (m.beat.empty()) return false;
  const double lo = (double)recd.oldest() + 12, hi = (double)recd.count - 2;
  double a = hi, b = lo;
  for (auto &q : m.beat) a = std::min(a, (double)q.a - 170), b = std::max(b, (double)q.b + 260);
  a = std::max(a, lo);
  b = std::min(b, hi);
  if (b - a < 60) return false;
  for (long i = (long)m.beat[0].t; i > (long)a; i--)
    if (jump(i)) {
      a = i + 2;
      break;
    }
  for (long i = (long)m.beat.back().b + 1; i <= (long)b; i++)
    if (jump(i)) {
      b = i - 2;
      break;
    }
  rec.t0 = m.beat[0].t;
  double from = a;
  auto pick = [&](std::vector<ShotT> v) {
    std::rotate(v.begin(), v.begin() + variant % v.size(), v.end());
    return v;
  };
  for (size_t i = 0; i < m.beat.size(); i++) {
    const Beat &q = m.beat[i];
    const double T = (double)q.t, next = i + 1 < m.beat.size() ? std::max(T + 30, (double)m.beat[i + 1].t - 70) : b;
    int me = actor(a, b, q.veh < 0 ? Star() : Star{q.veh, q.p, {1, 0, 0}, 1});
    auto shoot = [&](int who, std::vector<ShotT> v, double x, double y, double key, std::vector<Ramp> r, bool flash = false) {
      x = std::max(a, x);
      y = std::min(b, y);
      if (y - x < 16) return;
      add(who, pick(v), x, y, clampf((float)key, (float)x, (float)y), r, 1, flash);
      from = y;
    };
    bool close = T - from < 50 && !shots.empty();
    const bool flung = i + 1 < m.beat.size() && m.beat[i + 1].kind == BT_THROWN && m.beat[i + 1].t - q.t < 30,
               was = i && m.beat[i - 1].kind == BT_HIT && q.t - m.beat[i - 1].t < 30;
    switch (q.kind) {
      case BT_LEAP: {
        double A = (double)q.a, B = (double)q.b, L = B - A;
        float s = clampf((float)(L / 120 / clampf((float)L / 120 * 2.3f, 1.9f, 4.2f)), .25f, 1);
        if (!close) shoot(me, {SH_KERB, SH_WHEEL, SH_FOLLOW, SH_NOSE}, std::max(from, A - 130), A + std::min(26.0, L * .2), A + 4, {{A - 8, A + 60, .5f}});
        shoot(me, {SH_ORBIT, SH_LONG, SH_HELI, SH_DOLLY}, std::max(from, A + 4), B - 12, T, {{A, B, s}, {T - 12, T + 12, s * .3f, 22, 22}});
        bump.push_back({q.b, 1.3f});
        shoot(me, {SH_KERB, SH_CRANE, SH_LONG, SH_DOLLY}, B - 30, std::min(next, B + 150), B + 10, {{B - 14, B + 22, .32f}});
      } break;
      case BT_HIT: {
        vec3 d = flat(bodyAt(cast[me].who, q.t - 5).v);
        int spot = actor(a, b, {-2, q.p + vec3{0, .1f, 0}, len(d) > 1 ? norm(d) : vec3{1, 0, 0}, 1.7f, flung ? -1 : q.veh});
        bump.push_back({q.t, 1 + q.mag / 14});
        bool big = q.mag > 11;
        if (!close) shoot(me, {SH_DOLLY, SH_CABIN, SH_LEAD, SH_NOSE, SH_WHEEL}, std::max(from, T - 150), T, T - 10, {{T - 16, T + 9, .6f}});
        if (big) {
          shoot(spot, {SH_ORBIT, SH_KERB, SH_ORBIT, SH_CRANE}, T - 6, T + (flung ? 24 : 46), T, {{T - 5, T + 15, .075f, 5, 16}, {T + 12, T + 60, .30f}}, true);
          if (!flung) shoot(me, {SH_HELI, SH_CRANE, SH_LONG, SH_TOP}, T - 44, std::min(next, std::max((double)q.b, T + 190)), T + 14, {{T - 4, T + 46, .5f}});
        } else if (!flung)
          shoot(me, {SH_KERB, SH_CRANE, SH_LONG, SH_DOLLY}, T - 8, std::min(next, T + 150), T + 6, {{T - 5, T + 34, .28f, 8}}, true);
      } break;
      case BT_MISS:
        if (!close) shoot(me, {SH_LEAD, SH_CABIN, SH_DOLLY, SH_WHEEL, SH_NOSE}, std::max(from, T - 190), T - 20, T - 20, {});
        shoot(me, {SH_ORBIT, SH_KERB, SH_LONG, SH_HELI, SH_CRANE}, T - 26, std::min(next, T + 110), T, {{T - 10, T + 12, .16f, 14, 16}, {T - 26, T + 40, .6f}});
        break;
      case BT_SLIDE: {
        double A = (double)q.a, B = (double)q.b;
        if (!close) shoot(me, {SH_KERB, SH_LONG, SH_FOLLOW}, std::max(from, A - 70), lerp((float)A, (float)B, .32f), A + 10, {{A, B, .75f}});
        shoot(me, {SH_WHEEL, SH_DOLLY, SH_ORBIT}, from, lerp((float)A, (float)B, .7f), T, {{A, B, .5f}});
        shoot(me, {SH_HELI, SH_LEAD, SH_LONG}, from, std::min(next, B + 80), B, {{A, B, .7f}});
      } break;
      case BT_BOOM: {
        int spot = actor(a, b, {-2, q.p + vec3{0, .5f, 0}, norm(flat(q.p - recd.head(q.t).pos) + vec3{.01f, 0, 0}), 4.3f});
        bump.push_back({q.t, 2.4f});
        if (!close) shoot(spot, {SH_LONG, SH_CRANE, SH_KERB}, std::max(from, T - 130), T - 3, T - 20, {});
        shoot(spot, {SH_KERB, SH_ORBIT, SH_LONG}, T - 4, T + 80, T + 6, {{T - 2, T + 16, .10f, 4, 18}, {T + 10, T + 90, .34f}}, true);
        shoot(spot, {SH_HELI, SH_CRANE, SH_LONG}, T - 24, std::min(next, T + 220), T + 40, {{T, T + 60, .7f}});
      } break;
      case BT_THROWN:
        bump.push_back({q.t, 1.5f});
        if (!close) shoot(me, {SH_FOLLOW, SH_DOLLY, SH_LEAD, SH_WHEEL}, std::max(from, T - 140), T, T, {{T - 14, T + 9, .6f}});
        shoot(me, {SH_ORBIT, SH_KERB, SH_LONG, SH_CRANE}, was ? T + 6 : T - 6, T + 66, T + 24,
              {{T - 4, T + 20, was ? .2f : .10f, 6, 18}, {T + 14, T + 80, .32f}}, true);
        shoot(me, {SH_LONG, SH_KERB, SH_CRANE, SH_HELI}, from, std::min(next, T + 270), T + 90, {{T + 40, T + 120, .55f}});
        break;
      case BT_FALL: {
        double A = (double)q.a, B = (double)q.b, L = B - A;
        if (!close) shoot(me, {SH_HELI, SH_TOP, SH_FOLLOW}, std::max(from, A - 90), A + L * .4, A, {{A - 6, A + 40, .5f}});
        shoot(me, {SH_LONG, SH_ORBIT, SH_KERB}, from, B - 10, lerp((float)A, (float)B, .7f), {{A, B, .4f}});
        bump.push_back({q.b, 1.6f});
        shoot(me, {SH_KERB, SH_CRANE, SH_LONG}, B - 26, std::min(next, B + 170), B + 8, {{B - 8, B + 24, .22f}});
      } break;
      case BT_SPLASH:
        if (!close) shoot(me, {SH_HELI, SH_LONG, SH_FOLLOW}, std::max(from, T - 110), T + 4, T, {});
        bump.push_back({q.t, 1.2f});
        shoot(me, {SH_LONG, SH_CRANE, SH_HELI}, T - 16, std::min(next, T + 230), T + 20, {{T - 6, T + 50, .32f}});
        break;
      default: {
        double A = std::max(from, (double)q.a), n = std::max(2.0, floor((q.b - A) / 230));
        for (int k = 0; k < (int)n; k++)
          shoot(me, {SH_DOLLY, SH_HELI, SH_LONG, SH_LEAD, SH_FOLLOW}, A + (q.b - A) * k / n, A + (q.b - A) * (k + 1) / n, A + (q.b - A) * (k + .5) / n, {});
      }
    }
  }
  if (shots.empty()) return false;
  if (Shot &z = shots.back(); z.b - z.a < 150)
    z.ramp.push_back({z.a + 20, z.b + 99, clampf((float)(z.b - z.a) / 170, .3f, 1)});  // little was recorded after it: make it last
  for (int it = 0; it < 30; it++) {
    float L = 0;
    for (auto &s : shots) L += playLen(s.a, s.b, s.ramp);
    if (L < 15.5f) break;
    for (auto &s : shots)
      for (auto &r : s.ramp) r.s = std::min(1.f, r.s * 1.05f);
  }
  return true;
}

bool Replay::step(float dt, float &sdt) {
  Shot &s = shots[cur];
  total += dt;
  shotT += dt;
  jolt += dt;
  s.speed = rate(t, s.ramp, s.pace);
  double t0 = t;
  t += dt * 120 * s.speed;
  sdt = dt * s.speed;
  for (auto &e : bump)
    if (t0 < e.first && t >= e.first) jolt = 0, joltK = e.second;
  bool cut = t >= s.b;
  if (cut) {
    if (cur + 1 >= shots.size()) {
      t = s.b;
      back = 0;
      return false;
    }
    double c = shots[cur + 1].a;
    t = fabs(c - s.b) < 1 ? t : c;
    cur++;
    shotT = 0;
    shots[cur].speed = rate(t, shots[cur].ramp, shots[cur].pace);
    if (shots[cur].whip) snd.play(SX_WHOOSH, .5f, 0, .8f);
  }
  recd.sample(t, snap);
  return true;
}

View Replay::view() {
  const Shot &s = shots[cur];
  const Motion &mo = cast[s.who];
  float n = total * 1.5f + seed;
  vec3 e, a, c = mo.body.at(t);
  View v;
  int id = bodyAt(mo.who, (long)t).veh;
  bool rig = bolted(s.type) && id >= 0 && snap.veh_[id].kind >= 0;
  if (rig) {
    mount(s, snap.veh_[id], e, a);
    v.up = norm(lerp(vec3{0, 1, 0}, qrot(snap.veh_[id].q, {0, 1, 0}), .92f));
    c = a;
  } else
    e = s.eye.at(t), a = s.aim.at(t);
  if (s.type == SH_TOP) v.up = s.dir;
  float left = (float)(s.b - t) / (120 * s.speed), w = 0;
  if (s.whip && shotT < .20f)
    w = -(1 - shotT / .20f);
  else if (cur + 1 < shots.size() && shots[cur + 1].whip && left < .13f)
    w = 1 - left / .13f;
  if (w != 0) a = e + qrot(qaxis(v.up, w * fabsf(w) * .95f * (cur & 1 ? 1 : -1)), a - e);
  vec3 f = norm(a - e), r = norm(cross(f, v.up)), up = cross(r, f);
  float L = len(a - e), z = std::min(1.f, lens(s, t, e) * 1.2f);
  float hx = sinf(n * 1.1f) + .6f * sinf(n * 2.7f + 1) + .25f * sinf(n * 6.1f), hy = sinf(n * 1.3f + 2) + .6f * sinf(n * 3.1f + 4) + .25f * sinf(n * 7.3f + 2),
        hit = jolt < .7f ? expf(-9 * jolt) * sinf(jolt * 44) * joltK : 0;
  if (rig) {
    float q = total * 38, k = sat(len(snap.vel) / 30) * .30f;
    hx += (sinf(q) + sinf(q * 1.7f + 1)) * k;
    hy += (sinf(q * 1.3f + 2) + sinf(q * 2.1f)) * k;
  }
  a += (r * hx + up * (hy + hit * 2.4f)) * (L * .0085f * s.shake * (s.type == SH_LONG || s.type == SH_HELI ? z : 1));
  e += (r * hy + up * hx) * (.012f * s.shake * (rig ? .3f : 1));
  eye = e;
  at = a;
  v.eye = e;
  v.at = a;
  v.fov = lens(s, t, e);
  v.roll = (sinf(n * .7f) * .012f + (s.fov > 1.2f && !rig && s.type != SH_KERB ? -.03f * s.side : 0)) * std::min(1.f, s.shake + .3f);
  v.vhs = film ? .16f : .45f;
  v.dof = s.dof;
  v.focus = dot(c - e, f);
  if (w != 0) v.dof = std::max(v.dof, fabsf(w) * 1.4f), v.focus = lerp(v.focus, .35f, sat(fabsf(w) * 3));
  v.sat = film ? 1.08f : 1.04f;
  v.fade = smooth(0, .16f, total) * (cur + 1 == shots.size() ? smooth(0, .24f, (float)(s.b - t) / (120 * s.speed)) : 1);
  if (s.flash) v.fade *= 1 + 1.6f * expf(-shotT * 26);
  return v;
}
