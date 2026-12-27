#include "characters/poses.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

#include "world/world.h"
#include "world/world_types.h"

void buildBoard(MB &m, vec4 graphic) {
  const int N = 26, K = 8;
  auto prof = [](float x) {
    float a = fabsf(x);
    return a > .245f ? powf((a - .245f) / .16f, 1.5f) * .062f : 0.f;
  };
  auto wid = [](float x) {
    float a = fabsf(x), e = .30f;
    return a > e ? .103f * sqrtf(std::max(0.f, 1 - powf((a - e) / (BOARD_HALF - e), 2.3f))) : .103f;
  };
  for (int side = 0; side < 2; side++)
    for (int i = 0; i < N; i++)
      for (int k = 0; k < K; k++) {
        float x0 = lerp(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerp(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
        float v0 = -1 + 2.f * k / K, v1 = v0 + 2.f / K;
        auto P = [&](float x, float v) { return vec3{x, DECK_Y + prof(x) + .007f * v * v - (side ? .012f : 0), v * wid(x)}; };
        vec3 a = P(x0, v0), b = P(x1, v0), c = P(x1, v1), d = P(x0, v1);
        if (side) {
          m.st = S({1, 1, 1}, M_SIGN, .3f, 0, 1);
          auto U = [&](vec3 p) { return vec2{lerp(graphic.x, graphic.z, p.x / (2 * BOARD_HALF) + .5f), lerp(graphic.y, graphic.w, p.z / .206f + .5f)}; };
          vec3 n{0, -1, 0};
          uint32_t q = m.vert(a, n, U(a));
          m.vert(b, n, U(b));
          m.vert(c, n, U(c));
          m.vert(d, n, U(d));
          m.tri(q, q + 1, q + 2);
          m.tri(q, q + 2, q + 3);
        } else {
          m.st = S(0x1a1a1c, M_GRIP, .95f);
          m.quad(d, c, b, a);
        }
      }
  m.st = S(0xd8a860, M_PLAIN, .6f);
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < N; i++) {
      float x0 = lerp(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerp(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
      vec3 a{x0, DECK_Y + prof(x0) + .007f, s * wid(x0)}, b{x1, DECK_Y + prof(x1) + .007f, s * wid(x1)}, dn{0, -.012f, 0};
      m.quad(a + dn, b + dn, b, a);
    }
  for (float s : {-.215f, .215f}) {
    m.st = S(0xb8bcc2, M_METAL, .3f, 0, .95f);
    m.box({s, DECK_Y - .018f, 0}, {.042f, .006f, .028f});
    m.box({s - sgn(s) * .008f, DECK_Y - .038f, 0}, {.018f, .02f, .016f});
    m.cyl({s, .030f, -.07f}, {s, .030f, .07f}, .012f, .012f, 8);
    m.st = S(0xf2efe6, M_PLAIN, .35f);
    for (float w : {-.086f, .086f}) {
      m.cyl({s, .0275f, w - .017f}, {s, .0275f, w + .017f}, .0275f, .0275f, 16);
      m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
      m.cyl({s, .0275f, w - .019f}, {s, .0275f, w + .019f}, .011f, .011f, 8);
      m.st = S(0xf2efe6, M_PLAIN, .35f);
    }
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    for (float a : {-.03f, .03f})
      for (float b : {-.018f, .018f}) m.box({s + a, DECK_Y + .002f, b}, {.004f, .0015f, .004f});
  }
}

Pose restPose() {
  Pose p;
  p[P_CROUCH] = .15f;
  p[P_BEND] = .20f;
  p[P_TWIST] = .55f;
  p[P_HIPTW] = .12f;
  p[P_LX] = .20f;
  p[P_RX] = -.25f;
  p[P_LYAW] = .50f;
  p[P_RYAW] = .06f;
  p[P_ALX] = .14f;
  p[P_ALY] = -.46f;
  p[P_ALZ] = .12f;
  p[P_ARX] = -.12f;
  p[P_ARY] = -.47f;
  p[P_ARZ] = .10f;
  return p;
}

static float deckRise(float x) {
  float a = fabsf(x);
  return a > .245f ? powf((std::min(a, BOARD_HALF) - .245f) / .16f, 1.5f) * .062f : 0.f;
}
Skel skaterSkel(const Pose &p, vec3 board, quat bq, vec3 body, vec3 look, vec3 grabPt) {
  vec3 F = qrot(bq, {1, 0, 0}), U = qrot(bq, {0, 1, 0}), T = qrot(bq, {0, 0, 1});
  BodyIn b;
  vec3 top = board + U * DECK_Y;
  vec3 Bt = norm(projPlane(T, body)), Bf = norm(cross(body, Bt));
  if (dot(Bf, F) < 0) Bf = -Bf;
  auto foot = [&](const float *q, vec3 &an, vec3 &toe, vec3 &up) {  // pitching pivots on the ball or the heel; a standing foot follows the kick of the deck
    float on = smooth(.09f, .01f, fabsf(q[1])), r0 = deckRise(q[0] - .035f), r1 = deckRise(q[0] + .035f), rl = q[5] - on * atanf((r1 - r0) / .07f),
          sp = sinf(q[4]), cp = cosf(q[4]);
    vec3 d0 = norm(T * cosf(q[3]) + F * sinf(q[3])), n = norm(U * cosf(rl) + F * sinf(rl));
    d0 = norm(projPlane(d0, n));
    vec3 c = top + F * q[0] + U * (q[1] + on * (.006f + std::max(r0, r1) * .8f)) + T * q[2], d = d0 * cp + n * sp;
    up = n * cp - d0 * sp;
    float pv = q[4] < 0 ? .065f : -.105f;
    vec3 at = c + d0 * pv;
    an = at - d * (pv + .055f) + up * ANKLE;
    toe = an + d * .15f;
  };
  foot(&p.v[P_LX], b.anL, b.toeL, b.upL);
  foot(&p.v[P_RX], b.anR, b.toeR, b.upR);
  float cr = p[P_CROUCH], h = lerp(.845f, .36f, cr);
  vec3 mid = top + U * ANKLE;
  float ht = p[P_HIPTW], tw = p[P_TWIST], bd = p[P_BEND];
  b.up = norm(body - Bf * p[P_TILT] * .6f);
  b.hipR = norm(-Bf * cosf(ht) + Bt * sinf(ht));
  b.pelvis = mid + body * h - (Bt * cosf(ht) + Bf * sinf(ht)) * (.04f + .19f * cr) + Bf * p[P_SHX] + Bt * p[P_SHZ];
  for (int it = 0; it < 4; it++)
    for (int q = 0; q < 2; q++) {
      vec3 hp = b.pelvis + b.hipR * (q ? .095f : -.095f) - b.up * .03f, d = (q ? b.anR : b.anL) - hp;
      float l = len(d);
      if (l > .842f) b.pelvis += d * (1 - .842f / l);
    }  // never leave a foot out of reach
  vec3 fd = norm(Bt * cosf(tw * .8f) + Bf * sinf(tw * .8f));
  b.spine = norm(body * cosf(bd) + fd * sinf(bd) - Bf * p[P_TILT]);
  b.shR = norm(projPlane(-Bf * cosf(tw) + Bt * sinf(tw), b.spine));
  float g = sat(fabsf(p[P_GRAB])), go = sgn(dot(grabPt - board, T));
  bool rt = p[P_GRAB] > 0;
  vec3 gw = grabPt + T * (go * .024f) + U * .060f;  // wrist just outside the edge, fingers under the deck
  for (int it = 0; it < 6 && g > .01f; it++) {
    vec3 sh = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + b.shR * (rt ? .185f : -.185f), d = gw - sh;
    float e = std::max(0.f, len(d) - .535f) * g;
    d = norm(d);
    b.pelvis += d * (e * .55f);
    b.spine = norm(b.spine + projPlane(d, b.spine) * (e * 1.5f));
    b.shR = norm(projPlane(b.shR + d * (rt ? e : -e), b.spine));
  }  // the body folds until the arm is long enough
  {
    vec3 f = norm(cross(body, b.shR)), v = norm(projPlane(look, body));
    float a = atan2f(dot(cross(v, f), body), dot(f, v)), m = clampf(a, -1.25f, 1.25f);
    b.look = norm((f * cosf(m) + cross(f, body) * sinf(m)) * len(projPlane(look, body)) + body * dot(look, body));
  }  // the neck only turns so far
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f, sl = ch - b.shR * .185f, sr = ch + b.shR * .185f;
  b.haL = sl + Bf * p[P_ALX] + body * p[P_ALY] + Bt * p[P_ALZ];
  b.haR = sr + Bf * p[P_ARX] + body * p[P_ARY] + Bt * p[P_ARZ];
  if (g > .01f) {
    vec3 &ha = rt ? b.haR : b.haL;
    ha = lerp(ha, gw, g);
    if (g > .5f) (rt ? b.pmR : b.pmL) = T * (-go * .118f);
  }
  vec3 tl = norm(b.toeL - b.anL), trr = norm(b.toeR - b.anR);
  b.kneeL = projPlane(tl, U) - Bf * .12f + body * .1f;
  b.kneeR = projPlane(trr, U) + Bf * .02f + body * .1f;
  b.elbL = -Bt * .7f - body * .7f + Bf * .35f;
  b.elbR = -Bt * .7f - body * .7f - Bf * .35f;
  return solveBody(b);
}

BodyIn moveBody(vec3 p, float yaw, const Move &m, const Look &L, float tm) {
  BodyIn b;
  const bool back = fabsf(m.dir) > 1.95f;
  const float dir = back ? wrapPi(m.dir + PI) : m.dir;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U), D = yawDir(yaw + dir), H = yawDir(yaw + dir * .55f), HR = cross(H, U);
  b.shW = L.fem ? .158f : .185f;
  const float v = m.speed, st = smooth(.05f, .8f, v), rn = smooth(2.1f, 3.6f, v), sp = smooth(4.4f, 7.f, v), per = strideOf(v),
              cl = std::min(.62f * per, lerp(.84f, .92f, sp)), duty = cl / per, lat = lerp(L.fem ? .062f : .082f, .055f, rn), cr = m.crouch;
  float c0 = m.phase / TAU, cyc = c0 - floorf(c0);
  if (back) cyc = 1 - cyc;
  const float sw = cosf(TAU * cyc), roll = cosf(TAU * (cyc - .30f)), br = sinf(tm * 1.6f);
  float hh = lerp(lerp(.950f, .914f, st), .900f - .008f * sp, rn) -
             st * lerp(.027f * cosf(2 * TAU * (cyc - .06f)), (.034f + .008f * sp) * cosf(2 * TAU * (cyc - duty * .5f)), rn) - .26f * cr -
             .05f * std::max(0.f, -m.acc);
  b.up = norm(U + F * (.05f * rn + .05f * sp + .12f * m.acc + .10f * cr) + R_ * (m.lean * .7f));
  b.pelvis = p + U * hh + HR * (.020f * st * (1 - .5f * rn) * roll) + F * (.02f * rn + .05f * m.acc - .06f * cr) + R_ * (m.lean * .22f);
  b.hipR = norm(HR + H * (lerp(.13f, .24f, rn) * st * sw) + U * (.035f * st * roll));
  b.spine = norm(U + F * (.045f + .045f * st + .11f * rn + .10f * sp + .22f * m.acc + .42f * cr - .03f * L.belly) + R_ * (m.lean * .9f) +
                 F * (.004f * br * (1 - st)));
  b.shR = norm(R_ - F * (lerp(.16f, .34f, rn) * st * sw));
  b.look = norm(F + U * (-.06f - .05f * sp + .05f * cr) + R_ * (m.lean * .3f));
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, x1 = lerp(cl * .5f - .055f, cl * .42f, rn), x0 = x1 - cl;
    float c = cyc + (q ? 0 : .5f), x, pt, y = 0;
    c -= floorf(c);
    if (c < duty) {
      float k = c / duty;
      x = x1 - c * per;
      pt = lerp(.30f, .12f, rn) * smooth(.16f, 0, k) - .95f * powf(sat((k - .55f) / .45f), 1.4f);
    } else {
      float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = lerp(-.28f, -.85f, rn);
      x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
      pt = lerp(-.95f, .30f, smooth(.05f, .80f, u));
      pt = lerp(pt, lerp(-1.35f, .12f, smooth(.25f, .85f, u)), rn);
      y = lerp(.045f * sinf(PI * u), lerp(.21f, .34f, sp) * sinf(PI * powf(u, .72f)), rn);
    }
    const float toes = st * std::max(0.f, -pt) * (c < duty ? 1 : 1 - smooth(0, .35f, (c - duty) / (1 - duty)));
    float side = lerp(.105f, lat, st);
    x = lerp(q ? -.05f : .06f, x, st);
    pt *= st;
    y *= st;
    vec3 d0 = norm(H + HR * (o * lerp(.26f, .08f, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt), at;
    float pv = pt < 0 ? BALL : -.08f;
    at = p + D * x + d0 * pv + HR * (o * side) + U * y;
    (q ? b.bendR : b.bendL) = toes;
    vec3 an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = H + HR * (o * .10f);
  }
  for (int q = 0; q < 2; q++) {  // arms swing against the legs; elbows fold as the pace rises
    const float o = q ? 1.f : -1.f, a = q ? -sw : sw, fs = a * st, t = .5f + .5f * a;
    vec3 sh = shoulderAt(b, q), out = R_ * o;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    vec3 w = F * (.055f + (fs > 0 ? .21f : .18f) * fs + .06f * cr) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs) - .004f * br * (1 - st)) +
             out * (.045f + fat - .03f * std::max(0.f, fs)),
         bk = lerp(F * -.17f - U * .31f + out * .07f, F * -.27f - U * .25f + out * .06f, sp),
         fw = lerp(F * .31f - U * .13f - out * .07f, F * .36f + U * .02f - out * .09f, sp), r = lerp(bk, fw, t) - U * (.07f * sinf(PI * t));
    vec3 fd = lerp(w, r, rn);
    (q ? b.haR : b.haL) = sh + fd;
    (q ? b.elbR : b.elbL) = F * lerp(-1.f, -.7f, rn) - U * lerp(.35f, .55f, rn) + out * .35f;
    if (rn > .5f) (q ? b.pmR : b.pmL) = restPalm(norm(fd + F * .3f), F, b.spine, q) * .105f;
  }
  return b;
}

// ---- pedestrians ----
Skel walkSkel(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed) {
  if (speed > 2.1f && !sit) {
    Move m;
    m.phase = phase;
    m.speed = speed;
    return sized(solveBody(moveBody(p, yaw, m, L, gTime + seed)), p, L.scale);
  }  // running people: see strideOf for the phase
  BodyIn b;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  const float st = sit ? 0 : smooth(.05f, .7f, speed), idle = 1 - st, sc = L.scale, tm = gTime + seed * 1.7f;
  const int kind = seed % 5;
  b.shW = L.fem ? .158f : .185f;
  // the phase runs 4.75 rad per metre, so a planted foot travels back exactly as fast as the body moves on
  const float per = TAU / 4.75f / sc, duty = .62f, c0 = phase / TAU;
  float cyc = c0 - floorf(c0), sw = cosf(TAU * cyc);
  float lat = L.fem ? .062f : .082f;
  float hh = lerp(.950f, .913f - .027f * cosf(2 * TAU * (cyc - .06f)), st) - .085f * react, wt = idle * (kind & 1 ? 1.f : -1.f),
        sway = .006f * sinf(tm * .9f) * idle;
  cheer = sat(cheer * 1.8f);
  float beat = sinf(tm * 8.5f);
  hh -= cheer * (.045f + .035f * beat);
  b.up = U;
  b.pelvis = p + U * hh + R_ * (.020f * st * cosf(TAU * (cyc - .30f)) + .045f * wt * (1 - cheer) + sway) - F * (react * .10f - .01f * st);
  b.hipR = norm(R_ + F * (.13f * st * sw + .10f * wt) + U * (.035f * st * cosf(TAU * (cyc - .30f)) + .05f * wt));
  b.spine = norm(U + F * (.045f + .045f * st - .03f * L.belly - react * .22f + cheer * .02f) - R_ * (.045f * wt * (1 - cheer)));
  b.shR = norm(R_ - F * (.16f * st * sw + .06f * wt));
  float lk = .32f * sinf(tm * .37f) + .12f * sinf(tm * 1.1f);
  b.look = norm(F + U * (-.06f + react * .05f) + R_ * (lk * (1 - st * .75f) * (1 - react)));
  if (sit) {
    Ground g = W.ground(p.x + F.x * .5f, p.z + F.z * .5f, p.y - .05f);
    float gy = std::max(g.y, p.y - .52f) - p.y;
    b.pelvis = p + U * .115f - F * .02f;
    b.spine = norm(U + F * .22f);
    b.hipR = b.shR = R_;
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f;
      vec3 a = p + F * (.44f - .06f * q) + R_ * (o * .13f) + U * (gy + ANKLE);
      (q ? b.anR : b.anL) = a;
      (q ? b.toeR : b.toeL) = a + norm(F + R_ * (o * .25f)) * .15f;
      (q ? b.kneeR : b.kneeL) = U + F * .4f + R_ * (o * .15f);
    }
  } else
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f, c = cyc + (q ? 0 : .5f);
      c -= floorf(c);
      const float x1 = duty * per * .5f - .055f, x0 = x1 - duty * per;
      float x, pt, y = 0;
      if (c < duty) {
        x = x1 - c * per;
        pt = .30f * smooth(.10f, 0, c) - .95f * powf(sat((c - .36f) / (duty - .36f)), 1.4f);
      } else {
        float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = -.28f;
        x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
        pt = lerp(-.95f, .30f, smooth(.05f, .80f, u));
        y = .045f * sinf(PI * u);
      }
      const float toes = st * std::max(0.f, -pt) * (c < duty ? 1 : 1 - smooth(0, .35f, (c - duty) / (1 - duty)));
      float side = lerp(L.fem ? .085f : .105f, lat, st), rx = -.10f * react * q + .03f * react * !q;
      x = lerp((q == (kind & 1) ? -.005f : .035f) + rx * 2, x, st);
      pt *= st;
      y *= st;
      vec3 d0 = norm(F + R_ * (o * lerp(.26f, .10f, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt);
      float pv = pt < 0 ? BALL : -.08f;
      (q ? b.bendR : b.bendL) = toes;
      vec3 at = p + F * x + d0 * pv + R_ * (o * side) + U * y, an = at - d * pv + up * ANKLE;
      (q ? b.anR : b.anL) = an;
      (q ? b.toeR : b.toeL) = an + d * .15f;
      (q ? b.upR : b.upL) = up;
      (q ? b.kneeR : b.kneeL) = F + R_ * (o * .10f);
    }
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + U * .5f) * .085f, hd = b.pelvis + b.spine * .36f + U * .305f + F * .03f;
  bool pock = !L.bag && !L.hold && (L.topT == 1 || L.topT == 5) && kind < 3;
  for (int q = 0; q < 2; q++) {
    float o = q ? 1.f : -1.f, a = q ? -sw : sw;
    const bool load = q && (L.bag == 2 || L.bag == 3);
    vec3 sh = ch + b.shR * (o * b.shW), out = R_ * o, h, pm{}, el = -F - U * .35f + out * .35f;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    float fs = a * st;
    h = sh + F * (.055f + (fs > 0 ? .21f : .18f) * fs) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs)) +
        out * (.045f + fat - .03f * std::max(0.f, fs));
    if (sit) {
      h = b.pelvis + F * .33f + out * .11f + U * .10f;
      el = -F * .3f - U + out * .5f;
      pm = -U * .07f;
    }
    if (pock) {
      h = b.pelvis + out * .165f + F * .10f - U * .015f;
      el = -F + out * .8f;
      pm = -out * .07f;
    } else if (idle > .5f && !sit && !L.hold && L.bag < 2) {
      if (kind == 2) {
        h = q ? ch - R_ * .115f + F * .185f - U * .145f : ch + R_ * .085f + F * .165f - U * .205f;
        el = -U + out * .7f + F * .1f;
        pm = -F * .07f;
      }  // arms folded
      else if (kind == 4) {
        h = b.pelvis + out * .19f + U * .07f + F * .04f;
        el = out - F * .5f;
        pm = -out * .07f;
      }  // hands on hips
    }
    if (L.hold == 1 && !q) {
      h = hd - R_ * .150f + F * .015f - U * .060f;
      pm = R_ * .075f - U * .01f;
      el = -U - R_ * .55f + F * .2f;
    }
    if (L.hold == 2 && !q) {
      h = ch - R_ * .13f + F * (.20f + .01f * sw * st) - U * .16f;
      pm = R_ * .07f;
      el = -U - R_ * .3f - F * .3f;
    }
    if (load) {
      h = sh + out * (.075f + fat) - U * .535f + F * (.03f + .06f * fs);
    }
    if (react > .02f) {
      float k = smooth(0, .8f, react) * (load ? .25f : 1);
      h = lerp(h, sh + F * .33f + U * (.06f + .05f * o) + out * .06f, k);
      if (k > .5f) pm = norm(F + U * .25f) * .07f;
      el = lerp(el, -U + out * .8f, k);
    }
    if (cheer > .02f) {
      vec3 t;
      int v = seed % 3;
      if (v == 0) {
        t = sh + U * (.44f + .05f * beat) + out * (.16f + .04f * beat) + F * .10f;
        if (cheer > .5f) pm = F * .07f;
      } else if (v == 1) {
        t = ch + F * .33f - U * .03f + out * (.035f + .10f * sat(sinf(tm * 21) * .8f + .4f));
        if (cheer > .5f) pm = -out * .07f;
      } else if (q) {
        t = sh + U * (.42f + .08f * beat) + F * .14f + out * .05f;
        if (cheer > .5f) pm = -out * .12f;
      } else
        t = lerp(h, sh + F * .20f - U * .30f, .6f);
      if (load) {
        t = h;
        pm = {};
      }
      h = lerp(h, t, cheer);
      el = lerp(el, F * .25f + out - U * .4f, cheer);
    }
    (q ? b.haR : b.haL) = h;
    (q ? b.elbR : b.elbL) = el;
    (q ? b.pmR : b.pmL) = pm;
  }
  Skel k = solveBody(b);
  if (sc != 1)
    for (auto &q : k.j) q = p + (q - p) * sc;
  return k;
}

