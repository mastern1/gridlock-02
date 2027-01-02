#include "characters/ragdoll.h"

#include <algorithm>
#include <cstring>
#include <utility>

#include "characters/poses.h"
#include "map/map.h"
#include "vehicles/garage.h"
#include "world/world.h"
#include "world/world_types.h"

// ---- vehicles as things to bump into, stand on and shoot at ----------------------
float bodyTop(int kind, float x) {
  const VehSpec &s = VEH[kind];
  float u = x / s.half.x, hi = s.cy + s.half.y, lo = s.cy + s.half.y * .27f;
  if (s.cls != VC_CAR) return s.cy + s.half.y * .3f;
  if (kind == VK_BUS) return hi;
  if (kind == VK_TRUCK) return u > .92f ? lo : hi;
  if (kind == VK_VAN) return lerp(hi, lo, smooth(.62f, .84f, u));
  if (kind == VK_LIMO) return lerp(lerp(hi, lo, smooth(.48f, .66f, u)), lo, smooth(-.62f, -.78f, u));
  float f = lerp(hi, lo, smooth(.14f, .44f, u));
  return kind == VK_SUV || kind == VK_COMPACT ? f : lerp(f, lo, smooth(-.46f, -.72f, u));
}

float carBall(const Vehicle &c, vec3 at, float r, vec3 &n) {
  const VehSpec &s = c.s();
  vec3 l = c.local(at), h = s.half;
  float top = bodyTop(c.kind, clampf(l.x, -h.x, h.x)), bot = s.cy - h.y, hz = s.cls == VC_CAR ? h.z : h.z * .6f;
  vec3 q{clampf(l.x, -h.x, h.x), clampf(l.y, bot, top), clampf(l.z, -hz, hz)}, d = l - q;
  float e = len(d);
  if (e >= r) return 0;
  if (e > 1e-4f) {
    n = c.dir(d / e);
    return r - e;
  }
  float px = h.x - fabsf(l.x), pz = hz - fabsf(l.z), py = top - l.y;
  if (py < pz && py < px) {
    n = c.up();
    return py + r;
  }
  if (pz < px) {
    n = c.right() * sgn(l.z);
    return pz + r;
  }
  n = c.fwd() * sgn(l.x);
  return px + r;
}

float carRay(const Vehicle &c, vec3 o, vec3 d, float best) {
  const VehSpec &s = c.s();
  vec3 a = c.local(o), v = qrot(qconj(c.q), d), h = s.half;
  bool car = s.cls == VC_CAR;
  float belt = bodyTop(c.kind, h.x), hi = s.cy + h.y, bot = s.cy - h.y;
  auto box = [&](vec3 lo, vec3 up) {
    float t0 = 0, t1 = best;
    const float A[] = {a.x, a.y, a.z}, V[] = {v.x, v.y, v.z}, L[] = {lo.x, lo.y, lo.z}, U[] = {up.x, up.y, up.z};
    for (int i = 0; i < 3; i++) {
      if (fabsf(V[i]) < 1e-6f) {
        if (A[i] < L[i] || A[i] > U[i]) return;
        continue;
      }
      float x = (L[i] - A[i]) / V[i], y = (U[i] - A[i]) / V[i];
      if (x > y) std::swap(x, y);
      t0 = std::max(t0, x);
      t1 = std::min(t1, y);
    }
    if (t0 <= t1) best = std::min(best, t0);
  };
  box({-h.x, bot, car ? -h.z : -h.z * .6f}, {h.x, car ? belt : hi, car ? h.z : h.z * .6f});
  if (car && hi - belt > .1f) {
    float f = h.x, b = -h.x;
    while (f > 0 && bodyTop(c.kind, f) < hi - .15f) f -= .08f;
    while (b < 0 && bodyTop(c.kind, b) < hi - .15f) b += .08f;
    box({b, belt - .05f, -h.z * .86f}, {f, hi, h.z * .86f});
  }
  return best;
}

