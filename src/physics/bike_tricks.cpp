// BikeSim: quarter pipes, the air, pegs on metal and riding along walls.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

#include "audio/synth.h"
#include "core/math.h"
#include "physics/bike_sim.h"
#include "render/fx.h"
#include "replay/stunts.h"
#include "vehicles/bike_art.h"
#include "vehicles/vehicle.h"
#include "world/world.h"
#include "world/world_types.h"

// ---- quarter pipes: the wheels follow the curve ----
void BikeSim::quarterEntry(const WheelHit *w) {
  int qi = -1;
  for (int i = 0; i < 2; i++)
    if (w[i].id >= 0 && W.sol[w[i].id].t == SOL_QUARTER) qi = w[i].id;
  if (qi < 0) {
    b.vq = -1;
    return;
  }
  const Solid &q = W.sol[qi];
  float u, v;
  q.local(c.p.x, c.p.z, u, v);
  if (fabsf(v) > q.hz || u > q.hx || u < -q.hx - s.axF - .15f) return;
  if (c.p.y > q.yb - .15f) return;
  b.mode = BM_QUARTER;
  b.vq = qi;
  b.man = 0;
  b.vp = c.p;
  b.vp.y = quarterTop(q, c.p);
  b.s = b.s / std::max(.4f, cosf(b.th));
  b.vl = 0;
  b.rev = 0;
  ease();
  b.blend = .45f;
}

float BikeSim::quarterTop(const Solid &q, vec3 p) {
  float u, v;
  q.local(p.x, p.z, u, v);
  return u < -q.hx ? q.ya : q.top(u);
}

vec3 BikeSim::along(const Solid &q, vec3 p, vec3 &d, float dist) const {
  const int N = 6;
  float h = dist / N;
  for (int i = 0; i < N; i++) {
    float u, v, sl = 0;
    q.local(p.x, p.z, u, v);
    if (u > q.hx) {
      p += d * h;
      continue;
    }
    if (u > -q.hx) q.top(u, &sl);
    vec3 n = norm(vec3{-sl * q.cs, 1, -sl * q.sn});
    vec3 e = projPlane(d, n);
    if (len(e) > .01f) d = norm(e);
    p += d * h;
    q.local(p.x, p.z, u, v);
    if (u <= q.hx) p.y = u < -q.hx ? q.ya : q.top(u);
  }
  return p;
}

void BikeSim::quarter() {
  const Solid &q = W.sol[b.vq];
  float u, v, sl = 0;
  q.local(b.vp.x, b.vp.z, u, v);
  if (u > -q.hx) q.top(std::min(u, q.hx), &sl);
  vec3 o{q.cs, 0, q.sn}, n = norm(vec3{-sl * q.cs, 1, -sl * q.sn}), d = F();
  const VehCtl &in = c.in;
  d = norm(d + vec3{0, -dot(d, n) / std::max(n.y, .05f), 0});
  float asp = fabsf(b.s), steer = in.steer * lerp(1.f, .75f, sat(asp / 9));
  b.ln = damp(b.ln, steer * .45f * sat(asp / 3), 7, dt);
  float om = steer * std::min(3.4f, asp * tanf(t.steer) / L());
  vec3 rt = cross(d, n);
  om += dot(vec3{0, -1, 0}, rt) * 2.1f * sat(asp / 2) * sgn(b.s);
  d = norm(d + rt * (om * dt));
  b.yaw = atan2f(d.z, d.x);
  b.yawV = om;  // gravity swings the nose downhill
  float a = -BG * d.y + (in.thr > 0 && b.s < s.vmax ? std::min(s.power * 1000 / s.mass / std::max(asp, 3.f), t.accel) * in.thr * .9f : 0);
  b.s += a * dt;
  b.s -= sgn(b.s) * std::min(fabsf(b.s), (.15f + in.brk * s.brake * BG * .8f) * dt);
  vec3 e = d * sgn(b.s);
  vec3 p1 = along(q, b.vp, e, fabsf(b.s) * dt);
  vec3 vel = (p1 - b.vp) / dt;
  b.vp = p1;
  q.local(b.vp.x, b.vp.z, u, v);
  c.v = vel;
  if (fabsf(v) > q.hz) {
    c.p = b.vp;
    b.vy = vel.y;
    b.s = dot(vel, F());
    toAir(false);
    return;
  }
  if (u < -q.hx - s.axF - .2f) {
    b.mode = BM_ROLL;
    c.p = b.vp;
    b.th = 0;
    b.thV = 0;
    b.vy = 0;
    b.comp[0] = BIKE_SAG * g.susF;
    b.comp[1] = BIKE_SAG * g.susR;
    b.vq = -1;
    if (b.s < -.5f) b.rev = PI * (in.steer < 0 ? -1.f : 1.f);
    return;
  }
  if (bmx) {
    if (in.jump)
      b.crouch = std::min(1.f, b.crouch + dt / .32f);
    else if (b.crouch > 0 && dot(vel, o) > .5f && u > -q.hx * .2f) {
      float rise = 2 * BG * std::max(0.f, q.yb - b.vp.y), e2 = len(vel) * len(vel) - rise;
      if (e2 > 0) {
        float s2 = sqrtf(e2) + 1.9f * b.crouch;
        b.s = sqrtf(s2 * s2 + rise) * sgn(b.s);
      }
      b.crouch = 0;
      bikeSfx(c, SX_POP, .4f, .8f);
    } else if (!in.jump)
      b.crouch = 0;
  }
  if (u >= q.hx - .015f || b.vp.y > q.yb - .01f) {
    lip(q, vel, o);
    return;
  }
  vec3 df = d, dr = -d;
  vec3 pf = along(q, b.vp, df, s.axF), pr = along(q, b.vp, dr, -s.axR), ch = norm(pf - pr);
  c.p = pr + ch * -s.axR;
  b.th = asinf(clampf(ch.y, -1, 1));
  b.yaw = len(flat(ch)) > .05f ? atan2f(ch.z, ch.x) : b.yaw;
  float side = dot(norm(projPlane(n, ch)), Rt());
  b.bank = damp(b.bank, asinf(clampf(side, -1, 1)) * .9f, 10, dt);
  for (int i = 0; i < 2; i++) b.comp[i] = damp(b.comp[i], (i ? g.susR : g.susF) * std::min(.95f, BIKE_SAG + asp * asp / q.R * .012f), 14, dt);
  c.contact[0] = c.contact[2] = true;
  if (bump(c.v)) return;
}