Look roleLook(int role, Rng &r) {
  Look l = citizenLook(r);
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  const bool man = !l.fem;
  if (role == RL_ANY) return l;
  l.bag = l.hold = l.hatT = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = false;
  l.longS = true;
  l.sole = rgb(0x141210);
  if (man && l.hairT == 2) l.hairT = 0;
  const int hair = man ? (l.hairT == 6 ? 0 : l.hairT) : 9;
  switch (role) {
    case RL_COP:
      l.topT = 2;
      l.top = rgb(0x18213a);
      l.pants = rgb(0x141a2c);
      l.baggy = 1.14f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = rgb(0x18213a);
      l.wear = WR_BELT | WR_BADGE | WR_PATCH;
      l.beard = l.beard == 2 ? 0 : l.beard;
      l.hairT = hair;
      l.glasses = r.chance(.25f);
      l.belly = man && r.chance(.3f) ? r.r(.3f, .8f) : 0;
      break;
    case RL_WORKER:
      l.topT = r.chance(.5f) ? 0 : 1;
      l.top = pk({0x6a6f78, 0x4a5d80, 0x7a6a4a, 0x35533a});
      l.top2 = l.top * .8f;
      l.pants = pk({0x3b4d6e, 0x7a5f3a, 0x4a4434});
      l.baggy = 1.35f;
      l.shoeT = 2;
      l.shoe = rgb(0xa8743a);
      l.hatT = 7;
      l.hat = pk({0xd8a818, 0xd8d8d2, 0xc8641c, 0x2f62a8});
      l.wear = WR_VEST;
      l.hairT = hair;
      break;
    case RL_TOURIST:
      l.topT = r.chance(.3f) ? 6 : 0;
      l.longS = false;
      l.top = pk({0xc2703a, 0x3f8aa8, 0xb84a52, 0x5a9a5e, 0xc2a83a, 0x8a5aa0, 0xb8b4a8});
      l.pants = pk({0xa8946a, 0x8a8468, 0x5a6d8e});
      l.baggy = 1.25f;
      l.wear = WR_CAMERA | (r.chance(.6f) ? WR_POUCH : 0) | (r.chance(.6f) && l.topT == 0 ? WR_SHORTS : 0);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d4ca);
      l.sole = rgb(0xd0ccc0);
      l.hatT = r.chance(.4f) ? 3 : r.chance(.5f) ? 2 : 0;
      l.hat = pk({0xb8ac8a, 0xb84a52, 0x3f6a9a});
      l.bag = r.chance(.4f) ? 1 : 0;
      l.glasses = r.chance(.4f);
      if (man) {
        l.belly = r.r(.2f, .9f);
        l.bulk = r.r(1, 1.15f);
      }
      break;
    case RL_COOK:
      l.topT = 2;
      l.top = rgb(0xb8b4aa);
      l.pants = pk({0x3a3d46, 0x26282e});
      l.trim = pk({0xd2cec4, 0x2a2d35, 0x5a1c20});
      l.baggy = 1.25f;
      l.shoeT = 1;
      l.shoe = rgb(0x17171a);
      l.hatT = r.chance(.6f) ? 8 : 0;
      l.hat = rgb(0xc0bcb2);
      l.wear = WR_APRON;
      l.hairT = hair;
      break;
    case RL_NURSE:
      l.topT = 0;
      l.longS = r.chance(.4f);
      l.top = pk({0x3a7f86, 0x4a78a8, 0x8a5a86, 0x4a8a6a});
      l.top2 = rgb(0xb0aca2);
      l.pants = l.top;
      l.baggy = 1.22f;
      l.shoe = rgb(0xc8c4ba);
      l.sole = rgb(0xc0bcb2);
      l.wear = WR_BADGE;
      l.hairT = hair;
      break;
    case RL_DOORMAN:
      l.topT = 3;
      l.top = pk({0x5a1a20, 0x1c2a4a, 0x23402f});
      l.pants = rgb(0x17181c);
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = l.top;
      l.wear = WR_BRASS;
      l.hairT = hair;
      break;
    case RL_COURIER:
      l.topT = r.chance(.5f) ? 2 : 0;
      l.top = pk({0x2f6a4a, 0x8a3a1c, 0x3a4a7a});
      l.top2 = l.top;
      l.pants = l.topT ? l.top * .7f : rgb(0x26282e);
      l.baggy = 1.2f;
      l.shoe = rgb(0x26262a);
      l.hatT = 2;
      l.hat = l.top;
      l.bag = 4;
      l.bagC = pk({0xc07a1c, 0x24262c, 0x8a2a26});
      l.wear = l.topT ? 0 : WR_SHORTS;
      break;
    default:
      l.topT = 0;
      l.longS = true;
      l.top = pk({0xb0aca2, 0x8aa0b8, 0xb09a9a, 0x9a9ab0});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x343841, 0x4a4434});
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0x2f5a44, 0x6a4a1c});
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x1a1614);
      l.wear = WR_TIE;
      l.hold = r.chance(.3f) ? 1 + r.i(2) : 0;
      l.bag = r.chance(.3f) ? 3 : 0;
      l.bagC = rgb(0x2a1a12);
      l.hairT = hair;
      break;
  }
  return l;
}

