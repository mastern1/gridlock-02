#include "physics/bike_sim.h"

#include <algorithm>
#include <cstring>

#include "audio/synth.h"
#include "map/map.h"
#include "physics/bend.h"
#include "physics/damage.h"
#include "render/environment.h"
#include "render/fx.h"
#include "replay/stunts.h"
#include "vehicles/garage.h"
#include "world/world.h"

// ---- two wheels --------------------------------------------------------------
// Motorcycles and the BMX. On the ground a bike is a sprung body on two rolling wheels that steers by leaning; in the air it is heading, pitch and lean about
// its centre of mass; quarter pipes, rails and walls have their own ways of moving; once it has thrown its rider it is a rigid body like any other.

// Scoring lives with the other tricks in the stunts module, which comes later in the file.

VehCtl bikeCtl(const Input &in, const Vehicle &c) {
  VehCtl k;
  bool w = in.down[K_UP], s = in.down[K_DOWN];
  float sp = c.speed();
  k.thr = w ? 1.f : 0;
  if (s) {
    if (sp > .8f || w)
      k.brk = c.s().cls == VC_BICYCLE && gBikes[c.id].man > 0 ? 0 : 1;
    else
      k.thr = -.6f;
  }
  k.steer = (in.down[K_RIGHT] ? 1.f : 0) - (in.down[K_LEFT] ? 1.f : 0);
  k.horn = in.down[K_HORN];
  k.lean = in.down[K_MANUAL] || in.down[K_X] ? 1.f : 0;
  if (c.s().cls == VC_BICYCLE)
    k.jump = in.down[K_OLLIE];
  else
    k.hand = in.down[K_OLLIE];
  gBikeIn.in = in;
  gBikeIn.id = c.id;
  return k;
}

WheelHit wheelProbe(vec3 hub, vec3 f, float R) {
  static const float A[] = {0, .45f, -.45f, .9f, -.9f, 1.25f, -1.25f};
  WheelHit o{-1e9f, {0, 1, 0}, -1, 0};
  for (float a : A) {
    vec3 p = hub + f * (R * sinf(a));
    Ground g = W.ground(p.x, p.z, hub.y + .04f);
    float l = g.y - (hub.y - R * cosf(a));
    if (l > o.lift) o = {l, g.n, g.id, g.surf};
  }
  return o;
}

static float bikeGrip(int surf) {
  float k = surf == SF_GRASS ? .62f : surf == SF_DIRT ? .72f : surf == SF_METAL ? .85f : 1.f;
  return k * (1 - .28f * gEnv.wet * (surf == SF_WOOD ? 1.3f : 1));
}

// True when a change of speed this large takes the rider off. Whoever hits a bike only has to change its v; the next tick throws the rider and raises EV_BAIL.
static bool bikeThrows(const Vehicle &c, vec3 dv) { return len(dv) > (c.s().cls == VC_BICYCLE ? 3.2f : 4.5f); }
void BikeSim::pose() {
  quat q = rot(b.ln + b.bank);
  b.blend = std::min(1.f, b.blend + dt * 4.5f);
  c.q = b.blend < 1 ? qlerp(b.q0, q, smooth(0, 1, b.blend)) : q;
}

void BikeSim::ease() {
  b.q0 = c.q;
  b.blend = 0;
}

// ---- the rider comes off ----
void BikeSim::thrown(float mag, const char *why, vec3 kick, vec3 spin) {
  if (c.driver >= 0) {
    gEvents.push(EV_BAIL, c.p + vec3{0, .8f, 0}, mag, c.id, c.driver);
    if (me) bikeBail(why);
    if (dot(b.fling, b.fling) == 0) b.fling = c.v;
  }
  c.driver = DR_NONE;
  c.in = VehCtl();
  b.mode = BM_TUMBLE;
  b.sleep = 0;
  b.man = 0;
  b.vert = false;
  b.rail = -1;
  c.v += kick;
  c.w = spin;
  for (float &e : b.ex) e = 0;
  b.pose = 0;
  b.crank = 0;
  c.health = std::max(.05f, c.health - mag * .012f);
  bikeSfx(c, mag > 7 ? SX_CRASH : SX_BAIL, sat(mag / 14) * .7f + .25f);
  if (mag > 9 && k == 0) c.broken |= 1u << VP_LAMP_L;
}

void BikeSim::fall(float mag, const char *why) {
  vec3 f = F(), r = Rt();
  float sd = b.ln != 0 ? sgn(b.ln) : 1;
  thrown(mag, why, {0, .8f, 0}, f * (sd * 3.2f) + r * (sgn(b.thV) * std::min(3.f, fabsf(b.thV))) + vec3{0, -b.yawV * .4f, 0});
}