void BikeSim::lip(const Solid &q, vec3 vel, vec3 o) {
  c.p = b.vp;
  c.v = vel;
  if (vel.y < 1.7f || down(K_DOWN)) {
    c.v = o * std::max(1.5f, dot(vel, o)) + vec3{0, std::max(vel.y * .9f, 2.4f), 0};
    b.th = std::min(b.th, 1.0f);
    toAir(true);
    ease();
    return;
  }
  float al = dot(vel, vec3{-q.sn, 0, q.cs});
  float side = c.in.steer != 0 ? sgn(c.in.steer) : fabsf(al) > .5f ? sgn(al) : 1.f;
  toAir(false);
  b.vert = true;
  b.airT = 0;
  b.vu = q.hx - .30f;
  b.psi = 0;
  b.psiV = side * .5f;
  b.chi = 0;
  b.slope = side;
  ease();
  if (me) bikeCue(0);
  bikeSfx(c, SX_CLANK, .3f);
}

void BikeSim::vertAir() {
  const Solid &q = W.sol[b.vq];
  vec3 o{q.cs, 0, q.sn}, sd{-q.sn, 0, q.cs};
  float u, v;
  b.airT += dt;
  c.v.y -= BG * dt;
  q.local(b.vp.x, b.vp.z, u, v);
  if (fabsf(v) > q.hz + .3f) {
    b.vert = false;
    b.yaw = trackYaw(b, c.v);
    b.th = -.3f;
    ease();
    return;
  }
  float dy = b.vp.y - q.top(b.vu), kk = c.v.y * c.v.y + 2 * BG * dy;
  b.tl = kk > 0 ? (c.v.y + sqrtf(kk)) / BG : 0;
  float now = dot(c.v, o);
  c.v += o * (damp(now, clampf((b.vu - u) / std::max(b.tl, .10f), -2.2f, 2.2f), 14, dt) - now);
  b.vp += c.v * dt;
  float st = c.in.steer;
  if (st != 0)
    b.psiV = damp(b.psiV, st * 7.6f, 6, dt);
  else {
    float a = b.psi + b.psiV * .22f, goal = PI * (2 * roundf((a - PI * b.slope) / TAU) + b.slope);
    b.psiV = damp(b.psiV, clampf((goal - b.psi) / std::max(.10f, b.tl * .85f), -8, 8), 9, dt);
  }
  b.psi += b.psiV * dt;
  flips(b.chi, 0);
  b.chi += b.thV * dt;
  b.turn = b.psi;
  vec3 U = norm(o * -1.f + vec3{0, .18f, 0}), E = norm(projPlane({0, 1, 0}, U)), S = norm(projPlane(sd, U)), f = E * cosf(b.psi) + S * sinf(b.psi);
  quat qv = qbasis(f, U);
  vec3 cg = b.vp + qrot(qv, {0, s.cgY, 0});
  qv = qmul(qv, qaxis({0, 0, 1}, b.chi));
  b.blend = std::min(1.f, b.blend + dt * 4);
  c.q = b.blend < 1 ? qlerp(b.q0, qv, smooth(0, 1, b.blend)) : qv;
  c.p = cg - qrot(c.q, {0, s.cgY, 0});
  airTricks();
  if (b.vp.y <= quarterTop(q, b.vp) + .01f && c.v.y < 0) {
    float imp = -c.v.y, e1 = fabsf(wrapPi(b.psi - PI)), e0 = fabsf(wrapPi(b.psi)), e2 = fabsf(wrapPi(b.chi));
    b.vert = false;
    b.vp.y = quarterTop(q, b.vp);
    if (std::min(e1, e0) > .95f || e2 > .95f || b.ex[BX_POSE] > .6f || trickOpen()) {
      b.yaw = atan2f(-o.z, -o.x);
      b.th = -1;
      thrown(imp, e2 > .95f ? "Under-rotated!" : "Hung up!", {0, 1, 0}, Rt() * (b.thV * .6f));
      return;
    }
    float clean = std::min(e1, e0) + e2;
    vec3 dn = o * -1.f;
    bool fakie = e0 < e1;
    b.yaw = atan2f(dn.z, dn.x) + (fakie ? PI : 0) + wrapPi(b.psi - (fakie ? 0 : PI)) * .6f;
    b.s = std::max(2.f, len(c.v)) * (clean > .5f ? .8f : .97f) * (fakie ? -1.f : 1.f);
    b.mode = BM_QUARTER;
    ease();
    b.blend = .3f;
    float n = roundf(fabsf(b.psi) / PI);
    landed(clean < .5f, imp * .4f, (int)n, (int)roundf(fabsf(b.chi) / TAU), b.chi > 0, true);
    b.th = -.9f;
    b.thV = 0;
    b.ln = 0;
  }
}