float carsRay(vec3 o, vec3 d, float best, int *who, int skip) {
  for (auto &c : cars.v) {
    if (!c.on || c.id == skip) continue;
    vec3 e = c.p - o;
    float t = dot(e, d), R = c.s().half.x + 1.5f;
    if (t < -R || t > best + R || dot(e, e) - t * t > R * R) continue;
    float h = carRay(c, o, d, best);
    if (h < best) {
      best = h;
      if (who) *who = c.id;
    }
  }
  return best;
}

float carsGround(vec3 p, float yMax, int *who, int skip) {
  float y = -1e9f;
  for (auto &c : cars.v)
    if (c.id != skip && carNear(c, p, .1f) && c.s().cls == VC_CAR) {
      float o = c.p.y + 6, t = carRay(c, {p.x, o, p.z}, {0, -1, 0}, 12), h;
      if (t >= 12) continue;
      if (c.up().y > .85f) {
        vec3 l = c.local({p.x, o - t, p.z});
        const float real = carArt.top(c.kind, l.x, l.z);
        vec3 on{l.x, real > 0 ? real : bodyTop(c.kind, l.x), l.z};
        if (c.dent >= 0) on.y += latticeAt(c.s(), gDents.d[c.dent].d, on).y;
        h = c.at(on).y;
      } else
        h = o - t;
      if (h <= yMax && h > y) {
        y = h;
        if (who) *who = c.id;
      }
    }
  return y;
}

const int (*Ragdoll::bones())[2] {
  static const int C[33][2] = {{0, 1},   {1, 2},   {2, 3},   {3, 4},  {2, 4},  {1, 5},   {1, 8},   {2, 5},   {2, 8},   {5, 8},   {5, 6},
                               {6, 7},   {8, 9},   {9, 10},  {0, 11}, {0, 14}, {11, 14}, {11, 12}, {12, 13}, {14, 15}, {15, 16}, {13, 17},
                               {16, 18}, {12, 17}, {15, 18}, {5, 11}, {8, 14}, {5, 14},  {8, 11},  {1, 11},  {1, 14},  {1, 3},   {0, 2}};
  return C;
}

void Ragdoll::start(const Skel &k, vec3 v, vec3 spin, int skipVeh, float dt) {
  const int(*C)[2] = bones();
  on = true;
  t = still = slam = 0;
  upT = -1;
  skip = skipVeh;
  over = -1;
  for (int i = 0; i < 33; i++) L[i] = len(k.j[C[i][0]] - k.j[C[i][1]]);
  for (int i = 0; i < J_N; i++) {
    p[i] = k.j[i];
    q[i] = p[i] - (v + cross(spin, k.j[i] - k.j[J_PELVIS])) * dt;
  }
}

// How easily each joint is moved, 1 / weight: trunk heavy, hands and feet light. The head weighs as much as the neck, or the ground pushes it into the chest.
static const float EASE[J_SOL] = {.35f, .35f, .5f, .5f, 1, .6f, 1, 1.5f, .6f, 1, 1.5f, .5f, .7f, 1, .5f, .7f, 1, 1.5f, 1.5f};

void Ragdoll::hit(vec3 at, vec3 dv, float dt) {
  float share[J_SOL], even = 0, push = 0, all = 0;
  for (int i = 0; i < J_SOL; i++) {
    share[i] = .25f + .75f * expf(-dot(p[i] - at, p[i] - at) * 9);
    even += share[i] / J_SOL;
    push += share[i] / EASE[i];
    all += 1 / EASE[i];
  }
  const float k = even * all / push;  // the body as a whole gets the speed it would get if all joints weighed the same: blows throw as far as they always did
  for (int i = 0; i < J_SOL; i++) q[i] -= dv * (dt * k * share[i]);
  still = 0;
}