float BikeSim::walls(vec3 &n, bool &jam) {
  float worst = 0;
  int met = 0;
  over = -1;
  vec3 f = F() * cosf(b.th);
  const float rad = bmx ? .22f : .28f, step = b.mode == BM_AIR ? .40f : bmx ? .24f : .37f;
  n = {0, 0, 0};
  vec3 vel = c.v;
  if (b.mode == BM_AIR && (fabsf(cosf(b.th)) < .5f || b.vert)) f = f * .3f;
  for (float x : {s.axF + s.wheelR - rad, 0.f, s.axR - s.wheelR + rad}) {
    vec3 q = c.p + f * x, q0 = q, w;
    q.y = c.p.y + x * sinf(b.th);
    if (b.mode == BM_AIR)
      q.y = std::max(q.y, c.p.y - .3f);
    else if (x != 0)
      for (float y = c.p.y, u = .16f;; u += .16f) {
        u = std::min(u, fabsf(x));
        Ground gr = W.ground(c.p.x + f.x * sgn(x) * u, c.p.z + f.z * sgn(x) * u, y + step);
        y = std::max(y - .16f, gr.y);
        if (u >= fabsf(x)) {
          q.y = std::max(q.y, y);
          break;
        }
      }  // stairs are climbed one at a time
    vec3 q1 = q;
    int who = -1;
    if (b.mode != BM_QUARTER && W.collide(q, rad, step, 1.35f, w, -1, &who)) {
      float vn = -dot(vel, w);
      int pi = W.sol[who].prop;
      if (pi >= 0 && gives(W.props[pi].kind, vn, s.mass)) {
        topple(pi, q + w * -rad + vec3{0, .5f, 0}, w, vn, vel, c.driver);
        float m = PROPS[W.props[pi].kind].mass;
        lost += vn * m / (m + s.mass);
      } else {
        vec3 d = flat(q - q1);
        c.p += d;
        if (vn > worst) {
          worst = vn;
          over = -1;
        }
        n += w;
        met++;
      }
    }
    for (auto &o : cars.v) {
      if (!o.on || o.id == c.id || fabsf(o.p.x - q0.x) > 7 || fabsf(o.p.z - q0.z) > 7) continue;
      const VehSpec &e = o.s();
      vec3 l = o.local(c.p + f * x + vec3{0, .4f, 0});
      if (l.y > e.cy + e.half.y * (o.s().cls == VC_CAR ? .85f : 1.f) || l.y < -1) continue;
      float dx = e.half.x + rad - fabsf(l.x), dz = e.half.z + rad - fabsf(l.z);
      if (dx <= 0 || dz <= 0) continue;
      vec3 w2 = dx < dz ? o.dir({sgn(l.x), 0, 0}) : o.dir({0, 0, sgn(l.z)});
      c.p += flat(w2) * std::min(dx, dz);
      float vn = -dot(vel - o.v, w2);
      if (vn > 0) {
        if (vn > worst) {
          worst = vn;
          over = o.id;
        }
        if (vn > 3 && c.driver >= 0) gEvents.push(EV_CRASH, q0, vn, o.id, c.driver);
        if (vn > 4 && e.cls == VC_CAR) {
          if (o.mode == VM_RAIL) {
            o.lane = -1;
            o.in = VehCtl();
            o.in.brk = 1;
          }
          o.mode = VM_SIM;
          o.idle = 0;
          vec3 at = q0 + vec3{0, .6f, 0} - w2 * rad;
          cars.hurt(o.id, at, -w2, std::min(.36f, vn * .0155f * std::min(1.f, .35f + s.mass / 260)), c.driver);
          o.w.y += dot(cross(at - o.p, w2 * -vn), vec3{0, 1, 0}) * s.mass / (e.mass * e.half.x * e.half.x * .6f);
        }
        if (o.mode == VM_SIM) o.v -= w2 * (vn * std::min(.6f, s.mass / e.mass));
      }
      n += w2;
    }
  }
  jam = met > 1 && len(n) < .7f;
  if (len(n) > .01f) n = norm(flat(n));
  return worst;  // jam: pushed from both ends at once
}

bool BikeSim::bump(vec3 &vel) {
  kickCones(c.p, c.v, c.driver);
  vec3 n;
  bool jam = false;
  lost = 0;
  float hit = walls(n, jam);
  if (lost > 0) {
    float v = len(vel);
    vel *= std::max(0.f, 1 - lost * 1.2f / std::max(v, 1.f));
    c.health = std::max(.05f, c.health - lost * .006f);
    if (lost > t.wall * .6f && c.driver >= 0) {
      c.v = vel;
      thrown(lost, "Slammed!", {0, 2.4f, 0}, Rt() * -3.f);
      return true;
    }
  }
  if (jam) vel *= expf(-14 * dt);
  if (len(n) < .5f) return false;
  float vn = dot(vel, n);
  if (vn < 0) vel -= n * (vn * 1.12f);
  if (hit <= 1.2f) return false;
  bikeSfx(c, hit > 4 ? SX_CRASH : SX_THUD, sat(hit / 12) * .8f + .1f);
  if (hit > 2.5f) {
    fx.sparks(c.p + n * -.4f + vec3{0, .5f, 0}, vel, (int)hit);
    if (c.driver >= 0) gEvents.push(EV_CRASH, c.p, hit, c.id, c.driver);
    c.health = std::max(.05f, c.health - hit * .006f);
  }
  if (hit > t.wall * (1 + .55f * sat(1 - hit / (len(b.lastV) * .6f + .1f))) && c.driver >= 0) {
    c.v = vel;
    b.fling = b.lastV * .72f + n * .6f;
    b.over = over;
    vec3 up{0, 2.2f + hit * .10f, 0};
    thrown(hit, "Slammed!", up, cross(vec3{0, 1, 0}, n) * -(hit * .35f) + vec3{0, sgn(cross(n, vel).y) * 2, 0});
    return true;
  }
  float a = atan2f(vel.z, vel.x), d = wrapPi(a - b.yaw);
  if (len(flat(vel)) > 1.5f && fabsf(d) < 1.2f) b.yaw += d * .5f;
  return false;
}

// ---- taking off ----
void BikeSim::toAir(bool pop) {
  b.mode = BM_AIR;
  b.airT = 0;
  b.vert = false;
  b.popped = pop;
  b.th0 = b.th;
  b.turn = 0;
  b.wOld = down(K_UP);
  b.sOld = down(K_DOWN);
  b.man = 0;
  b.barN = b.whipN = 0;
  b.yawV *= pop ? .3f : .15f;
  b.off = 0;
  b.rev = 0;
  b.ex[BX_BACK] *= .5f;
  if (me && (pop || c.v.y > 1.6f)) bikeCue(0);
  predict();
}

void BikeSim::hop(float ch) {
  float up = 2.9f + 2.4f * ch;
  c.v = F() * b.s + Rt() * b.vl + vec3{0, std::max(b.vy, 0.f) * .55f + up, 0};
  b.thV = 1.7f;
  toAir(true);
  b.crouch = 0;
  bikeSfx(c, SX_POP, .4f + .3f * ch, .8f);
}

void BikeSim::predict() {
  vec3 p = c.p, v = c.v;
  const float h = .05f;
  b.tl = 3;
  b.slope = 0;
  b.railNear = false;
  RailAt ra;
  for (int i = 0; i < 60; i++) {
    vec3 q = p + v * h;
    if (me && bmx && v.y < 1 && i < 16 && !b.railNear) b.railNear = findRail(p, .9f, -.3f, .35f, ra);
    v.y -= BG * h;
    Ground gr = W.ground(q.x, q.z, std::max(p.y, q.y) + .3f);
    if (q.y <= gr.y && v.y < 0) {
      b.tl = i * h;
      vec3 f = F();
      b.slope = clampf(atan2f(-dot(gr.n, f), gr.n.y), -.8f, .8f);
      return;
    }
    p = q;
  }
}