// ---- in the air ----
void BikeSim::flips(float ang, float level) {
  if (!down(K_UP)) b.wOld = false;
  if (!down(K_DOWN)) b.sOld = false;
  int want = down(K_DOWN) && !b.sOld ? 1 : down(K_UP) && !b.wOld ? -1 : 0;
  if (b.railNear && b.airT < 1.2f && fabsf(b.thV) < 3) want = 0;
  if (want && b.airT > .06f)
    b.thV = damp(b.thV, want * t.flip, 9, dt);
  else {
    float goal = level + TAU * roundf((ang + b.thV * .20f - level) / TAU);
    b.thV = damp(b.thV, clampf((goal - ang) / std::max(.12f, std::min(b.tl, .9f) * .7f), -t.flip, t.flip), 8, dt);
  }
}

void BikeSim::airTricks() {
  if (!me || b.airT < .04f) return;
  auto pace = [&](float left, float full) { return TAU / full * clampf(left / TAU * full / std::max(.05f, b.tl - .04f), 1, 1.4f); };
  if (bmx) {  // spins hurry a little to be done before the wheels touch, and do not start when they cannot be
    if (b.barAsk > 0 && b.barGo - b.ex[BX_BARS] < 3 && b.ex[BX_POSE] < .5f && b.tl > .29f) {
      b.barAsk = 0;
      b.barGo += TAU;
      bikeCue(1);
      bikeSfx(c, SX_WHOOSH, .45f, 1.2f);
    }
    if (b.whipAsk > 0 && b.whipGo - b.ex[BX_WHIP] < 3 && b.ex[BX_POSE] < .5f && b.tl > .40f) {
      b.whipAsk = 0;
      b.whipGo += TAU;
      bikeCue(1);
      bikeSfx(c, SX_WHOOSH, .5f, .85f);
    }
    spinUp(b.ex[BX_BARS], b.barGo, pace(b.barGo - b.ex[BX_BARS], .36f), b.barN, "Barspin", 200);
    spinUp(b.ex[BX_WHIP], b.whipGo, pace(b.whipGo - b.ex[BX_WHIP], .50f), b.whipN, "Tailwhip", 300);
  }
  static const struct {
    int key, pose;
    const char *name;
    float pts;
    bool bmx, moto;
  } T[] = {{K_SHOVE, BZ_TABLE, "Tabletop", 200, true, false},   {K_SHOVE, BZ_TABLE, "Whip", 200, false, true},
           {K_TRE, BZ_SUPERMAN, "Superman", 350, true, true},   {K_HARD, BZ_CANCAN, "Can-Can", 220, true, true},
           {K_IMP, BZ_NOHAND, "No-Hander", 260, true, true},    {K_INDY, BZ_XUP, "X-Up", 200, true, false},
           {K_INDY, BZ_CLIFF, "Cliffhanger", 420, false, true}, {K_METHOD, BZ_NOFOOT, "No-Footer", 200, true, false},
           {K_METHOD, BZ_LAZY, "Lazyboy", 450, false, true},    {K_KICK, BZ_HEEL, "Heel Clicker", 300, false, true},
           {K_HEEL, BZ_NACNAC, "Nac-Nac", 250, false, true}};
  int now = 0;
  bool free = b.barGo - b.ex[BX_BARS] < .1f && b.whipGo - b.ex[BX_WHIP] < .1f && (b.tl > .13f || b.airT + b.tl > 1.1f);
  if (free)
    for (auto &q : T)
      if ((bmx ? q.bmx : q.moto) && down(q.key) && (!b.hold || b.hold == q.pose)) {
        now = q.pose;
        if (b.hold != now) {
          b.hold = now;
          b.holdT = 0;
          b.named = false;
          bikeCue(1);
          bikeSfx(c, SX_WHOOSH, .35f);
        }
        b.pose = now;
        b.holdT += dt;
        if (!b.named && b.holdT > .16f) {
          b.named = true;
          bikeTrick(q.name, q.pts);
        }
        if (b.named) bikeHold(220, dt);
        break;
      }
  if (!now) b.hold = 0;
  b.ex[BX_POSE] = clampf(b.ex[BX_POSE] + (now ? dt / .20f : -dt / .17f), 0, 1);
}