// Anybody in the street: mostly private people, now and then somebody at work.
static vec3 worn(vec3 c) {
  const float L = dot(c, vec3{.21f, .72f, .07f});
  return lerp(vec3{1.02f, 1, .95f} * L, c, .62f) * (L > .30f ? .30f / L + (1 - .30f / L) * .6f : 1.f);
}  // dye that has seen the wash: a street full of people stays quieter than the player and the signs
Look randomLook(Rng &r) {
  float k = r.f();
  Look l = k > .30f ? citizenLook(r)
                    : roleLook(k < .11f    ? RL_TOURIST
                               : k < .17f  ? RL_CLERK
                               : k < .21f  ? RL_WORKER
                               : k < .24f  ? RL_COURIER
                               : k < .27f  ? RL_NURSE
                               : k < .285f ? RL_COOK
                                           : RL_DOORMAN,
                               r);
  for (vec3 *c : {&l.top, &l.top2, &l.pants, &l.hat, &l.bagC}) *c = worn(*c);
  return l;
}

Look citizenLook(Rng &r) {
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  Look l;
  int sk = r.i(9);
  static const unsigned skin[] = {0xb58666, 0xa2714f, 0x8a5c3d, 0x6a4128, 0x503020, 0xaa7a56, 0x432a1c, 0xbd8f70, 0xb08062};
  l.skin = rgb(skin[sk]);
  bool dark = sk == 3 || sk == 4 || sk == 6;
  l.hair = dark ? pk({0x14100e, 0x1c1411}) : pk({0x1a1210, 0x2c1c12, 0x4a2f1a, 0x8a5f2c, 0x5c2a18});
  l.hat = pk({0x1f3f7d, 0xa82626, 0x202024, 0xc09a34, 0x35533a, 0x5a5e66});
  l.trim = rgb(0xd8d4c8);
  l.shoe = pk({0xd8d4ca, 0x26262a, 0x8a8c90});
  l.bagC = pk({0x24262c, 0x1f3a5c, 0x7a2420, 0x4a4a34});
  l.scale = r.r(.95f, 1.05f);
  l.bulk = r.r(.94f, 1.10f);
  l.hairT = dark ? (r.chance(.25f) ? 2 : r.chance(.3f) ? 7 : r.chance(.4f) ? 3 : 0) : (r.chance(.25f) ? 6 : 0);
  l.beard = r.chance(.2f) ? 1 : r.chance(.15f) ? 2 : r.chance(.35f) ? 3 : 0;
  const vec3 denim = pk({0x3b4d6e, 0x2a3650, 0x47597a, 0x5a6d8e});
  switch (r.i(10)) {
    case 0:
      l.topT = 5;
      l.top = pk({0xb0281f, 0x1b1c22, 0xc07a1c, 0x24407a, 0x8d9096, 0x2f5a44});
      l.pants = denim;
      l.baggy = r.r(1.45f, 1.6f);
      l.shoeT = 2;
      l.shoe = rgb(0xb07a3c);
      l.sole = rgb(0x6a4a2c);
      l.hatT = r.chance(.6f) ? 1 : r.chance(.5f) ? 2 : 0;
      l.bulk += .04f;
      break;  // puffer, denim, boots
    case 1:
      l.topT = 6;
      l.top = pk({0x16376e, 0x7c1a24, 0x1a1a1e, 0x1f5c3c, 0x6a6f78});
      l.pants = r.chance(.7f) ? l.top : rgb(0x1a1a1e);
      l.stripes = true;
      l.baggy = 1.3f;
      l.shoe = rgb(0xe2ded4);
      l.phones = r.chance(.4f);
      l.hatT = l.phones ? 0 : r.chance(.5f) ? 2 : 3;
      break;  // tracksuit
    case 2:
    case 3:
      l.topT = r.chance(.65f) ? 4 : 3;
      l.top = l.topT == 4 ? pk({0x23262f, 0x343841, 0x3b332c, 0x1f2a40}) : pk({0x8a6f4c, 0x26282e, 0x4a4f5a});
      l.pants = l.topT == 4 ? l.top : rgb(0x24262c);
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0xb08a2c, 0x2f5a44});
      l.baggy = 1.12f;
      l.shoeT = 1;
      l.shoe = pk({0x1a1614, 0x3a2416});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 3 : 0;
      l.bagC = pk({0x2a1a12, 0x15151a, 0x5a3a20});
      l.hatT = r.chance(.25f) ? 4 : 0;
      l.hat = l.top * .9f;
      l.hairT = r.chance(.4f) ? 8 : dark ? 3 : 0;
      if (r.chance(.5f)) {
        l.hair = pk({0x77736c, 0x9a968e, 0x4a4643});
        l.belly = r.r(.3f, .9f);
      }
      l.glasses = r.chance(.35f);
      l.hold = l.bag == 3 || r.chance(.4f) ? 0 : 1;
      if (l.bag == 3 && r.chance(.35f)) l.hold = 1;
      break;  // business
    case 4:
      l.topT = 1;
      l.top = pk({0x6a6f78, 0x22242a, 0x7a2424, 0x27405e, 0x3d5a3f, 0xa8752c});
      l.pants = r.chance(.5f) ? denim : pk({0x7a6a4a, 0x3a3d33, 0x26282e});
      l.baggy = 1.5f;
      l.bag = r.chance(.6f) ? 1 : 0;
      l.phones = r.chance(.35f);
      l.hatT = l.phones ? 0 : r.chance(.35f) ? 5 : r.chance(.4f) ? 2 : 0;
      if (l.hatT == 5) l.hat = l.top;
      l.capBack = r.chance(.4f);
      break;  // hoodie
    case 5:
      l.topT = 2;
      l.open = true;
      l.top = pk({0x4a5d80, 0x6a4526, 0x1c1c20, 0x6b2a22, 0x4d5636});
      l.top2 = pk({0xb8b2a4, 0x9c9a94, 0x8a2a26, 0x30333c});
      l.pants = r.chance(.6f) ? pk({0x2a3650, 0x26282e}) : pk({0x7a6a4a, 0x3a3d33});
      l.baggy = r.r(1.15f, 1.45f);
      l.hatT = r.chance(.3f) ? 2 : 0;
      l.hold = r.chance(.35f) ? 2 : 0;
      break;  // open jacket
    case 6:
      l.longS = r.chance(.4f);
      l.top = pk({0x8c2a2a, 0x2c4a78, 0x3a6a4c, 0xb07a24, 0x6a6f78, 0x5a3a6a});
      l.top2 = pk({0xa8a496, 0x26282e});
      l.pants = r.chance(.6f) ? denim : rgb(0x7a6a4a);
      l.baggy = r.r(1.35f, 1.6f);
      l.hatT = r.chance(.5f) ? 2 + r.i(2) : 0;
      l.capBack = r.chance(.5f);
      l.phones = !l.hatT && r.chance(.3f);
      break;  // tee and baggy jeans
    case 7:
      l.topT = 3;
      l.fem = true;
      l.top = pk({0x7c2028, 0x2a2c34, 0x9a7c54, 0x51604a, 0x5b3a55});
      l.pants = pk({0x26282e, 0x2a3650});
      l.baggy = 1.1f;
      l.shoeT = 2;
      l.shoe = pk({0x2a1a12, 0x17171a});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.5f) ? 2 : 4;
      l.bagC = l.bag == 2 ? pk({0xb08a5a, 0xc8c2b2, 0xa83a4c}) : pk({0x5a2a1a, 0x17171a, 0x8a5a2c});
      break;  // woman in a long coat
    case 8:
      l.fem = true;
      l.skirt = true;
      l.topT = r.chance(.5f) ? 2 : 0;
      l.longS = true;
      l.top = pk({0x9c3040, 0x2f5a78, 0xa8926a, 0x3a3d46, 0x6b4a72});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x5a2a30, 0x34507a, 0x6b5a3a});
      l.trim = r.chance(.5f) ? l.skin : pk({0x1c1a1e, 0x3a2c2c});
      l.shoeT = 1;
      l.shoe = pk({0x17171a, 0x5a2420});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 4 : 2;
      l.bagC = pk({0x6a2a20, 0x17171a, 0xa07a4a});
      break;  // skirt
    default:
      l.fem = true;
      l.topT = r.chance(.4f) ? 1 : r.chance(.5f) ? 5 : 0;
      l.top = pk({0xc25a78, 0x4a8a96, 0x8c2a2a, 0x8d9096, 0x5a4a8a, 0x26282e});
      l.pants = pk({0x4c638e, 0x2a3650, 0x26282e});
      l.baggy = r.r(1.05f, 1.3f);
      l.shoe = pk({0xd8d4ca, 0x26262a});
      l.bag = r.chance(.35f) ? 1 : r.chance(.4f) ? 4 : 0;
      l.hold = l.bag != 1 && r.chance(.4f) ? 1 + r.i(2) : 0;
      l.hatT = r.chance(.2f) ? 1 : 0;
      break;
  }  // woman in jeans
  if (l.fem) {
    l.beard = 0;
    l.bulk = r.r(.90f, 1.04f);
    l.scale = r.r(.90f, .98f);
    l.belly = 0;
    static const int HF[] = {1, 1, 4, 5, 9, 2, 1, 5};
    l.hairT = HF[r.i(8)];
    if (l.hairT == 2 && !dark) l.hairT = 1;
    if (l.hatT == 5) l.hatT = 0;
    if (l.hatT) l.hairT = 1;
  } else if (l.topT != 4 && l.topT != 3 && r.chance(.18f)) {
    l.belly = r.r(.6f, 1.1f);
    l.bulk = r.r(1.12f, 1.22f);
  }
  if ((l.topT == 3 || (l.topT == 2 && !l.open)) && r.chance(.45f)) {
    l.wear |= WR_SCARF;
    l.top2 = pk({0x9c3040, 0xb0a890, 0x34507a, 0x6a6f3a, 0x8a5a86, 0xb07a24});
  }
  return l;
}