// ---- both wheels (or one) on the road ----
void BikeSim::roll() {
  const float ax[2] = {s.axF, s.axR}, tr[2] = {g.susF, g.susR}, R = s.wheelR, k2 = -s.axF * s.axR * (bmx ? 1.15f : 1.f), h = s.cgY;
  float ct = cosf(b.th), st = sinf(b.th), sumN = 0, tq = 0, push = 0;
  vec3 f = F(), r = Rt();
  WheelHit w[2];
  bool on[2];
  float mu = 0;
  for (int i = 0; i < 2; i++) {
    float hy = R - BIKE_SAG * tr[i], X = ax[i] * ct - hy * st;
    vec3 hub = c.p + f * X;
    hub.y = c.p.y + ax[i] * st + hy * ct;
    w[i] = wheelProbe(hub, f, R);
    float comp = std::max(0.f, w[i].lift), share = (i ? s.axF : -s.axR) / L(), sag = BIKE_SAG * tr[i], cv = clampf((comp - b.comp[i]) / dt, -5, 5);
    on[i] = comp > 0;
    float N = on[i] ? std::max(0.f, share * (BG / sag * comp + (cv < 0 ? 2.0f : 1.0f) * sqrtf(BG / sag) * cv) +
                                        std::max(0.f, comp - tr[i]) * (cv < 0 ? 300 : 1500) * share)
                    : 0;
    b.comp[i] = comp;
    // the rider shifts his weight, so a bump alone never tips the bike over
    float arm = X + h * st;
    if (!b.man && c.driver >= 0) arm = i ? std::min(arm, -.10f) : std::max(arm, .10f);
    float rn = 1 + arm * arm / k2;
    if (comp > tr[i] + .03f) {
      float e = comp - tr[i] - .03f;
      c.p.y += e / rn;
      b.th += e * arm / k2 / rn;
      float vn = b.vy + b.thV * arm;
      if (vn < 0) {
        float dv = -vn / rn;
        b.vy += dv;
        b.thV += dv * arm / k2;
      }
      b.comp[i] = tr[i] + .03f;
    }
    sumN += N;
    tq += N * arm / k2;
    float nf = dot(w[i].n, f) * w[i].n.y, lo = std::min(N, BG * share * 1.2f);
    push += (lo + (N - lo) * .4f) * nf;
    mu = std::max(mu, bikeGrip(w[i].surf));
    c.contact[i ? 2 : 0] = on[i];
  }
  bool gr = on[0] || on[1];
  if (!gr) mu = 0;
  b.vy = std::min(b.vy + (sumN - BG) * dt, .5f * fabsf(b.s) + 1.2f);
  if ((b.landT += dt) < .22f && w[0].n.y > .97f && w[1].n.y > .97f && gr) b.vy = std::min(b.vy, .7f);  // the rider soaks up a landing
  // engine, brakes and drag
  const VehCtl &in = c.in;
  float sp = b.s, asp = fabsf(sp), a = 0, dec = 0;
  bool drive = on[1] && c.driver >= 0;
  if (drive && in.thr > 0) {
    a = std::min(s.power * 1000 / s.mass / std::max(asp, bmx ? 3.f : 5.f), t.accel) * in.thr * std::min(1.f, mu * 1.1f);
    if (sp > s.vmax) a = 0;
    if (b.man > 0) a *= .45f;
  } else if (drive && in.thr < 0 && sp > -1.6f)
    a = sp > .3f ? 0 : -2.5f;
  bool burn = !bmx && c.driver >= 0 && in.thr > .5f && (in.brk > .3f || in.hand) && asp < 2.2f && on[1];
  if (burn) {
    a = 0;
    sp = damp(sp, .4f, 6, dt);
  }
  dec += (bmx ? .18f : in.thr > 0 ? .1f : .9f) + (s.power * 1000 / s.mass / (s.vmax * s.vmax * s.vmax)) * asp * asp;
  if (!burn)
    dec += (in.thr < 0 && sp > .3f ? .5f * s.brake * BG : 0) +
           in.brk * s.brake * BG * mu *
               (b.man < 0   ? .55f
                : b.man > 0 ? .30f
                            : .92f) +
           (in.hand ? .42f * BG * mu : 0);
  if (c.driver < 0) dec += 2.5f;
  if (!gr) dec = 0;
  sp += (a + push) * dt;
  float cut = std::min(fabsf(sp), dec * dt);
  if (!(burn && fabsf(sp) < .5f)) sp -= sgn(sp) * cut;
  if (gr) b.slope = 0;
  bool still = fabsf(sp) < .30f && in.thr == 0 && fabsf(push) < 5;
  if (still) sp = 0, b.vl *= .8f;
  // lean first, then the turn follows
  float dir = sgn(sp), lock = tanf(t.steer), gl = BG * t.turn, lim = std::min(t.lean * std::min(1.f, .45f + .55f * mu), atanf(sp * sp * lock / (L() * gl)));
  float want = in.steer * lim * dir;
  if (in.hand && asp > 4) want *= .8f;
  if (c.driver < 0) want = 0;
  if (b.man) want *= .55f;
  want -= b.slip * .25f;
  b.lnV += (t.leanK * t.leanK * (want - b.ln) - 1.7f * t.leanK * b.lnV) * dt;
  b.ln += b.lnV * dt;
  float om = gl * tanf(b.ln) / std::max(asp, .6f) * dir, cap = asp * lock / L() * 1.1f;
  om = clampf(om, -cap, cap) * (1 + .22f * in.brk * sat(asp / 8 - .3f));
  if (!on[0] && !b.man) om *= .3f;
  if (!gr) om = b.yawV;
  // tyres: enough grip for any lean, unless the rear is locked or spinning; a slide settles at an angle that can be held
  bool lock2 = gr && asp > 3 && in.hand && !b.man;
  b.slid = lock2;
  if (lock2) {
    float k3 = in.steer * b.slip < 0 ? 1 - sat((fabsf(b.slip) - .45f) / .45f) : 1.f;
    om = om * k3 + (in.steer * 1.5f * sat(asp / 9) + b.ln * .4f) * k3;
  }
  if (burn) {
    om += in.steer * 2.3f;
    b.burn += dt;
  } else
    b.burn = 0;
  if (b.rev != 0) {
    float d = sgn(b.rev) * std::min(fabsf(b.rev), 8.5f * dt);
    b.rev -= d;
    om = d / dt;
  }
  b.yaw += om * dt;
  b.yawV = om;
  f = F();
  r = Rt();
  {
    float ca = cosf(om * dt), sa = sinf(om * dt), s2 = sp * ca + b.vl * sa, l2 = b.vl * ca - sp * sa;
    sp = s2;
    b.vl = l2;
  }
  b.slip = asp > 1.5f ? atan2f(b.vl, std::max(fabsf(sp), .1f)) : 0;
  if (gr) {
    float grip = b.rev != 0 ? .06f : lock2 ? .62f : fabsf(b.slip) > .25f ? .95f : 3.2f;
    float d = std::min(fabsf(b.vl), grip * s.grip * mu * BG * dt);
    b.vl -= sgn(b.vl) * d;
    if (!lock2 && b.rev == 0 && fabsf(b.slip) > .06f) {
      float al = b.slip * 3.4f * dt;
      b.yaw += al;
    }
  }
  if (gr && b.rev == 0 && c.driver >= 0 && fabsf(b.slip) > (bmx ? 1.0f : .72f) && len(vec2{sp, b.vl}) > (bmx ? 5.f : 9.f)) {
    c.v = f * sp + r * b.vl + vec3{0, b.vy, 0};
    float sl = b.slip;
    if (!lock2 && fabsf(sl) < 1.15f && !bmx && fabsf(sl) > .86f && len(c.v) > 14) {
      thrown(len(c.v), "High side!", {0, 3.4f, 0}, f * (sgn(sl) * -6.5f) + vec3{0, -sgn(sl) * 2, 0});
      return;
    }
    if (fabsf(sl) > 1.1f) {
      thrown(len(c.v) * .7f, "Low side!", {0, .3f, 0}, f * (sgn(sl) * 4.f));
      return;
    }
  }
  // wheelies and stoppies are a balancing act, like manuals on the board
  balance(sp, on);
  if (b.mode != BM_ROLL) return;
  if (!b.man) {
    float ac = (a - (gr && !still ? dec : 0) * dir);
    b.thV += (tq + ac * h / k2 * (bmx ? .10f : .16f)) * dt;
    if (on[1] && !on[0] && b.th > b.slope + .10f) b.thV -= (bmx ? 13.f : 8.f) * dt;
    if (on[0] && !on[1] && b.th < -.10f) b.thV += (bmx ? 13.f : 8.f) * dt;
  }
  if (!b.man && b.th > .8f) {
    b.thV -= (b.th - .8f) * 90 * dt;
    b.thV *= expf(-9 * dt);
  }
  b.thV *= expf(-(gr ? 1.6f : .1f) * dt);
  // the body moves about its centre of mass
  float cy = c.p.y + h * cosf(b.th) + b.vy * dt, st0 = sinf(b.th);
  b.th += clampf(b.thV, -12, 12) * dt;
  c.p.y = cy - h * cosf(b.th);
  c.p += f * (h * (sinf(b.th) - st0));
  b.th = clampf(b.th, -1.5f, 1.6f);
  b.s = sp;
  c.v = f * sp + r * b.vl + vec3{0, b.vy, 0};
  c.p += flat(c.v) * dt;
  b.bank = damp(b.bank, clampf(-dot((w[0].n + w[1].n) * .5f, r), -.6f, .6f) * -.55f * (gr ? 1.f : 0.f), 8, dt);
  if (bump(c.v)) return;
  b.s = dot(c.v, F());
  b.vl = dot(c.v, Rt());
  if (c.driver >= 0 && fabsf(b.th) > 1.45f) {
    fall(5, b.th > 0 ? "Looped it!" : "Over the bars!");
    return;
  }
  if (gr) {
    b.off = 0;
    Ground deep = W.ground(c.p.x, c.p.z, c.p.y + .5f);
    if (deep.y > c.p.y + .20f && !b.man) c.p.y = deep.y - .02f;
  } else if ((b.off += dt) > (b.vy > 1 ? .02f : .05f)) {
    toAir(false);
    return;
  }
  rollExtras(burn, lock2, w[1].surf, on);
  if (b.mode == BM_ROLL) quarterEntry(w);
}