void BikeSim::spinUp(float &a, float goal, float rate, int &n, const char *name, float pts) {
  if (goal - a < .001f) return;
  float a0 = a;
  a = std::min(goal, a + rate * dt);
  if (floorf(a / TAU + .001f) > floorf(a0 / TAU + .001f)) {
    n++;
    static const char *M[] = {"", "Double ", "Triple ", "Quad "};
    bikeTrick(std::string(M[std::min(n - 1, 3)]) + name, pts * n);
    bikeSfx(c, SX_CATCH, .45f);
  }
}

void BikeSim::air() {
  for (float &q : b.comp) q *= expf(-12 * dt);
  if (b.vert) {
    vertAir();
    return;
  }
  b.airT += dt;
  b.noGrind = std::max(0.f, b.noGrind - dt);
  if (me ? fmodf(b.airT, .04f) < dt : fmodf(b.airT, .2f) < dt)
    predict();
  else
    b.tl = std::max(0.f, b.tl - dt);
  vec3 cgL{0, s.cgY, 0}, cg = c.p + qrot(rot(b.ln + b.bank), cgL);
  c.v.y -= BG * dt;
  cg += c.v * dt;
  float st = c.driver >= 0 ? c.in.steer : 0, ty = trackYaw(b, c.v), per = bmx ? PI : TAU, back = bmx ? 1 : 1.7f;
  if (b.railNear && c.v.y < 1.5f && fabsf(b.yawV) < 2 && b.airT < 1.2f) st = 0;  // steering towards a rail picks the grind instead of a spin
  if (st != 0 && b.airT > .05f)
    b.yawV = damp(b.yawV, st * t.spin, bmx ? 7 : 4, dt);
  else {
    float a = b.yaw + b.yawV * .20f, goal = ty + per * roundf((a - ty) / per);
    b.yawV = damp(b.yawV, clampf((goal - b.yaw) / std::max(.12f, std::min(b.tl, 1.f) * .8f), -t.spin * back, t.spin * back), 8, dt);
  }
  b.yaw += b.yawV * dt;
  b.turn += b.yawV * dt;
  flips(b.th, (fabsf(wrapPi(b.yaw - ty)) > PI / 2 ? -b.slope : b.slope) + (b.popped && bmx ? .42f * smooth(.38f, .05f, b.airT) : 0));
  b.th += b.thV * dt;
  float lt = st * (bmx ? .28f : .42f) * sat(b.tl * 2 - .3f);
  b.lnV += (40 * (lt - b.ln) - 9 * b.lnV) * dt;
  b.ln += b.lnV * dt;
  b.bank = damp(b.bank, 0, 5, dt);
  c.p = cg - qrot(rot(b.ln + b.bank), cgL);
  airTricks();
  if (bmx && b.airT > .05f && !b.noGrind && c.v.y < 2 && seekRail()) return;
  vec3 v0 = c.v, ah = c.p + norm(flat(c.v) + F() * .01f) * .45f;
  if (len(flat(c.v)) > 1.5f) {
    Ground up = W.ground(ah.x, ah.z, c.p.y + .48f);
    if (up.y > c.p.y + .02f && up.y > W.ground(c.p.x, c.p.z, c.p.y + .2f).y + .08f) {
      c.p.y += (up.y + .02f - c.p.y) * std::min(1.f, 24 * dt);
      c.v.y = std::max(c.v.y, .9f);
    }
  }  // the wheels just make it over an edge
  if (bump(c.v)) return;
  if (bmx && len(c.v - v0) > .3f && wallRide(v0)) return;
  if (c.p.y < W.ground(c.p.x, c.p.z, c.p.y + 1).y - .25f && b.airT > .1f) {
    Ground gg = W.ground(c.p.x, c.p.z, c.p.y + 1);
    c.p.y = gg.y;
  }
  // touchdown
  vec3 f = F();
  float lift = 0;
  WheelHit best{};
  bool touch = false;
  for (int i = 0; i < 2; i++) {
    float hy = s.wheelR - BIKE_SAG * (i ? g.susR : g.susF);
    vec3 hub = c.p + qrot(rot(b.ln + b.bank), {i ? s.axR : s.axF, hy, 0});
    WheelHit w = wheelProbe(hub, f, s.wheelR);
    if (w.lift > 0 && dot(c.v, w.n) < .5f) {
      if (!touch || w.lift > lift) {
        lift = w.lift;
        best = w;
      }
      touch = true;
    }
  }
  vec3 head = c.p + qrot(rot(b.ln + b.bank), {-.05f, 1.30f, 0});
  bool dome = c.driver >= 0 && head.y < W.ground(head.x, head.z, std::max(head.y, c.p.y) + .3f).y + .10f;
  if (dome) {
    thrown(std::max(4.f, -c.v.y), "On your head!", {0, 1, 0}, Rt() * b.thV * .5f);
    return;
  }
  if (touch && b.airT > .03f) touchdown(best, lift);
}