// Muscles and joints brake: every bone gives up part of its speed against its neighbour. What the body turns as a whole is left out before and put back
// after, so that somersaults in the air go on as they are.
void Ragdoll::brake() {
  static const int NEXT[14][2] = {{1, 0}, {2, 1}, {3, 2}, {5, 1}, {8, 1}, {6, 5}, {9, 8}, {7, 6}, {10, 9}, {12, 11}, {15, 14}, {13, 12}, {16, 15}, {4, 3}};
  vec3 c, v;
  float all = 0;
  for (int i = 0; i < J_SOL; i++) {
    c += q[i] / EASE[i];
    v += (p[i] - q[i]) / EASE[i];
    all += 1 / EASE[i];
  }
  c = c / all;
  v = v / all;
  auto turn = [&] {  // the turning of the whole body in this step: angular momentum divided by the inertia (columns X, Y, Z)
    vec3 l, X, Y, Z;
    for (int i = 0; i < J_SOL; i++) {
      const vec3 r = q[i] - c;
      const float m = 1 / EASE[i], rr = dot(r, r);
      l += cross(r, p[i] - q[i] - v) * m;
      X += (vec3{rr, 0, 0} - r * r.x) * m;
      Y += (vec3{0, rr, 0} - r * r.y) * m;
      Z += (vec3{0, 0, rr} - r * r.z) * m;
    }
    const vec3 yz = cross(Y, Z);
    const float det = dot(X, yz);
    return det > 1e-6f ? vec3{dot(l, yz), dot(l, cross(Z, X)), dot(l, cross(X, Y))} / det : vec3{0, 0, 0};
  };
  const vec3 w = turn();
  for (auto &n : NEXT) {
    const int a = n[0], b = n[1];
    const vec3 r = ((p[a] - q[a]) - (p[b] - q[b]) - cross(w, q[a] - q[b])) * (.055f / (EASE[a] + EASE[b]));
    p[a] -= r * EASE[a];
    p[b] += r * EASE[b];
  }
  const vec3 lost = w - turn();
  for (int i = 0; i < J_SOL; i++) p[i] += cross(lost, q[i] - c);
}

// A knee is a hinge and turns with its thigh, not with the chest: the shin bends towards the back of the thigh, and a little to either side because the thigh can turn
// in the hip. Without this the thigh of the drawn body was wrung like a towel. up, right: of the pelvis.
void Ragdoll::leg(int hip, vec3 up, vec3 right) {
  const float MOST = .015f, STIFF = .3f;  // metres in one of the fourteen rounds of a step; the share of what is missing. More of either kicks the feet about
  vec3 &a = p[hip], &k = p[hip + 1], &c = p[hip + 2];
  const float wa = EASE[hip], wk = EASE[hip + 1], wc = EASE[hip + 2], o = hip == J_HIPR ? 1.f : -1.f;
  const vec3 th = k - a, sh = c - k;
  const float l = len(th);
  if (l < .05f) return;
  const vec3 u = th / l, x = cross(u, up);  // hanging down, the axis of the knee points to the left; from there the shortest turn carries it along
  const float g = -dot(up, u);
  if (g > -.94f) {
    vec3 h = right * -1.f;
    h += cross(x, h) + cross(x, cross(x, h)) * (1 / (1 + g));
    const vec3 back = cross(h, u);
    const float b = dot(sh, back), s = dot(sh, h), b1 = std::max(b, .012f), room = .03f + .75f * b1;
    vec3 d = back * (b1 - b) + h * (clampf(s, -room, room) - s);
    if (const float far = len(d); far > 1e-5f) {
      d *= std::min(1.f, MOST / far);  // gently: a leg that lies badly is turned round, not thrown round
      const float r = len(sh) / l, n = STIFF / (wc + wk * (1 + r) * (1 + r) + wa * r * r);
      c += d * (wc * n);
      k -= d * (wk * (1 + r) * n);
      a += d * (wa * r * n);
    }
  }
  const float in = std::min(-.28f * l - dot(k - a, right) * o, MOST);  // one leg does not pass through the other
  if (in > 0) {
    const vec3 d = right * (o * in * STIFF / (wk + wa));
    k += d * wk;
    a -= d * wa;
  }
}