Look skaterLook() {
  Look l;
  l.hero = true;
  l.skin = rgb(0xb67f5a);
  l.top = rgb(0x155663);
  l.top2 = rgb(0x7c786e);
  l.longS = true;
  l.pants = rgb(0x33456a);
  l.shoe = rgb(0x26262b);
  l.sole = rgb(0xcfcabd);
  l.trim = rgb(0xc9c4b6);
  l.hair = rgb(0x2c1c12);
  l.hat = rgb(0xb02a1c);
  l.hatT = 1;
  l.topT = 0;
  l.baggy = 1.55f;
  l.beard = 3;
  return l;
}

PoseKey keyAt(const Clip &c, float t) {
  if (t <= c.k[0].v[0]) return c.k[0];
  if (t >= c.len()) return c.k[c.n - 1];
  int i = 1;
  while (c.k[i].v[0] < t) i++;
  const float *a = c.k[i - 1].v, *b = c.k[i].v;
  float h = b[0] - a[0], u = (t - a[0]) / h, u2 = u * u, u3 = u2 * u;
  PoseKey o;
  o.v[0] = t;
  for (int k = 1; k < KP_N; k++) {
    float ma = i > 1 ? (b[k] - c.k[i - 2].v[k]) / (b[0] - c.k[i - 2].v[0]) : 0, mb = i + 1 < c.n ? (c.k[i + 1].v[k] - a[k]) / (c.k[i + 1].v[0] - a[0]) : 0;
    if (i > 1 && (a[k] - c.k[i - 2].v[k]) * (b[k] - a[k]) <= 0) ma = 0;
    if (i + 1 < c.n && (b[k] - a[k]) * (c.k[i + 1].v[k] - b[k]) <= 0) mb = 0;
    o.v[k] = a[k] * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + b[k] * (3 * u2 - 2 * u3) + mb * h * (u3 - u2);
  }
  return o;
}