void BikeSim::touchdown(const WheelHit &w, float lift) {
  vec3 f = F();
  float sl = atan2f(-dot(w.n, f), w.n.y), e = wrapPi(b.th - sl), e2 = fabsf(b.ln), d = wrapPi(b.yaw - trackYaw(b, c.v)), sp = len(flat(c.v)),
        imp = std::max(0.f, -dot(c.v, w.n));
  bool fakie = fabsf(d) > PI / 2;
  float ds = sp < 1.5f ? 0 : fakie ? PI - fabsf(d) : fabsf(d);
  const char *why = nullptr;
  if (c.driver >= 0 && b.airT < .28f && !b.popped) {
    if (fabsf(e) > .9f) b.th = sl + sgn(e) * .9f, b.thV *= .2f;
  } else if (c.driver >= 0) {
    if (e < -.95f)
      why = "Over the bars!";
    else if (e > 1.15f)
      why = "Looped it!";
    else if (e2 > .95f)
      why = "Low side!";
    else if (ds > .95f && sp > 3)
      why = "Sideways!";
    else if (fakie && !bmx && sp > 3)
      why = "Backwards!";
    else if (b.ex[BX_POSE] > .62f && b.hold != BZ_XUP)
      why = "Hands on the bars!";
    else if (trickOpen())
      why = "Didn't catch it!";
    else if (imp > t.drop)
      why = "Too high!";
  }
  if (why) {
    b.vy = c.v.y;
    thrown(std::max(4.f, std::max(imp, sp * .5f)), why, {0, 1.2f, 0}, Rt() * (e < 0 ? -4.f : b.thV * .7f) + f * (sgn(b.ln) * e2 * 3));
    return;
  }
  c.p.y += std::min(lift, .25f) * .5f;
  b.mode = BM_ROLL;
  b.landT = 0;
  int flip = (int)roundf(fabsf(b.th - b.th0) / TAU);
  bool back = b.th > b.th0;
  b.th = wrapPi(b.th);
  b.s = dot(c.v, f);
  b.vl = dot(c.v, Rt());
  b.vy = c.v.y;
  b.comp[0] = b.comp[1] = 0;
  b.off = 0;
  b.thV *= .3f;
  b.lnV = 0;
  b.man = 0;
  if (fakie && sp > 1) {
    b.rev = b.turn >= 0 ? fmodf(TAU - d, TAU) : -fmodf(TAU + d, TAU);
  }
  bool clean = fabsf(e) < .5f && ds < .5f && imp < t.drop * .7f;
  landed(clean, imp, (int)roundf(fabsf(b.turn) / PI), flip, back, false);
  if (me && c.in.lean > .5f) b.manKey = false;
}