void BikeSim::balance(float &sp, const bool *on) {
  bool key = c.in.lean > .5f && c.driver >= 0;
  if (!key) b.manKey = false;
  float asp = fabsf(sp);
  if (key && !b.manKey && !b.man && on[1] && sp > (bmx ? 1.5f : 2.5f) && b.rev == 0) {
    b.manKey = true;
    b.man = c.in.brk > .5f ? -1 : 1;
    b.mT = b.dist = 0;
    b.mBal = 0;
    b.mBalV = 0;
    b.wOld = down(K_UP);
    b.sOld = down(K_DOWN);
    if (me) {
      bikeCue(2);
      bikeTrick(bmx ? (b.man > 0 ? "Manual" : "Nose Manual") : b.man > 0 ? "Wheelie" : "Stoppie", bmx ? 80 : 100);
    }
  }
  if (!b.man) return;
  b.mT += dt;
  b.dist += asp * dt;
  b.wOld = b.wOld && down(K_UP);
  b.sOld = b.sOld && down(K_DOWN);
  float in_ = me ? (down(K_UP) && !b.wOld ? 1.f : 0) - (down(K_DOWN) && !b.sOld ? 1.f : 0) : -b.mBal * 2;
  if (bmx && me) in_ = -in_;
  if (b.man < 0)
    in_ = down(K_UP)                ? -1.f
          : down(K_DOWN) && !b.sOld ? 1.f
                                    : 0;  // gas lifts a motorcycle's front wheel and the brake drops it; on the BMX the rider leans back and forward
  float hard = .9f + b.mT * .16f, drift = sinf(b.mT * 2.1f + c.gen) * .5f + sinf(b.mT * 3.7f + 1) * .35f;
  b.mBalV = damp(b.mBalV, (b.mBal * 1.5f + drift * .55f) * hard, 6, dt);
  b.mBal += (b.mBalV + in_ * 2.2f) * dt;
  if (b.mT < .35f) b.mBal *= .97f;
  float target = b.man > 0 ? t.balance + b.mBal * .36f : -(bmx ? .48f : .56f) - b.mBal * .34f;
  b.thV += (62 * (target - b.th) - 14.5f * b.thV) * dt;
  if (b.man < 0 && !bmx) sp -= std::min(sp, 2.6f * dt);
  if (me) bikeHold(bmx ? 110 : 60 + asp * 7, dt);
  bool lost = b.mBal < -1, over = b.mBal > 1;
  if (over) {
    b.thV = b.man > 0 ? 3.5f : -3.5f;
    c.v = F() * sp + vec3{0, 1, 0};
    b.s = sp;
    thrown(3 + asp * .5f, b.man > 0 ? "Looped it!" : "Over the bars!", F() * (b.man > 0 ? -.5f : 1.f), Rt() * b.thV * 1.2f);
    return;
  }
  if (!key || lost || asp < (b.man < 0 ? .8f : bmx ? .8f : 1.8f) || (b.man > 0 ? !on[1] : !on[0])) {
    if (b.man > 0 && !on[1] && b.mT < .3f) return;
    if (me && !bmx && b.dist > 12) bikeTrick(fmt("%s %d ft", b.man > 0 ? "Wheelie" : "Stoppie", (int)(b.dist * 3.28f)), b.dist * 4);
    if (me && lost) bikeNote("Lost it");
    b.man = 0;
  }
}