void Ragdoll::step(float dt) {
  t += dt;
  if (upT >= 0) {
    upT += dt;
    return;
  }
  if (still > 1) {  // lies: without this he would creep along by some centimetres. A blow wakes him (hit), and so does a car that moves close by
    bool wake = false;
    for (auto &c : cars.v) wake |= c.on && dot(c.v, c.v) > .01f && carNear(c, p[0], 1.3f);
    if (!wake) return;
  }
  const int(*C)[2] = bones();
  static const float RAD[J_SOL] = {.13f, .14f, .07f, .11f, .06f, .07f, .05f, .04f, .07f, .05f, .04f, .10f, .07f, .06f, .10f, .07f, .06f, .035f, .035f};
  const float g2 = 11.2f * dt * dt, vmax = limit * dt;
  wet = false;
  for (int i = 0; i < J_SOL; i++) {
    vec3 v = (p[i] - q[i]) * keep;
    float l = len(v), wy = waterY(p[i].x, p[i].z);
    if (p[i].y < W.fountainY && len(flat(p[i] - W.fountain)) < W.fountainR - .5f) wy = std::max(wy, W.fountainY);
    if (l > vmax) v *= vmax / l;
    bool w = p[i].y < wy;
    if (w) {
      v *= .955f;
      wet = true;
    }
    if (l > RAD[i] * .8f && l > .02f) {
      float r = W.ray(p[i], v / l, l + RAD[i], true);
      if (r < l) v *= std::max(0.f, r - RAD[i] * .5f) / l;
    }
    q[i] = p[i];
    p[i] += v + vec3{0, w ? g2 * sat((wy - p[i].y) * 3) * .8f - g2 * .35f : -g2, 0};
  }
  auto apart = [&](int a, int b, float m) {
    vec3 d = p[b] - p[a];
    float l = len(d);
    if (l < m && l > 1e-5f) {
      d *= .5f * (l - m) / l;
      p[a] += d;
      p[b] -= d;
    }
  };
  auto hinge = [&](int a, int k, int c, vec3 f, float lim) {
    float e = lim - dot(p[k] - (p[a] + p[c]) * .5f, f);
    if (e > 0) {
      p[k] += f * (e * .4f);
      p[a] -= f * (e * .2f);
      p[c] -= f * (e * .2f);
    }
  };  // elbows bend to the front
  brake();
  for (int it = 0; it < 14; it++) {
    for (int i = 0; i < 33; i++) {
      vec3 &a = p[C[i][0]], &b = p[C[i][1]];
      vec3 d = b - a;
      float l = len(d);
      if (l < 1e-5f) continue;
      const float wa = EASE[C[i][0]], wb = EASE[C[i][1]];
      d *= (l - L[i]) / l / (wa + wb);
      a += d * wa;
      b -= d * wb;
    }
    vec3 up = p[J_CHEST] - p[J_PELVIS], f = norm(cross(up, p[J_HIPR] - p[J_HIPL])), fc = norm(cross(p[J_NECK] - p[J_CHEST], p[J_SHR] - p[J_SHL]));
    const vec3 right = norm(p[J_HIPR] - p[J_HIPL]), stand = norm(projPlane(p[J_CHEST] - (p[J_HIPL] + p[J_HIPR]) * .5f, right));
    leg(J_HIPL, stand, right);
    leg(J_HIPR, stand, right);
    if (const float e = std::min(-dot(p[J_KNR] - p[J_KNL], right), .01f); e > 0) {  // the left knee stays on the left
      p[J_KNR] += right * (e * .5f);
      p[J_KNL] -= right * (e * .5f);
    }
    hinge(J_SHL, J_ELL, J_HAL, -fc, -.04f);
    hinge(J_SHR, J_ELR, J_HAR, -fc, -.04f);
    for (int q_ : {(int)J_HIPL, (int)J_HIPR}) {
      float e = -.17f - dot(p[q_ + 1] - p[q_], f);
      if (e > 0) {
        p[q_ + 1] += f * (e * .5f);
        p[J_PELVIS] -= f * (e * .3f);
      }
    }  // hips do not fold backwards
    apart(J_HIPL, J_ANL, .36f);
    apart(J_HIPR, J_ANR, .36f);
    apart(J_CHEST, J_KNL, .32f);
    apart(J_CHEST, J_KNR, .32f);
    apart(J_CHEST, J_ANL, .50f);
    apart(J_CHEST, J_ANR, .50f);
    apart(J_ANL, J_ANR, .16f);
    apart(J_KNL, J_KNR, .16f);
    apart(J_SHL, J_HAL, .22f);
    apart(J_SHR, J_HAR, .22f);
    apart(J_HEAD, J_HAL, .17f);
    apart(J_HEAD, J_HAR, .17f);
    apart(J_CHEST, J_HAL, .19f);
    apart(J_CHEST, J_HAR, .19f);
    apart(J_PELVIS, J_HAL, .2f);
    apart(J_PELVIS, J_HAR, .2f);
    apart(J_HEAD, J_KNL, .24f);
    apart(J_HEAD, J_KNR, .24f);
  }
  const Vehicle *near[4];
  int nn = 0;
  for (auto &c : cars.v)
    if (nn < 4 && c.on && !((c.id == skip || c.id == over) && t < .5f) && carNear(c, p[0], 1.3f)) near[nn++] = &c;
  float fast = 0;
  for (int i = 0; i < J_SOL; i++) {  // contacts change the speed only by the impact, never by the push out
    vec3 &a = p[i], v = a - q[i], pn;
    float rd = RAD[i];
    Ground g = W.ground(a.x, a.z, a.y + .35f);
    int ramp = g.n.y < .999f ? g.id : -1;
    if (ramp < 0 && g.y > a.y - rd + .13f) g = W.ground(a.x, a.z, a.y - rd + .13f);
    const float soft = powf(std::min(1.f, .5f / EASE[i]), .3f);  // light feet and hands strike faster, but count for less: damage and limping stay as they were
    auto touch = [&](vec3 nn_, float mu, vec3 cv) {
      v -= cv;
      float vn = dot(v, nn_);
      if (vn < 0) {
        slam = std::max(slam, -vn / dt * soft);
        vec3 vt = v - nn_ * vn;
        float l = len(vt), cut = mu * (g2 - vn);
        v = vt * (l > cut ? 1 - cut / l : 0) - nn_ * (vn * .18f);
      }
      v += cv;
    };
    if (g.y + rd > a.y) {
      a.y = g.y + rd;
      touch(g.n, .62f, {0, 0, 0});
    }
    vec3 b = a;
    b.y -= rd;
    if (W.collide(b, rd, .12f, rd * 2, pn, ramp)) {
      a.x = b.x;
      a.z = b.z;
      touch(pn, .3f, {0, 0, 0});
    }
    for (int k = 0; k < nn; k++)
      if (float dp = carBall(*near[k], a, rd, pn); dp > 0) {
        const vec3 cv = carVel(*near[k], a) * dt;
        a += pn * std::min(dp, .02f + std::max(0.f, dot(cv - v, pn)));
        touch(pn, .12f, cv);  // little grip: a heavy trunk and legs that do not fold would be dragged along by a car farther than they used to be
      }  // eased out of a body he lies in: the bones would turn a jump into speed
    q[i] = a - v;
    fast = std::max(fast, dot(v, v));
  }
  still = sqrtf(fast) < .55f * dt || (t > 1.3f && dot(vel(), vel()) < .3f * .3f) ? still + dt : wet && t > 1.2f ? still + dt * .5f : std::max(0.f, still - dt);
  p[J_SOL] = p[J_ANL];
  p[J_SOR] = p[J_ANR];
  p[J_PML] = p[J_HAL];
  p[J_PMR] = p[J_HAR];
}