void BikeSim::landed(bool clean, float imp, int halves, int flip, bool back, bool vert) {
  bikeSfx(c, SX_LAND, .25f + .5f * sat(imp / 9), bmx ? 1.f : .8f);
  if (imp > 3) fx.burst(c.p, c.v * .15f, (int)std::min(14.f, imp), .8f, {.7f, .66f, .6f}, .14f, .07f, 1, -.1f, .7f);
  if (imp > 6) bikeSfx(c, SX_THUD, .3f);
  if (b.airT > .9f) gEvents.push(EV_AIR, c.p, b.airT, c.id, c.driver);
  b.ex[BX_BARS] = b.ex[BX_WHIP] = b.barGo = b.whipGo = 0;
  b.hold = 0;
  if (!me) return;
  int deg = halves * 180;
  const char *fl = flip ? back ? "Backflip" : "Frontflip" : "";
  bool real = b.popped || b.airT > .45f;
  if (flip && vert)
    bikeTrick(std::string(flip > 1 ? "Double " : "") + (back ? "Flair" : "Front Flair"), 1100 * flip);
  else if (flip && halves >= 2)
    bikeTrick(fmt("%sCork %d", flip > 1 ? "Double " : "", deg), 900 * flip + 250 * halves);
  else if (flip)
    bikeTrick(std::string(flip > 2 ? "Triple " : flip > 1 ? "Double " : "") + fl, (bmx ? 700 : 900) * flip * flip);
  else if (b.barN && halves >= 2)
    bikeTrick("Truckdriver", 500);
  else if (b.whipN && halves >= 2)
    bikeTrick(fmt("%d Whip", deg), 250 * halves);
  else if (halves >= (vert ? 2 : 1) && real)
    bikeTrick(fmt("%d", deg), vert ? 180 * (halves - 1) : 100 * halves * (bmx ? 1.f : 2.5f));
  else if (vert && b.airT > .7f)
    bikeTrick("Air", 120);
  if (b.airT > 1.15f && !vert) bikeTrick(fmt("%.1f s Air", b.airT), b.airT * 160);
  if (vert || real || b.airT > .5f)
    bikeLand(clean);
  else
    bikeDown();
}

// ---- pegs on metal and stone ----
bool BikeSim::findRail(vec3 at, float rad, float lo, float hi, RailAt &o) const {
  float best = 1e9f;
  vec3 f = norm(flat(c.v));
  for (int i : W.railList(at, 2.f)) {
    const Rail &q = W.rails[i];
    if (i == b.lastRail && b.noGrind > 0) continue;
    for (size_t j = 1; j < q.p.size(); j++) {
      vec3 a = q.p[j - 1], e = q.p[j] - a;
      float Le = len(e);
      if (Le < .05f) continue;
      vec3 d = e / Le;
      float x = clampf(dot(at - a, d), 0, Le);
      vec3 p = a + d * x;
      float dy = at.y + s.wheelR - p.y, dx = len(flat(at - p));
      if (dy < lo || dy > hi || dx > rad || len(flat(d)) < .5f) continue;
      if (fabsf(dot(norm(flat(d)), f)) < .35f) continue;
      if (dx + fabsf(dy) < best) {
        best = dx + fabsf(dy);
        o = {i, q.d[j - 1] + x, p, d};
      }
    }
  }
  return best < 1e8f;
}

bool BikeSim::seekRail() {
  RailAt q;
  if (findRail(c.p, .46f, -.26f, .10f, q) && c.v.y < .6f) {
    grindOn(q);
    return true;
  }
  if (c.v.y < 1 && findRail(c.p, .95f, -.05f, 1.1f, q)) {
    vec3 off = flat(q.p - c.p);
    off = projPlane(off, norm(flat(q.d)));
    c.v += off * (9.f * dt);
    c.v.y -= 11 * dt;
  }
  return false;  // a little help lining up
}