BodyIn poseBody(vec3 p, float yaw, const PoseKey &key, const Look &L, float grip) {
  const float *k = key.v;
  BodyIn b;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  b.shW = L.fem ? .158f : .185f;
  auto turn = [&](float a) { return U * cosf(a) + F * sinf(a); };
  auto front = [&](float a) { return F * cosf(a) - U * sinf(a); };
  float tl = k[KP_TILT], tb = tl + k[KP_BEND];
  vec3 ff = front(tl), sf = front(tb);
  b.up = norm(turn(tl) + R_ * k[KP_SIDE]);
  b.spine = norm(turn(tb) + R_ * (k[KP_SIDE] * 1.4f));
  b.hipR = norm(projPlane(R_ * cosf(k[KP_HTW]) + ff * sinf(k[KP_HTW]), b.up));
  b.shR = norm(projPlane(R_ * cosf(k[KP_STW]) + sf * sinf(k[KP_STW]), b.spine));
  sf = norm(projPlane(sf, b.spine));
  b.pelvis = p + F * k[KP_X] + U * k[KP_Y];
  b.look = F * cosf(k[KP_LOOK]) + U * sinf(k[KP_LOOK]);
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, *f = k + (q ? KP_RX : KP_LX), *h = k + (q ? KP_BX : KP_AX), pt = f[3], pv = sinf(pt) < 0 ? BALL : -.08f;
    vec3 d0 = norm(F + R_ * (o * .14f)), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt),
         at = p + F * f[0] + d0 * pv + U * f[1] + R_ * (o * f[2]), an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.bendR : b.bendL) = clampf(-pt, 0, .9f) * smooth(.10f, .02f, f[1]);  // only while the toes are on the ground
    (q ? b.kneeR : b.kneeL) = ff + R_ * (o * .14f);
    vec3 sh = shoulderAt(b, q);
    (q ? b.haR : b.haL) = sh + sf * h[0] + b.spine * h[1] + b.shR * (o * h[2]);
    (q ? b.elbR : b.elbL) = -sf * .75f - b.spine * .55f + b.shR * (o * .55f);
    if (grip > 0) (q ? b.pmR : b.pmL) = restPalm(norm((q ? b.haR : b.haL) - sh + sf * .1f), sf, b.spine, q) * lerp(.07f, .112f, grip);
  }
  return b;
}