void Ragdoll::rise() {
  lie = raw();
  upT = 0;
  vec3 up = p[J_CHEST] - p[J_PELVIS], f = cross(up, p[J_HIPR] - p[J_HIPL]), h = flat(up);
  front = f.y < 0;
  if (len(h) < .08f) h = flat(front ? f : -f);
  if (len(h) < .01f) h = {1, 0, 0};
  h = norm(h);
  yaw = front ? atan2f(h.z, h.x) : atan2f(-h.z, -h.x);
  foot = p[J_PELVIS] + (front ? h * -.02f : h * -.42f);
  foot.y = p[J_PELVIS].y;
  vec3 n;
  W.collide(foot, .3f, .4f, 1.6f, n);
  for (auto &c : cars.v)
    if (carNear(c, foot, .5f))
      if (float d = carBall(c, foot + vec3{0, .5f, 0}, .32f, n); d > 0 && n.y < .7f) foot += norm(flat(n)) * d;
  foot.y = std::max(W.ground(foot.x, foot.z, p[J_PELVIS].y + .45f).y, carsGround(foot, p[J_PELVIS].y + .25f, nullptr));
}

Skel Ragdoll::raw() const {
  Skel k;
  memcpy(k.j, p, sizeof k.j);
  return k;
}

Skel Ragdoll::skel(const Look &l) const {
  if (upT < 0) return raw();
  return blendSkel(lie, clipSkel(foot, yaw, front ? CL_UPFRONT : CL_UPBACK, upT + .06f, l), smooth(0, .42f, upT));
}