void BikeSim::grindOn(const RailAt &q) {
  float along = dot(c.v, q.d);
  vec3 dd = q.d * sgn(along), rr{-dd.z, 0, dd.x};
  float a = wrapPi(b.yaw - atan2f(dd.z, dd.x));
  if (fabsf(a) > PI / 2) a = wrapPi(a + PI);
  const Rail &rl = W.rails[q.i];
  float off = dot(c.p - q.p, rr);
  b.gSide = rl.side ? (rl.side * sgn(along) > 0 ? -1.f : 1.f) : off >= 0 ? 1.f : -1.f;  // which side the bike hangs on
  b.mode = BM_GRIND;
  b.rail = q.i;
  b.gs = q.s;
  b.gv = std::max(2.8f, fabsf(along));
  b.gT = 0;
  b.bal = 0;
  b.balV = 0;
  b.snap = c.p;
  ease();
  int st = (int)c.in.steer;
  bool fw = down(K_UP) && !b.wOld, bk = down(K_DOWN);
  b.gType = fabsf(a) > .8f ? 5 : bk ? 1 : fw ? 2 : st && st * b.gSide < 0 ? 3 : st ? 4 : 0;
  static const char *N[] = {"Double Peg", "Icepick", "Toothpick", "Feeble", "Smith", "Sprocket Slide"};
  static const float P[] = {120, 220, 260, 200, 220, 240};
  if (me) {
    bikeCue(2);
    landedTurns();
    const bool again = bikeAgain(q.i);
    bikeTrick(N[b.gType], P[b.gType] * (again ? .5f : 1), !again);
  }
  bikeSfx(c, SX_CLANK, .6f, .9f);
  fx.sparks(q.p, c.v, 8);
  b.ex[BX_BARS] = b.ex[BX_WHIP] = b.barGo = b.whipGo = 0;
  b.hold = 0;
}

void BikeSim::landedTurns() {
  int h = (int)roundf(fabsf(b.turn) / PI);
  if (h >= 1 && b.airT > .2f) bikeTrick(fmt("%d In", h * 180), 90 * h);
  b.turn = 0;
}

void BikeSim::grind() {
  const Rail &q = W.rails[b.rail];
  vec3 d, p;
  if (q.p.size() > 1) p = q.at(b.gs, &d);
  if (q.p.size() < 2 || len(p - c.p) > 4) {
    offRail(0, {0, 0, 0}, false);
    return;
  }  // its street was unloaded, or something knocked the thing over
  float dir = 1;
  if (dot(d, yawDir(b.railYaw)) < 0 && b.gT > 0) dir = -1;
  if (b.gT <= 0) dir = sgn(dot(c.v, d));
  d = d * dir;
  b.railYaw = atan2f(d.z, d.x);
  b.gT += dt;
  b.gv += (-BG * d.y * .8f - .55f) * dt;
  b.gs += dir * b.gv * dt;
  vec3 rr = norm(cross(flat(d), vec3{0, 1, 0}));
  float hard = .8f + b.gT * .30f, drift = sinf(b.gT * 2.7f + c.gen + b.rail) * .5f + sinf(b.gT * 4.3f) * .3f;
  b.balV = damp(b.balV, (b.bal * 1.6f + drift * .5f) * hard, 6, dt);
  b.bal += (b.balV + (b.gT > .15f ? c.in.steer * 2.3f : 0)) * dt;
  if (me) bikeHold(140, dt);
  b.scrape += dt;
  bool metal = q.surf == SF_METAL;
  if (metal && bikeNear(c))
    for (int n = fx.rate(9, 46, dt); n > 0; n--) fx.sparks(p + rr * (b.gSide * .04f), d * (-b.gv * .3f), 1);
  static const float Y[] = {0, .06f, -.05f, -.22f, .20f, 1.35f}, T[] = {0, .52f, -.46f, .10f, -.10f, 0}, H[] = {-.225f, -.225f, -.225f, -.18f, -.18f, .02f};
  int g_ = b.gType;
  float out = b.gType == 5 ? 0 : .115f;
  b.yaw = atan2f(d.z, d.x) + Y[g_] * b.gSide;
  b.th = damp(b.th, asinf(clampf(d.y, -1, 1)) + T[g_], 12, dt);
  b.ln = b.bal * .38f + (g_ == 5 ? 0 : -b.gSide * .06f);
  b.bank = 0;
  b.lnV = b.thV = b.yawV = 0;
  b.s = b.gv;
  b.vl = 0;
  float px = g_ == 1 || g_ == 3 ? s.axR : g_ == 2 || g_ == 4 ? s.axF : 0;
  vec3 want = p + rr * (b.gSide * out);
  pose();
  vec3 peg = qrot(rot(b.ln), {px, s.wheelR + H[g_] + .225f, 0});
  want = want - peg + vec3{0, .02f, 0};
  if (g_ != 0 && g_ != 5) want += d * (px * cosf(b.th));
  float e = sat(b.gT / .10f);
  c.p = lerp(b.snap + d * (b.gv * b.gT), want, e);
  c.v = d * b.gv;
  c.contact[0] = c.contact[2] = false;
  if (c.in.jump)
    b.crouch = std::min(1.f, b.crouch + dt / .30f);
  else if (b.crouch > 0) {
    float ch = b.crouch;
    b.crouch = 0;
    offRail(2.6f + 2.4f * ch, rr * (c.in.steer * 1.6f + b.gSide * .5f), true);
    return;
  }
  if (fabsf(b.bal) > 1) {
    offRail(1.0f, rr * (sgn(b.bal) * 1.6f), false);
    if (b.gv > 7) {
      fall(b.gv * .6f, "Lost the grind!");
    }
    return;
  }
  if ((!q.closed && (b.gs <= 0 || b.gs >= q.total)) || b.gv < .9f) {
    offRail(1.3f, rr * (b.gSide * .4f), false);
    return;
  }
  vec3 v0 = c.v, n;
  bool jam;
  float hit = walls(n, jam);
  if (hit > 3 && dot(n, d) < -.5f) {
    if (hit > t.wall) {
      thrown(hit, "Slammed!", {0, 2, 0}, rr * -4.f);
      return;
    }
    c.v = v0 * .2f;
    offRail(1, rr * b.gSide, false);
  }
}