void aimPose(BodyIn &b, vec3 d, bool smg, float w, float kick) {
  vec3 up = norm(projPlane({0, 1, 0}, d)), r = cross(d, up), ch = b.pelvis + b.spine * .36f;
  b.look = norm(lerp(b.look, d, w));
  vec3 f0 = norm(flat(d)), sr = cross(f0, vec3{0, 1, 0});
  b.shR = norm(lerp(b.shR, projPlane(sr + f0 * (smg ? -.30f : .10f), b.spine), w));
  b.hipR = norm(lerp(b.hipR, projPlane(sr - f0 * .12f, b.up), w * .6f));
  vec3 g = ch + vec3{0, smg ? .06f : .15f, 0} + d * (smg ? .30f : .48f) + r * (smg ? .12f : .05f) - d * (.07f * kick) + up * (.05f * kick);
  reachTo(b, 1, g, -up * .9f + r * .5f, w, -r * .112f);
  reachTo(b, 0, smg ? g + d * .13f - r * .03f + up * .012f : g - r * .055f - up * .035f - d * .01f, -up * .8f - r * .6f, w,
          smg ? up * .1f + r * .05f : r * .112f);
}

Skel blendSkel(const Skel &a, const Skel &b, float t) {
  if (t <= 0) return a;
  if (t >= 1) return b;
  Skel o;
  o.j[0] = lerp(a.j[0], b.j[0], t);
  for (int i = 1; i < J_N; i++) {
    int p = PARENT[i];
    vec3 u = a.j[i] - a.j[p], v = b.j[i] - b.j[p];
    float lu = len(u), lv = len(v);
    vec3 d = u * ((1 - t) / std::max(lu, 1e-5f)) + v * (t / std::max(lv, 1e-5f));
    if (dot(d, d) < 1e-4f) d = cross(u, vec3{.3f, .9f, .2f});
    o.j[i] = o.j[p] + norm(d) * lerp(lu, lv, t);
  }
  return o;
}