void BikeSim::rollExtras(bool burn, bool lock2, int surf, const bool *on) {
  float asp = fabsf(b.s);
  if (bmx) {
    bool h = c.in.jump && c.driver >= 0;
    if (h)
      b.crouch = std::min(1.f, b.crouch + dt / .32f);
    else if (b.crouch > 0) {
      if (on[0] || on[1]) {
        hop(b.crouch);
        return;
      }
      b.crouch = 0;
    }
  }
  b.skidT += dt;
  vec3 rear = c.p + F() * s.axR + vec3{0, .06f, 0};
  bool skid = (lock2 && asp > 3) || (fabsf(b.slip) > .22f && asp > 3) || (c.in.brk > .9f && asp > 9 && !b.man);
  if (skid && b.skidT > .34f) {
    b.skidT = 0;
    bikeSfx(c, SX_SKID, bmx ? .12f : .30f, bmx ? 1.5f : 1.1f);
  }
  if (!bmx && bikeNear(c) && (burn || (skid && surf != SF_GRASS)))
    for (int n = fx.rate(6, burn ? 55 : 34, dt); n > 0; n--)
      fx.smoke(rear, F() * (burn ? -1.6f : b.s * .2f) + vec3{0, .7f, 0}, burn ? 1.1f : .7f, .12f, burn ? 1.8f : 1.1f);
  if (surf == SF_GRASS || surf == SF_DIRT) {
    if (asp > 4 && bikeNear(c))
      for (int n = fx.rate(7, asp * 1.2f, dt); n > 0; n--) fx.burst(rear, F() * -1.f + vec3{0, 1.2f, 0}, 1, .8f, {.30f, .22f, .14f}, .7f, .035f, 2, 9, .7f);
  }
  if (burn) {
    if (b.skidT > .3f) {
      b.skidT = 0;
      bikeSfx(c, SX_SKID, .28f, 1.25f);
    }
    if (me && b.burn > .5f) {
      if (b.burn - dt <= .5f) {
        bikeCue(2);
        bikeTrick("Burnout", 100);
      }
      bikeHold(90, dt);
    }
  }
  if (lock2 && fabsf(b.slip) > .18f) {
    b.slideD += len(vec2{b.s, b.vl}) * dt;
    if (me && b.slideD > 6) {
      if (!b.named) {
        b.named = true;
        bikeCue(2);
        bikeTrick("Powerslide", 80);
      }
      bikeHold(70, dt);
    }
  } else {
    if (me && b.named && b.slideD > 14) bikeTrick(fmt("Powerslide %d ft", (int)(b.slideD * 3.28f)), b.slideD * 5);
    b.slideD = 0;
    b.named = false;
  }
  if (!bmx && asp > 7 && fabsf(b.ln) > t.lean * .93f && bikeNear(c)) {
    for (int n = fx.rate(8, 40, dt); n > 0; n--) fx.sparks(c.at({-.25f, .1f, sgn(b.ln) * .3f}), c.v, 1);
    if ((b.scrape += dt) > .25f) {
      b.scrape = 0;
      bikeSfx(c, SX_SCRAPE, .10f, 1.3f);
    }
  }  // pegs touch down
}