void BikeSim::offRail(float up, vec3 side, bool pop) {
  if (me) bikeCue(5);
  b.lastRail = b.rail;
  b.noGrind = pop ? .25f : .5f;
  b.rail = -1;
  c.v = c.v + side + vec3{0, up, 0};
  b.th = clampf(b.th, -.4f, .5f);
  b.s = dot(c.v, F());
  toAir(pop);
  ease();
  if (pop) bikeSfx(c, SX_POP, .5f, .85f);
}

// ---- riding along a wall ----
bool BikeSim::wallRide(vec3 v0) {
  vec3 n = norm(c.v - v0);
  n = flat(n);
  if (len(n) < .7f || !down(K_OLLIE) || b.vert || b.airT < .08f) return false;
  n = norm(n);
  vec3 al = projPlane(v0, n);
  al = flat(al);
  float sp = len(al);
  if (sp < 3.2f || c.p.y < W.ground(c.p.x, c.p.z, c.p.y).y + .35f) return false;
  vec3 p = c.p + vec3{0, .6f, 0};
  if (W.ray(p, -n, 1.6f, true) > 1.5f) return false;
  b.mode = BM_WALL;
  b.wn = n;
  b.wallT = 0;
  b.yaw = atan2f(al.z, al.x);
  c.v = norm(al) * sp + vec3{0, std::max(v0.y, 1.4f), 0};
  ease();
  bikeCue(2);
  bikeTrick("Wall Ride", 300);
  bikeSfx(c, SX_CURB, .6f);
  return true;
}

void BikeSim::wall() {
  b.wallT += dt;
  c.v.y -= BG * .42f * dt;
  vec3 n = b.wn, p = c.p + n * .4f + vec3{0, .25f, 0};
  float d = W.ray(p, -n, 1.4f, true);
  c.p += c.v * dt;
  bikeHold(260, dt);
  quat q = qbasis(norm(c.v + vec3{0, .4f, 0}), norm(n + vec3{0, .35f, 0}));
  b.blend = std::min(1.f, b.blend + dt * 7);
  c.q = qlerp(b.q0, q, smooth(0, 1, b.blend));
  Ground gr = W.ground(c.p.x, c.p.z, c.p.y + .1f);
  if (d < 1.3f) c.p += -n * (std::min(d - .42f, .06f));
  bool go = !down(K_OLLIE);
  if (go || d > 1.3f || b.wallT > 1.1f || c.p.y < gr.y + .1f) {
    vec3 out = n * (go ? 3.0f : 1.6f) + vec3{0, go ? 3.2f : .6f, 0};
    c.v += out;
    b.yaw = atan2f(c.v.z, c.v.x);
    b.th = 0;
    b.ln = 0;
    b.thV = b.lnV = 0;
    b.noGrind = 0;
    toAir(go);
    ease();
    if (go) bikeSfx(c, SX_POP, .5f, .85f);
  }
}