// ---- the pose of a passer-by, a policeman or anybody else in Snap::npc -----------
Skel npcSkel(const NpcS &n, const Look &l, const Snap &s) {
  static const Clip *hits[] = {&CL_JAB, &CL_CROSS, &CL_HOOK, &CL_KICK, &CL_BAT};
  Move m;
  m.phase = n.phase;
  m.speed = n.speed;
  switch (n.pose) {
    case PK_RAGDOLL: {
      int i = (int)(n.a + .5f);
      if (i >= 0 && i < RAG_ALL) return s.rag[i].k;
      break;
    }
    case PK_COWER: {
      PoseKey k = keyAt(CL_COWER, n.a);
      k.v[KP_Y] += .008f * sinf(s.t * 17 + n.id);
      return sized(solveBody(poseBody(n.p, n.yaw, k, l)), n.p, l.scale);
    }
    case PK_HANDSUP:
      return clipSkel(n.p, n.yaw, CL_HANDSUP, .5f + .5f * sinf(s.t * .9f + n.id), l);
    case PK_FALLEN:
      return clipSkel(n.p, n.yaw, CL_FALLEN, n.a, l);
    case PK_PUNCH:
      return clipSkel(n.p, n.yaw, *hits[std::max(0, std::min(4, (int)(n.b + .5f)))], n.a, l, 1);
    case PK_SIT:
      return walkSkel(n.p, n.yaw, n.phase, 0, n.react, n.cheer, true, l, n.id);
    case PK_RUN: {
      BodyIn b = moveBody(n.p, n.yaw, m, l, s.t);
      if (n.b > .05f)
        for (int q = 0; q < 2; q++) {
          vec3 f = yawDir(n.yaw), o = cross(f, vec3{0, 1, 0}) * (q ? 1.f : -1.f), sh = shoulderAt(b, q);
          reachTo(b, q, sh + f * .16f + vec3{0, .34f + .05f * sinf(s.t * 14 + q * 2 + n.id), 0} + o * .10f, o - vec3{0, .5f, 0}, n.b);
        }
      return sized(solveBody(b), n.p, l.scale);
    }
    case PK_AIM: {
      m.crouch = n.cheer;
      BodyIn b = moveBody(n.p, n.yaw, m, l, s.t);
      vec3 f = yawDir(n.yaw);
      aimPose(b, f * cosf(n.a) + vec3{0, sinf(n.a), 0}, false, 1, n.b);
      return sized(solveBody(b), n.p, l.scale);
    }
    default:
      break;
  }
  return walkSkel(n.p, n.yaw, n.phase, n.speed, n.react, n.cheer, false, l, n.id);
}