// ---- on its own: a rigid body on a dozen contact points ----
void BikeSim::tumble() {
  if (b.sleep > .6f) {
    c.v = c.w = {0, 0, 0};
    return;
  }
  const vec3 I{.10f, .42f, .40f};
  const float R = s.wheelR;
  const vec3 P[] = {{s.axF, 0, 0},
                    {s.axF + R, R, 0},
                    {s.axF, 2 * R, 0},
                    {s.axR, 0, 0},
                    {s.axR - R, R, 0},
                    {s.axR, 2 * R, 0},
                    {g.grip.x, g.grip.y, g.grip.z + .05f},
                    {g.grip.x, g.grip.y, -g.grip.z - .05f},
                    {-.15f, bmx ? .28f : g.foot.y, bmx ? .20f : s.half.z * .75f},
                    {-.15f, bmx ? .28f : g.foot.y, bmx ? -.20f : -s.half.z * .75f},
                    {s.seat.x - .2f, s.seat.y, 0},
                    {.1f, s.seat.y + .05f, 0},
                    {0, .12f, 0}};
  c.v.y -= BG * dt;
  c.v *= expf(-.05f * dt);
  c.w *= expf(-.35f * dt);
  float cy = s.cgY * .9f;
  vec3 cg = c.at({0, cy, 0}) + c.v * dt;
  float wl = len(c.w);
  if (wl > 14) c.w *= 14 / wl;
  c.q = qnorm(qmul(qaxis(norm(c.w + vec3{0, 1e-6f, 0}), len(c.w) * dt), c.q));
  int touch = 0;
  float worst = 0;
  auto invI = [&](vec3 x) {
    vec3 l = qrot(qconj(c.q), x);
    return qrot(c.q, vec3{l.x / I.x, l.y / I.y, l.z / I.z});
  };
  for (int it = 0; it < 2; it++)
    for (const vec3 &q : P) {
      vec3 r = qrot(c.q, q - vec3{0, cy, 0}), p = cg + r;
      Ground gr = W.ground(p.x, p.z, std::max(p.y, cg.y) + .25f);
      float pen = gr.y - p.y;
      if (pen <= 0) continue;
      touch++;
      cg.y += pen * (it ? .3f : .5f);
      vec3 n = gr.n, vr = c.v + cross(c.w, r);
      float vn = dot(vr, n);
      if (vn < 0) {
        worst = std::max(worst, -vn);
        float rn = 1 + dot(cross(invI(cross(r, n)), r), n), j = -vn * (vn < -2 ? 1.22f : 1.f) / rn;
        vec3 J = n * j, vt = vr - n * vn;
        float tl = len(vt);
        if (tl > .01f) {
          vec3 td = vt / tl;
          float rt = 1 + dot(cross(invI(cross(r, td)), r), td);
          J -= td * std::min(tl / rt, j * .55f + BG * dt * .16f);
        }
        c.v += J;
        c.w += invI(cross(r, J));
      }
    }
  for (float x : {0.f, s.axF, s.axR}) {
    vec3 p = cg + qrot(c.q, {x, x != 0 ? R - cy : 0, 0}) - vec3{0, .3f, 0}, p0 = p, n;
    if (!W.collide(p, x != 0 ? R * .9f : .34f, .25f, .7f, n)) continue;
    cg.x += p.x - p0.x;
    cg.z += p.z - p0.z;
    float vn = dot(c.v, n);
    if (vn < 0) {
      c.v -= n * (vn * 1.3f);
      c.w = c.w * .8f + cross(vec3{0, 1, 0}, n) * (vn * -.4f);
      worst = std::max(worst, -vn);
    }
  }
  vec3 ba = cg - qrot(c.q, {0, cy, 0});
  float top = std::max(W.ground(cg.x, cg.z, cg.y + .8f).y, W.ground(ba.x, ba.z, ba.y + .8f).y);
  bool stuck = top > cg.y - .05f;
  if (stuck) {
    cg.y += std::min(top - cg.y + .05f, 4 * dt);
    c.v.y = std::max(c.v.y, 0.f);
  }  // never left inside something
  c.p = cg - qrot(c.q, {0, cy, 0});
  b.scrape += dt;
  float sp = len(c.v);
  if (worst > 2.2f && b.scrape > .12f) {
    b.scrape = 0;
    bikeSfx(c, worst > 5 ? SX_CRASH : SX_CLANK, sat(worst / 10) * .6f + .1f, bmx ? 1.4f : 1);
  }
  if (touch && sp > 3 && !bmx && bikeNear(c))
    for (int i = fx.rate(10, sp * 5, dt); i > 0; i--) fx.sparks(cg - vec3{0, .3f, 0}, c.v, 1);
  b.still = sp < .5f ? b.still + dt : 0;
  if (touch && sp < 1.5f && b.still < 3 && c.dir({0, 1, 0}).y < -.45f) {
    c.w += c.dir({1, 0, 0}) * ((c.dir({0, 0, 1}).y < 0 ? -1.f : 1.f) * (bmx ? 60 : 26) * dt);
    b.sleep = 0;
    return;
  }  // bars and saddle are no place to come to rest, unless it is wedged there
  if (b.still > 3 || (touch && !stuck && sp < .5f && len(c.w) < .8f)) {
    b.sleep += dt;
    c.v *= .92f;
    c.w *= .90f;
  } else
    b.sleep = 0;
  if (c.p.y < W.ground(c.p.x, c.p.z, cg.y + .3f).y - 1.2f) {
    c.p.y = W.ground(c.p.x, c.p.z, 200).y + .3f;
    c.v = c.w = {0, 0, 0};
  }
}

// ---- everything the drawing needs that is not physics ----
void BikeSim::dress() {
  float asp = fabsf(b.s), still = c.driver >= 0 && asp < .9f && b.mode == BM_ROLL ? 1.f : 0;
  bool air_ = b.mode == BM_AIR;
  auto &e = b.ex;
  e[BX_KICK] = damp(e[BX_KICK], b.mode == BM_TUMBLE ? 0 : c.driver < 0 ? 1.f : still * -1.f, 9, dt);
  e[BX_CROUCH] = damp(e[BX_CROUCH], air_ ? .12f + .5f * sat(1 - b.tl * 3) : std::max(b.crouch, sat((b.comp[1] / g.susR - .45f) * 1.3f) * .6f), 14, dt);
  e[BX_BACK] = damp(e[BX_BACK], b.man > 0 ? 1.f : b.man < 0 ? -.8f : c.in.brk > .5f && asp > 3 ? .25f : 0, 8, dt);
  bool pedal = bmx && b.mode == BM_ROLL && c.in.thr > 0 && c.driver >= 0 && !b.man && b.crouch <= 0;
  e[BX_RISE] = damp(e[BX_RISE],
                    bmx                                      ? (pedal && asp > 8.5f           ? .85f
                                                                : b.mode != BM_ROLL || !pedal ? (asp > 1.2f || b.mode != BM_ROLL ? 1.f : 0)
                                                                : asp < 4                     ? 1.f
                                                                                              : .45f)
                    : air_                                   ? .8f
                    : b.mode == BM_ROLL && fabsf(b.vy) > .7f ? .5f
                                                             : 0,
                    7, dt);
  e[BX_TUCK] = damp(e[BX_TUCK], bmx || b.man ? 0 : sat((asp - 16) / 18) * (c.in.brk > 0 ? 0 : 1.f), 3, dt);
  if (bmx) {
    float level = PI * roundf(b.crank / PI);
    if (pedal)
      b.crank += std::max(3.5f, asp / s.wheelR / 2.5f) * dt;
    else
      b.crank = damp(b.crank, level, 9, dt);
    e[BX_CRANK] = b.crank;
  }
  if (b.pose == BZ_TABLE)
    e[BX_TABLE] = smooth(0, 1, e[BX_POSE]) * (b.yawV < -.5f || c.in.steer < 0 ? -1.f : 1.f);
  else
    e[BX_TABLE] = damp(e[BX_TABLE], 0, 12, dt);
  if (b.pose == BZ_XUP) e[BX_BARS] = smooth(0, 1, e[BX_POSE]) * 2.5f;
  if (!air_) {
    e[BX_POSE] = std::max(0.f, e[BX_POSE] - dt / .15f);
    if (b.pose == BZ_XUP && e[BX_POSE] <= 0) e[BX_BARS] = 0;
  }
  if (e[BX_POSE] <= 0) b.pose = b.barGo - e[BX_BARS] > .1f ? BZ_BARSPIN : b.whipGo - e[BX_WHIP] > .1f ? BZ_WHIP : 0;
  float vis = c.driver < 0 ? .28f
              : asp > .8f  ? atanf(b.yawV * L() / std::max(asp, 1.2f) * sgn(b.s)) - b.lnV * .05f * sat(asp / 6) - b.slip * .5f
                           : c.in.steer * .45f;
  if (air_ || b.mode == BM_GRIND) vis = c.in.steer * .15f;
  c.steer = damp(c.steer, clampf(vis, -t.steer, t.steer), 14, dt);
  c.lean = b.ln + b.bank;
  b.cam = lerpAng(b.cam,
                  len(flat(c.v)) > 2 && b.mode != BM_TUMBLE ? atan2f(c.v.z, c.v.x) + (b.mode == BM_ROLL && b.s < 0 && !b.rev ? PI : 0)
                  : b.mode == BM_ROLL                       ? b.yaw
                                                            : b.cam,
                  1 - expf(-(b.vert ? 1.f : 7.f) * dt));
  bool burn = b.burn > 0;
  c.spin[0] += b.s / s.wheelR * dt;
  c.spin[2] += (burn ? 45.f : b.slid ? 0 : b.s / s.wheelR + (air_ && !bmx ? c.in.thr * 20 : 0)) * dt;
  c.spin[1] = c.spin[0];
  c.spin[3] = c.spin[2];
  c.susp[0] = c.susp[1] = sat(b.comp[0] / g.susF);
  c.susp[2] = c.susp[3] = sat(b.comp[1] / g.susR);
  c.slip[2] = burn ? 1 : fabsf(b.slip);
  c.thr = std::max(0.f, c.in.thr);
  if (!bmx) {
    static const float GR[] = {.24f, .40f, .56f, .72f, .87f, 1.02f};
    int n = k == 2 ? 1 : k == 1 ? 5 : 6;
    float f = k == 2 ? sat(asp / s.vmax) : asp / s.vmax;
    int gear = 0;
    while (gear + 1 < n && f > GR[gear + 6 - n] * .92f) gear++;
    if (gear + 1 != c.gear) {
      if (gear + 1 > c.gear && me) bikeSfx(c, SX_SHIFT, .16f, 1.2f);
      c.gear = gear + 1;
    }
    float hi = k == 0   ? 11500.f
               : k == 1 ? 5600.f
                        : 8200.f,
          lo = k == 1 ? 850.f : 1300.f,
          want = burn   ? hi * .85f
                 : air_ ? lo + (hi - lo) * (.35f + .6f * c.thr)
                        : lo + (hi - lo) * std::min(1.f, k == 2 ? .35f * c.thr + f * .6f : f / GR[gear + 6 - n]);
    c.rpm = damp(c.rpm, c.engine ? want : 0, 9, dt);
  }
  c.lights = (c.in.brk > .1f || (c.in.hand && !bmx) ? VL_BRAKE : 0) | ((gEnv.lamps() || (c.engine && !bmx)) && c.driver >= 0 && !bmx ? VL_HEAD : 0) |
             (c.in.horn ? VL_HORN : 0);
}

void BikeSim::run() {
  if (b.gen != c.gen) {
    b = Bike();
    b.gen = c.gen;
    b.yaw = b.cam = c.yaw();
    b.s = dot(c.v, F());
    b.lastV = c.v;
    b.lastP = c.p;
    b.lastQ = c.q;
    b.comp[0] = BIKE_SAG * g.susF;
    b.comp[1] = BIKE_SAG * g.susR;
    b.crank = PI;
  }
  if (len(c.p - b.lastP) > 2 || fabsf(c.q.x * b.lastQ.x + c.q.y * b.lastQ.y + c.q.z * b.lastQ.z + c.q.w * b.lastQ.w) < .9995f) {
    b.yaw = c.yaw();
    if (b.mode != BM_TUMBLE) {
      b.mode = BM_ROLL;
      b.th = 0;
      b.ln = 0;
      b.thV = b.lnV = 0;
      b.man = 0;
      b.vert = false;
      b.rail = -1;
      b.off = 0;
    }
  }  // somebody moved it
  vec3 dv = c.v - b.lastV;
  if (len(dv) > .01f || len(c.w - b.lastW) > 2) {
    if (b.mode == BM_TUMBLE)
      b.sleep = 0;
    else {
      b.s += dot(dv, F());
      b.vl += dot(dv, Rt());
      b.vy += dv.y;
      if (bikeThrows(c, dv) || len(c.w - b.lastW) > 4) thrown(len(dv), "Knocked off!", {0, 1, 0}, len(c.w) > .5f ? c.w : F() * (sgn(dot(dv, Rt())) * 4));
    }
  }  // somebody hit it
  if (b.mode == BM_TUMBLE && c.driver >= 0) {
    b.fling = {0, 0, 0};
    b.over = -1;
    if (b.sleep > .1f || len(c.v) < 2) {
      b.yaw = c.yaw();
      b.mode = BM_ROLL;
      b.th = b.ln = b.thV = b.lnV = b.bank = b.s = b.vl = b.vy = 0;
      const float lie = W.ground(c.p.x, c.p.z, c.p.y + 1).y;
      c.p.y = clampf(c.p.y, lie, lie + .18f);
      c.v = c.w = {0, 0, 0};
      b.comp[0] = BIKE_SAG * g.susF;
      b.comp[1] = BIKE_SAG * g.susR;
      ease();
    }
  }  // picked up again
  if (c.driver < 0 && b.mode != BM_TUMBLE) {
    b.rest += dt;
    if (b.rest > .30f && (len(c.v) > 2.2f || b.mode != BM_ROLL)) {
      c.w = F() * 1.5f;
      b.mode = BM_TUMBLE;
      b.sleep = 0;
    }
  } else
    b.rest = 0;
  bool asleep = c.driver < 0 && b.mode == BM_ROLL && fabsf(b.s) < .05f && fabsf(b.vy) < .05f && b.off <= 0 && b.restill > .6f;
  if (c.driver < 0 && b.mode == BM_ROLL && fabsf(b.s) < .05f)
    b.restill += dt;
  else
    b.restill = 0;
  b.barAsk = hit(K_KICK) ? .22f : b.barAsk - dt;
  b.whipAsk = hit(K_HEEL) ? .22f : b.whipAsk - dt;  // a tap just before take-off still counts
  if (!asleep) switch (b.mode) {
      case BM_ROLL:
        roll();
        break;
      case BM_QUARTER:
        quarter();
        break;
      case BM_AIR:
        air();
        break;
      case BM_GRIND:
        grind();
        break;
      case BM_WALL:
        wall();
        break;
      default:
        tumble();
    }
  if (b.mode != BM_TUMBLE) {
    if (!(b.mode == BM_AIR && b.vert) && b.mode != BM_WALL) pose();
    c.w = {0, -b.yawV, 0};
  }
  dress();
  water();
  if (!(fabsf(c.p.x) < 1e5f && fabsf(c.p.y) < 1e5f && fabsf(c.p.z) < 1e5f && fabsf(c.q.w) <= 1.01f && fabsf(b.s) < 1e4f)) {
    const vec3 at = b.lastP;
    b = Bike();
    b.gen = c.gen;
    c.p = at;
    c.v = c.w = {0, 0, 0};
    c.q = quat();
  }
  b.lastP = c.p;
  b.lastV = c.v;
  b.lastW = c.w;
  b.lastQ = c.q;
}

void BikeSim::water() {
  float wy = waterY(c.p.x, c.p.z);
  if (c.p.y > wy - .15f) return;
  if (c.driver >= 0) {
    fx.splash({c.p.x, wy, c.p.z}, 3);
    bikeSfx(c, SX_SPLASH, .8f);
    gEvents.push(EV_SPLASH, c.p, len(c.v), c.id, c.driver);
    thrown(len(c.v), "Splash!", {0, 0, 0}, {.5f, 0, .5f});
  }
  c.engine = false;
  c.v *= expf(-2.5f * dt);
  c.w *= expf(-2 * dt);
  if (c.p.y < wy - 6) c.v = {0, 0, 0};
}

void bikeStep(Vehicle &c, float dt) {
  BikeSim(c, gBikes[c.id], dt).run();
  if (gBikeIn.id == c.id) memset(gBikeIn.in.hit, 0, sizeof gBikeIn.in.hit);
}

int bikeFlags(const Vehicle &c) {
  const Bike &b = gBikes[c.id];
  if (b.gen != c.gen) return SNF_GROUND;
  int f = b.mode == BM_ROLL || b.mode == BM_QUARTER ? SNF_GROUND : 0;
  if (b.mode == BM_GRIND) f |= SNF_GRIND | (b.rail >= 0 && W.rails[b.rail].surf == SF_METAL ? SNF_METAL : 0);
  if (b.mode == BM_WALL) f |= SNF_GRIND;
  if (b.man) f |= SNF_MANUAL;
  if (b.mode == BM_TUMBLE) f |= SNF_BAIL;
  if (c.in.brk > .1f) f |= SNF_BRAKE;
  return f;
}

void bikeWrite(const Vehicle &c, VehS &o) {
  Bike &b = gBikes[c.id];
  if (c.mode == VM_SIM && b.gen == c.gen) {
    for (int i = 0; i < BX_N; i++) o.ex[i] = b.ex[i];
    o.pose = (int16_t)b.pose;
    return;
  }
  const VehSpec &s = c.s();
  o.susp[0] = o.susp[1] = o.susp[2] = o.susp[3] = BIKE_SAG;
  if (c.mode == VM_PARKED) {
    o.ex[BX_KICK] = 1;
    o.steer = .30f;
    return;
  }
  float yaw = c.yaw(), sp = len(c.v);
  if (b.gen != c.gen) {
    b = Bike();
    b.gen = c.gen;
    b.railYaw = yaw;
  }
  float om = clampf(wrapPi(yaw - b.railYaw) * 120, -3, 3);
  b.railYaw = yaw;
  b.railLean = damp(b.railLean, atanf(sp * om / BG) * .9f, 5, 1 / 120.f);
  b.yaw = yaw;
  b.s = sp;
  b.lastP = c.p;
  b.lastQ = c.q;
  b.lastV = c.v;
  o.lean = b.railLean;  // on rails: the lean follows from how fast the lane turns
  o.q = qmul(c.q, qaxis({1, 0, 0}, b.railLean));
  o.steer = atanf(om * (s.axF - s.axR) / std::max(sp, 2.f));
  if (s.cls == VC_BICYCLE) {
    o.ex[BX_CRANK] = c.spin[2] / 2.5f;
    o.ex[BX_RISE] = sp > 6 ? .4f : 0;
  } else
    o.ex[BX_TUCK] = sat((sp - 18) / 18);
  o.ex[BX_KICK] = -sat(1.2f - sp);
}

VehS bikeSnap(const Vehicle &c) {
  VehS o;
  o.p = c.p;
  o.q = c.q;
  o.col = c.col;
  o.steer = c.steer;
  o.spinF = c.spin[0];
  o.spinR = c.spin[2];
  for (int k = 0; k < 4; k++) o.susp[k] = c.susp[k];
  o.lean = c.lean;
  o.rpm = c.rpm;
  o.kind = (int16_t)c.kind;
  o.gen = c.gen;
  o.broken = c.broken;
  o.lights = c.lights;
  o.driver = (int8_t)c.driver;
  bikeWrite(c, o);
  return o;
}
