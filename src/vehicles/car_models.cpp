// CarBuild: the models, from body to last screw.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/car_build.h"
#include "vehicles/car_signs.h"
#include "vehicles/car_skin.h"
#include "vehicles/vehicle.h"

// ---- one after the other ----
void CarBuild::bigSedan(Finish bump, Finish frame, bool cage) {
  const CarDef &c = sh.d;
  bool lm = kind == VK_LIMO;
  float f = lm ? 1.41f : 0, r = lm ? -1.41f : 0;
  setHelm();
  hood(2.44f + f, 1.13f + (lm ? 1.50f : 0), c.bowF * .8f);
  trunk(-2.42f + r, -1.90f + (lm ? -1.37f : 0), c.bowR * .9f, .44f, c.yR + .012f);
  float yt = c.sh.back().y - .035f, w0 = .585f, w1 = yt, g1 = .40f, l0 = .425f, l1 = sh.uOf(2.30f + f), tE = sh.uOf(2.24f + f);
  fascia(o.body, false, 0, tE, c.yF + .006f, {{0, g1, w0, w1}, {l0, l1, w0, w1}}, paint);
  grille(0, g1, w0, w1, lm ? 0 : 2, lm ? 7 : 11, chrome);
  surround(o.body, false, 0, g1, w0, w1, lm ? .022f : .014f, chrome, lm ? .012f : .006f);
  headlamp(l0, l1, w0, w1, .085f, {{.50f, .655f, .060f}, {.64f, .655f, .060f}}, sh.uOf(2.47f + f), l1);
  float r0 = .46f, r1 = sh.L - sh.uOf(-2.40f + r), v0 = .62f, v1 = sh.sh(sh.L) - .065f, a = lerp(r0, r1, .34f), b = lerp(r0, r1, .62f);
  fascia(o.body, true, .445f, sh.L - sh.uOf(-2.30f + r), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillamp(r0, a, v0, v1, 2, 50);
  float va = lerp(v0, v1, .30f);
  taillamp(a, r1, va, v1, 0, 60);
  taillamp(a, b, v0, va, 0, 60);
  taillamp(b, r1, v0, va, 1, 60);
  bumper(false, .262f, c.yF, .40f, .285f, .355f, bump);
  bumper(true, .275f, c.yR, 0, 0, 0, bump);
  chin(false, .19f, .266f, trim);
  chin(true, .21f, .279f, trim);
  bumperStrip(false, .468f, lm ? .030f : .045f, .010f, lm ? chrome : trim);
  bumperStrip(true, .478f, lm ? .030f : .045f, .010f, lm ? chrome : trim);
  if (lm) return;
  side4(line(.955f, .965f), line(-.17f, -.19f), line(-.18f, -.20f), line(-.985f, -1.17f, .3f, .95f, .02f), 2.24f, -2.30f, paint);
  glasshouse({{{0, .055f, 0}, {2, -.145f, -.215f}, 0}, {{2, -.235f, -.285f}, {1, .30f, 0}, 1}}, .865f, .925f, frame, trim);
  seats({s.seat, {-.82f, .60f, 0}}, .62f);
  shelf(-1.12f, .925f, .80f);
  cockpit(1.02f, -1.14f, .985f, .84f, inner);
  underside(.20f, 2.4f, -2.45f, .80f);
  exhaust(-2.60f, .23f, .42f, .032f);
  engineBay(1.05f, 2.36f, .72f, .34f, .86f, 8, 0x1c4a86);
  boot(-2.40f, -1.70f, .70f, .42f, .93f);
  plates(.425f, .735f, VP_TRUNK, .026f);
  if (cage && hi) {
    MB m(&o.body);
    m.st = S(0x3a3c3e, M_METAL, .5f, 0, .4f);
    for (float z : {-.66f, 0.f, .66f}) m.cyl({-.36f, .5f, z}, {-.38f, 1.34f, z * .9f}, .012f, .012f, 6);
    m.cyl({-.36f, .96f, -.72f}, {-.36f, .96f, .72f}, .012f, .012f, 6);
    MB g(&o.pane[VP_GLASS_L]);
    g.st = pane;
    g.quad({-.37f, .98f, -.68f}, {-.37f, .98f, .68f}, {-.385f, 1.34f, .58f}, {-.385f, 1.34f, -.58f});
  }
}

void CarBuild::doorStrips(float y, float h, float x0, float x1, float x2, float x3, Finish f) {
  pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) { strip(k, x1 + .03f, x0 - .03f, y, h, .014f, f); });
  pair(o.part[VP_DOOR_RL], o.part[VP_DOOR_RR], [&](Pen &k) {
    if (x3 < x2) strip(k, x3 + .03f, x2 - .03f, y, h, .014f, f);
  });
}

void CarBuild::cab() {
  seatF = S(0x1e2226, M_PLAIN, .45f);
  bigSedan(paint, trim, true);
  moulding(o.body, .99f, 1.15f, .50f, .045f, .014f, trim);
  doorStrips(.50f, .045f, .955f, -.17f, -.18f, -.985f, trim);
  mirrors(.80f, 1.02f, trim);
  antenna({1.35f, .945f, .78f}, .75f, {-.25f, 1, .05f});
  for (int q_ : {1, -1}) {
    decal(o.part[q_ > 0 ? VP_DOOR_FR : VP_DOOR_FL], sh.uOf(.42f), .665f, .56f, .235f, CarSigns::cabDoor, q_);
    if (hi) decal(o.part[q_ > 0 ? VP_DOOR_RR : VP_DOOR_RL], sh.uOf(-.55f), .69f, .26f, .12f, CarSigns::cabMedal, q_);
  }
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L, .845f, .004f), .20f, .042f, CarSigns::badge[0]);
  }
  roofLamp(sh.roof(.16f, 0));
}

void CarBuild::roofLamp(vec3 p) {
  MB m(&o.body);
  m.st = trim;
  m.box(p + vec3{0, .008f, 0}, {.07f, .016f, .22f});
  m.st = S(0xf4f0e0, M_PLAIN, .4f);
  m.roundBox(p + vec3{0, .085f, 0}, {.055f, .068f, .19f}, .02f);
  for (int q_ : {1, -1})
    for (int e = 0; e < 2; e++) {
      mat4 X = mTrans(p + vec3{q_ * (e ? .0585f : .0565f), .085f, 0}) * mQuat(qbasis({0, 0, (float)-q_}, {0, 1, 0}));
      if (e) {
        MB l(&o.lit[LT_ROOF]);
        flag(l, X, .36f, .115f, CarSigns::cabRoof[0], .32f);
      } else
        flag(m, X, .36f, .115f, CarSigns::cabRoof[0], .02f);
    }
}

void CarBuild::police() {
  seatF = S(0x22262e, M_CLOTH, .7f);
  bigSedan(paint, trim, true);
  mirrors(.80f, 1.02f, trim);
  antenna({-1.98f, 1.01f, .30f}, .55f, {-.1f, 1, 0});
  antenna({-1.98f, 1.01f, -.35f}, .30f, {0, 1, 0});
  Finish blue = S(0x173a8a, M_METAL, .28f, 0, .0f);
  const float y = .535f;
  auto band = [&](Pen &k, float a, float b, float yy, float h) {
    k.m.st = blue;
    k.grid(cuts(a, b, .2f), {yy - h, yy + h}, [&](float x, float w) { return sh.side(x, w, .003f); });
  };
  for (float e : {0.f, 1.f}) {
    float yy = y - .055f * e, h = e > 0 ? .012f : .032f;
    pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) { band(k, -.16f, .945f, yy, h); });
    pair(o.part[VP_DOOR_RL], o.part[VP_DOOR_RR], [&](Pen &k) { band(k, -1.0f, -.185f, yy, h); });
  }
  for (int q_ : {1, -1}) {
    decal(o.part[q_ > 0 ? VP_DOOR_FR : VP_DOOR_FL], sh.uOf(.40f), .725f, .84f, .30f, CarSigns::copDoor, q_);
    if (hi) decal(o.body, sh.L - (sh.L - sh.uOf(-1.95f)), .74f, .30f, .055f, CarSigns::copRear, q_);
  }
  {
    MB m(&o.part[VP_TRUNK]);
    flag(m, on(sh.L, .855f, .005f), .42f, .075f, CarSigns::copRear);
    MB h(&o.body);
    vec3 p = sh.roof(.82f, 0);
    if (hi) {
      mat4 X = mTrans(p + vec3{0, .005f, 0}) * mQuat(qmul(qbasis({0, 0, 1}, {1, .02f, 0}), qaxis({1, 0, 0}, 0)));
      flag(h, X, .52f, .22f, CarSigns::copRoof);
    }
  }
  {
    MB m(&o.body);
    vec3 p = sh.roof(.34f, 0) + vec3{0, .055f, 0};
    m.st = trim;
    for (float z : {-.42f, .42f}) m.box(p + vec3{0, -.045f, z}, {.05f, .035f, .03f});
    m.st = S(0x1c1e22, M_PLAIN, .4f);
    m.roundBox(p + vec3{0, .0f, 0}, {.115f, .022f, .56f}, .015f);
    for (float q_ : {-1.f, 1.f}) {
      m.st = S(q_ < 0 ? 0xb0141c : 0x1838b0, M_PLAIN, .08f);
      m.roundBox(p + vec3{0, .062f, q_ * .335f}, {.105f, .045f, .225f}, .02f);
      MB l(&o.lit[q_ < 0 ? LT_RED : LT_BLUE]);
      l.st = S(q_ < 0 ? 0xff1c14 : 0x2850ff, M_GLOW, .4f, .55f);
      l.roundBox(p + vec3{0, .062f, q_ * .335f}, {.108f, .048f, .228f}, .02f);
    }
    m.st = S(0xd8dce0, M_PLAIN, .1f);
    m.roundBox(p + vec3{0, .058f, 0}, {.10f, .038f, .10f}, .015f);
  }
  if (!hi) {
    MB m(&o.part[VP_BUMP_F]);
    m.st = S(0x101113, M_PLAIN, .5f);
    for (float z : {-.30f, .30f}) m.box({2.70f, .50f, z}, {.022f, .24f, .035f});
  }
  if (hi) {
    Pen k(&o.part[VP_BUMP_F]);
    k.m.st = S(0x101113, M_PLAIN, .5f);
    for (float z : {-.30f, .30f}) {
      k.m.roundBox({2.70f, .50f, z}, {.022f, .24f, .035f}, .012f);
      k.m.st = rubber;
      k.m.roundBox({2.724f, .52f, z}, {.012f, .19f, .025f}, .008f);
      k.m.st = S(0x101113, M_PLAIN, .5f);
    }
    k.m.tube({{2.70f, .66f, -.30f}, {2.70f, .66f, .30f}}, .022f, 8);
    k.m.tube({{2.70f, .40f, -.30f}, {2.70f, .40f, .30f}}, .022f, 8);
    Pen d(&o.body);
    d.m.st = chrome;
    vec3 p = sh.G(.035f, .30f) * vec3{1, 1, -1} + vec3{.03f, .02f, -.03f};
    d.m.cyl(p, p + vec3{0, .03f, -.09f}, .012f, .012f, 8);
    d.turn(p + vec3{-.03f, .06f, -.12f}, {1, 0, 0}, {{.02f, 0}, {.05f, .03f}, {.062f, .075f}, {.066f, .08f}, {.055f, .082f}, {.001f, .06f}}, 16);
  }
}

void CarBuild::limo() {
  seatF = S(0x4a4038, M_PLAIN, .5f);
  inner = S(0x5a4c40, M_CLOTH, .85f);
  bigSedan(paint, trim, false);
  const Edge a = line(2.475f, 2.485f), b = line(1.30f, 1.28f), c = line(-1.46f, -1.48f), d = line(-2.315f, -2.52f, .3f, .95f, .02f);
  side4(a, b, c, d, 3.65f, -3.71f, paint);
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.grid(
        cuts(-1.455f, 1.285f, step), rows(),
        [&](float x, float v) {
          float u = sh.uOf(x);
          return sh.tub(u, row(u, sh.d.yb, v));
        },
        3 | 8);
  });
  Finish keep = pane;
  if (hi) pane = S(0x141618, M_PANE, .06f, 0, .62f);
  glasshouse({{{0, .055f, 0}, {2, 1.325f, 1.225f}, 0},
              {{2, 1.20f, 1.13f}, {2, .02f, .01f}, -1},
              {{2, -.05f, -.06f}, {2, -1.42f, -1.40f}, -1},
              {{2, -1.52f, -1.50f}, {1, .30f, 0}, 1}},
             .865f, .925f, chrome, trim);
  pane = keep;
  seats({s.seat, {-2.16f, .60f, 0}}, .62f);
  shelf(-2.46f, .925f, .80f);
  cockpit(2.54f, -2.48f, .985f, .84f, inner);
  underside(.20f, 3.8f, -3.85f, .80f);
  exhaust(-4.01f, .23f, .42f, .032f, .22f, true);
  engineBay(2.60f, 3.76f, .72f, .34f, .86f, 8, 0x8a8c90);
  boot(-3.80f, -3.10f, .70f, .42f, .93f);
  plates(.425f, .735f, VP_TRUNK, .026f);
  mirrors(2.32f, 1.02f, paint);
  moulding(o.body, -1.44f, 1.27f, .47f, .03f, .012f, chrome);
  doorStrips(.47f, .03f, 2.475f, 1.30f, -1.46f, -2.31f, chrome);
  if (!hi) return;
  for (float x : {-.4f, .3f}) bench(o.body, {x, .56f, x < 0 ? .52f : -.52f}, .24f, seatF);
  MB m(&o.body);
  m.st = S(0x3a2416, M_WOOD, .4f);
  m.roundBox({.10f, .52f, .62f}, {.62f, .20f, .13f}, .03f);
  m.st = S(0x9ac0ff, M_GLOW, .4f, .02f);
  m.box({.10f, .735f, .55f}, {.60f, .006f, .006f});
  m.st = trim;
  m.bbox({1.05f, .27f, -.80f}, {1.10f, 1.02f, .80f});
  m.st = S(0x23262c, M_METAL, .1f, 0, .6f);
  for (float z = -.42f; z < .5f; z += .28f) m.cyl({-4.07f, .30f, z}, {-4.06f, .30f, z}, .001f, .001f, 3);
  {
    mat4 X = mTrans({-3.40f, 1.075f, 0});
    m.X = X;
    m.st = rubber;
    m.tube({{.14f, 0, 0}, {-.02f, .13f, 0}, {-.12f, .15f, 0}, {-.10f, .02f, 0}}, .006f, 6);
    m.X = mat4();
  }
}

void CarBuild::sedan() {
  const CarDef &c = sh.d;
  seatF = S(0x7a7062, M_CLOTH, .85f);
  inner = S(0x8a8070, M_CLOTH, .9f);
  handleF = S(0xffffff, M_CARPAINT, .32f);
  setHelm();
  hood(2.40f, 1.24f, c.bowF * .8f);
  trunk(-2.40f, -2.02f, c.bowR * .9f, .46f, c.yR + .012f);
  float w0 = .578f, w1 = .652f, l0 = .36f, l1 = sh.uOf(2.30f);
  fascia(o.body, false, 0, sh.uOf(2.22f), c.yF + .006f, {{0, .25f, w0 + .004f, w1 - .004f}, {l0, l1, w0, w1}}, paint);
  grille(0, .25f, w0 + .004f, w1 - .004f, 0, 3, S(0x4a4d50, M_PLAIN, .4f));
  surround(o.body, false, 0, .25f, w0 + .004f, w1 - .004f, .010f, chrome);
  headlamp(l0, l1, w0, w1, .085f, {{.45f, .615f, .040f}, {.57f, .615f, .040f}}, sh.uOf(2.44f), l1);
  float r0 = .42f, r1 = sh.L - sh.uOf(-2.34f), v0 = .655f, v1 = sh.sh(sh.L) - .075f, a = lerp(r0, r1, .42f);
  fascia(o.body, true, .40f, sh.L - sh.uOf(-2.26f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillamp(r0, a, v0, lerp(v0, v1, .42f), 2, 0);
  taillamp(r0, a, lerp(v0, v1, .44f), v1, 0, 40);
  taillamp(a + .004f, r1, v0, v1, 0, 40);
  taillamp(a + .014f, r1 - .012f, v0 + .008f, lerp(v0, v1, .30f), 1, 0);
  bumper(false, .255f, c.yF, .56f, .275f, .36f, paint);
  bumper(true, .27f, c.yR, 0, 0, 0, paint);
  chin(false, .185f, .259f, trim);
  chin(true, .205f, .274f, trim);
  bumperStrip(false, .462f, .034f, .008f, paint);
  bumperStrip(true, .478f, .034f, .008f, paint);
  side4(line(1.03f, 1.045f), line(-.12f, -.15f), line(-.13f, -.16f), line(-.985f, -1.19f, .3f, .95f, .03f), 2.22f, -2.26f, paint);
  glasshouse({{{0, .055f, 0}, {2, -.105f, -.175f}, 0}, {{2, -.195f, -.245f}, {1, .34f, 0}, 1}}, .865f, .925f, trim, trim);
  seats({s.seat, {-.82f, .60f, 0}}, .62f);
  shelf(-1.14f, .955f, .80f);
  cockpit(1.12f, -1.16f, .965f, .84f, inner);
  underside(.20f, 2.4f, -2.45f, .80f);
  exhaust(-2.60f, .23f, .42f, .030f);
  engineBay(1.16f, 2.32f, .72f, .34f, .82f, 6, 0x8a8c90);
  boot(-2.40f, -1.80f, .70f, .42f, .95f);
  plates(.44f, .765f, VP_TRUNK);
  mirrors(.90f, 1.005f, paint);
  doorStrips(.49f, .05f, 1.03f, -.12f, -.13f, -.985f, paint);
  moulding(o.body, 1.06f, 1.15f, .49f, .05f, .014f, paint);
  antenna({-2.0f, 1.02f, .62f}, .6f, {-.3f, 1, 0});
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L - .30f, .87f, .006f), .24f, .050f, CarSigns::badge[1]);
  }
}

void CarBuild::compact() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x3a4450, M_CLOTH, .85f);
  inner = S(0x5a5f66, M_CLOTH, .9f);
  setHelm(.44f, .30f);
  hood(1.74f, 1.03f, c.bowF * .8f);
  float w0 = .548f, w1 = .655f, l0 = .33f, l1 = sh.uOf(1.64f);
  fascia(o.body, false, 0, sh.uOf(1.57f), c.yF + .006f, {{0, .24f, w0 + .035f, w1 - .02f}, {l0, l1, w0, w1}}, paint);
  grille(0, .24f, w0 + .035f, w1 - .02f, 0, 2, trim);
  headlamp(l0, l1, w0, w1, .08f, {{.44f, .60f, .050f}}, sh.uOf(1.765f), l1);
  float r1 = sh.L - sh.uOf(-1.66f), r0 = .50f, v0 = .60f, v1 = sh.sh(sh.L) - .05f;
  fascia(o.body, true, .485f, sh.L - sh.uOf(-1.58f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillamp(r0, r1, lerp(v0, v1, .60f), v1, 0, 40);
  taillamp(r0, r1, lerp(v0, v1, .34f), lerp(v0, v1, .58f), 1, 40);
  taillamp(r0, lerp(r0, r1, .5f), v0, lerp(v0, v1, .32f), 2, 0);
  taillamp(lerp(r0, r1, .5f), r1, v0, lerp(v0, v1, .32f), 0, 0);
  Finish b = S(0x2a2c2f, M_PLAIN, .7f);
  bumper(false, .225f, c.yF, .50f, .25f, .33f, b);
  bumper(true, .235f, c.yR, 0, 0, 0, b);
  chin(false, .165f, .229f, trim);
  chin(true, .18f, .239f, trim);
  bumperStrip(false, .445f, .030f, .008f, b);
  bumperStrip(true, .465f, .030f, .008f, b);
  const Edge a = line(.865f, .875f), d = line(-.40f, -.42f);
  wing(o.body, .87f, 1.57f, a, false);
  wing(o.body, -1.58f, -.415f, d, true);
  arches(paint);
  door(0, d, a, inner, -.24f, .775f);
  o.pivot[VP_DOOR_FL] = {.87f, .6f, -.80f};
  o.pivot[VP_DOOR_FR] = {.87f, .6f, .80f};
  glasshouse({{{0, .05f, 0}, {2, -.38f, -.43f}, 0}, {{2, -.455f, -.49f}, {1, .17f, 0}, -1}}, .865f, .925f, trim, trim, false);
  tailgate(.485f, c.yR + .012f);
  seats({s.seat, {-.78f, .58f, 0}}, .54f);
  if (hi) {
    MB m(&o.body);
    m.st = S(0x26282c, M_CLOTH, .95f);
    m.bbox({-1.70f, .82f, -.68f}, {-1.08f, .835f, .68f});
    m.bbox({-1.12f, .25f, -.68f}, {-1.08f, .82f, .68f});
  }
  cockpit(.96f, -1.12f, .955f, .73f, inner, .24f);
  underside(.18f, 1.75f, -1.75f, .68f);
  exhaust(-1.92f, .21f, .40f, .024f);
  engineBay(.98f, 1.66f, .60f, .32f, .80f, 4, 0x2a2c2e);
  plates(.425f, .70f, VP_TRUNK);
  mirrors(.74f, .985f, trim, {.05f, .055f, .085f});
  doorStrips(.47f, .04f, .865f, -.40f, 0, 0, trim);
  moulding(o.body, -.84f, -.43f, .47f, .04f, .014f, trim);
  antenna(sh.roof(.10f, 0), .45f, {-1.2f, 1, 0});
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L - .30f, .86f, .006f), .20f, .042f, CarSigns::badge[2]);
    Pen k(&o.part[VP_TRUNK]);
    vec3 p = sh.screen(true, .05f, .02f), q_ = sh.screen(true, .55f, .14f);
    k.m.st = rubber;
    k.bar(p + vec3{-.02f, .01f, 0}, q_ + vec3{-.018f, .01f, 0}, .005f, .006f);
  }
}

void CarBuild::sport() {
  const CarDef &c = sh.d;
  seatF = S(0xa8875c, M_PLAIN, .5f);
  inner = S(0x3a3430, M_PLAIN, .6f);
  handleF = S(0x101113, M_PLAIN, .4f);
  setHelm(.50f, .27f);
  o.helmTilt = .36f;
  o.helmR = .172f;
  hood(1.86f, 1.165f, c.bowF * .9f);
  float w0 = .372f, w1 = .432f, l0 = .50f, l1 = sh.uOf(1.72f);
  fascia(o.body, false, 0, sh.uOf(1.60f), c.yF + .005f, {{l0, l1, w0, w1}}, paint);
  headlamp(l0, l1, w0, w1, .07f, {{.58f, .402f, .026f}, {.67f, .404f, .026f}, {.76f, .406f, .024f}}, sh.uOf(1.80f), l1, S(0x1a1c1f, M_PLAIN, .3f));
  bumper(false, .125f, c.yF, .62f, .165f, .285f, paint, .008f);
  if (hi)
    both(o.part[VP_BUMP_F], [&](Pen &k) {
      k.m.st = S(0x101113, M_PLAIN, .45f);
      k.grid(cuts(0, sh.uOf(1.80f), step), {0, 1, 2}, [&](float t, float v) {
        vec3 p = F(t, .13f, -.012f), n_ = F(t, .13f, -.05f) - p;
        return v < 1 ? p + n_ * v + vec3{0, -.012f, 0} : p + n_ * (2 - v) + vec3{0, -.022f, 0};
      });
    });
  const Edge a = line(.90f, .985f), d = line(-.52f, -.50f);
  wing(o.body, .96f, 1.60f, a, false);
  wing(o.body, -1.75f, -.505f, d, true);
  arches(S(0x141517, M_PLAIN, .5f));
  door(0, d, a, inner, -.36f, .625f);
  o.pivot[VP_DOOR_FL] = {.95f, .5f, -.87f};
  o.pivot[VP_DOOR_FR] = {.95f, .5f, .87f};
  glasshouse({{{0, .05f, 0}, {2, -.44f, -.40f}, 0}}, .84f, .90f, trim, trim);
  trunk(-1.92f, -1.62f, c.bowR * .9f, 0, 0);
  // black tail panel with round lamps, spoiler on posts, diffuser and four pipes
  fascia(o.body, true, 0, sh.L - sh.uOf(-1.75f), c.yR + .005f, {}, paint);
  both(o.body, [&](Pen &k) {
    k.m.st = S(0x0c0d0f, M_PLAIN, .3f);
    k.grid(cuts(0, .80f, step), {.575f, .735f}, [&](float t, float w) { return B(t, w, -.003f); });
  });
  for (float t : {.46f, .66f}) roundTail(t, .655f, .066f, t < .5f);
  o.tail = B(.6f, .655f);
  bumper(true, .19f, c.yR, .56f, .22f, .36f, paint, .008f);
  if (hi)
    both(o.part[VP_BUMP_R], [&](Pen &k) {
      k.m.st = trim;
      for (float t : {.12f, .30f, .48f}) k.m.bbox({-2.20f, .20f, t - .004f}, {-2.02f, .37f, t + .004f});
    });
  if (hi)
    for (float z : {-.13f, -.045f, .045f, .13f}) exhaust(-2.225f, .30f, z, .036f, .16f);
  {
    Pen k(&o.part[VP_TRUNK]);
    k.m.st = paint;
    k.hy = .9f;
    float x = -1.98f, y = 1.045f;
    k.grid(lin(-.86f, .86f, n(12)), {0, 1, 2, 3, 4, 5, 6}, [&](float z, float v) {
      static const vec2 pr[] = {{.17f, -.004f}, {.14f, .022f}, {0, .040f}, {-.17f, .058f}, {-.175f, .040f}, {0, .002f}, {.17f, -.004f}};
      float a_ = clampf(v, 0, 6);
      int i = std::min(5, (int)a_);
      vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (a_ - i);
      return vec3{x + p.x - .06f * (z * z), y + p.y - .02f * z * z, z};
    });
    for (float q_ : {-1.f, 1.f}) {
      k.m.st = paint;
      Ring r[] = {{{x + .05f, y - .20f, q_ * .60f}, {.15f, 0, 0}, {0, 0, .022f}, k.m.st.col, k.m.st.mat, k.m.st.rough},
                  {{x + .02f, y - .08f, q_ * .585f}, {.10f, 0, 0}, {0, 0, .015f}, k.m.st.col, k.m.st.mat, k.m.st.rough},
                  {{x - .01f, y + .025f, q_ * .575f}, {.10f, 0, 0}, {0, 0, .015f}, k.m.st.col, k.m.st.mat, k.m.st.rough}};
      k.m.loft(r, 3, 12, true, .8f);
      k.m.roundBox({x - .055f, y + .008f, q_ * .865f}, {.175f, .048f, .010f}, .008f);
    }
  }
  // louvres over the engine and the big side intakes
  {
    Pen k(&o.body);
    k.m.st = S(0x0d0e10, M_PLAIN, .4f);
    if (hi)
      for (int i = 0; i < 7; i++) {
        float h = .12f + i * .115f;
        k.grid(lin(-.86f, .86f, 6), {0, 1}, [&](float b, float v) {
          vec3 p = sh.screen(true, b, h + v * .085f), q_ = sh.screen(true, b, h + .1f);
          vec3 up = norm(vec3{-(q_.y - p.y), 0, 0} + vec3{0, .9f, 0});
          return p + up * (.012f + (1 - v) * .035f);
        });
      }
  }
  both(o.body, [&](Pen &k) {
    auto P = [&](float x, float w, float dp) {
      vec3 p = sh.side(x, w);
      p.z -= dp;
      return p;
    };
    k.m.st = S(0x0a0b0c, M_PLAIN, .7f);
    k.grid(lin(-.80f, -.555f, 3), lin(0, 1, 3), [&](float x, float v) {
      float t = (x + .80f) / .245f;
      return P(x, lerp(.36f + .06f * (1 - t), .60f - .03f * (1 - t), v), -.004f);
    });
    if (!hi) return;
    k.m.st = paint;
    for (float w : {.42f, .48f, .54f})
      k.grid(lin(-.80f, -.555f, 3), {0, 1}, [&](float x, float v) {
        vec3 p = P(x, w + .012f * v, 0);
        p.z += v > .5f ? .016f : .004f;
        return p;
      });
    k.m.st = trim;
    k.grid(cuts(-1.1f, .86f, .25f), {0, 1, 2}, [&](float x, float v) { return P(x, .285f + .014f * v, v == 1 ? -.009f : -.001f); });
  });
  if (hi)
    for (float z : {s.seat.z, -s.seat.z}) seat(o.body, {s.seat.x, s.seat.y - .10f, z}, .235f, seatF, .42f, .29f);
  if (hi) {
    MB m(&o.body);
    m.st = S(0x1a1a1c, M_CLOTH, .9f);
    m.bbox({-.58f, .2f, -.74f}, {-.53f, .76f, .74f});
    m.bbox({-.60f, .76f, -.50f}, {-.55f, .96f, .50f});
    m.st = S(0x3a3c3e, M_METAL, .4f, 0, .5f);
    m.roundBox({-1.05f, .62f, 0}, {.36f, .16f, .30f}, .04f);
    m.st = S(0xb8201c, M_PLAIN, .35f);
    for (float z : {-.2f, .2f}) m.roundBox({-1.05f, .79f, z}, {.32f, .035f, .07f}, .02f);
  }
  cockpit(1.12f, -.55f, .735f, .74f, inner, .20f);
  underside(.135f, 1.95f, -1.95f, .74f);
  engineBay(1.05f, 1.80f, .52f, .22f, .52f, 0, 0x2a2c2e);
  plates(.31f, .45f, VP_BUMP_R, .016f, .016f);
  mirrors(.74f, .835f, paint, {.055f, .05f, .10f});
  if (hi) {
    MB g(&o.body);
    flag(g, on(sh.L, .765f, .006f), .26f, .055f, CarSigns::badge[3]);
  }
}

void CarBuild::roundTail(float t, float w, float r, bool rev) {
  both(o.body, [&](Pen &k) {
    vec3 p = B(t, w, -.004f);
    if (!hi) {
      k.m.st = S(0x9a1016, M_PLAIN, .12f);
      k.turn(p, {-1, 0, 0}, {{r, 0}, {.001f, .012f}}, 8);
      return;
    }
    k.m.st = S(0x2a2c30, M_METAL, .3f, 0, .7f);
    k.turn(p, {-1, 0, 0}, {{r * 1.14f, -.004f}, {r * 1.12f, .010f}, {r, .010f}, {r, 0}}, 20);
    k.m.st = S(0x9a1016, M_PLAIN, .10f);
    k.turn(p, {-1, 0, 0}, {{r, .003f}, {r * .7f, .014f}, {r * .42f, .018f}}, 20);
    k.m.st = rev ? S(0xc9ced0, M_PLAIN, .10f) : S(0xc46a12, M_PLAIN, .10f);
    k.turn(p, {-1, 0, 0}, {{r * .42f, .018f}, {.001f, .022f}}, 14);
  });
  auto lit = [&](Mesh &a, Mesh &b, unsigned c, float e, float r0, float r1) {
    pair(a, b, [&](Pen &k) {
      k.m.st = S(c, M_GLOW, .5f, e);
      k.turn(B(t, w, -.024f), {-1, 0, 0}, {{r0, 0}, {r1, .004f}}, 16);
    });
  };
  lit(o.lit[LT_TAIL], o.lit[LT_TAIL], 0xa80f12, 0, r * .95f, r * .44f);
  lit(o.lit[LT_BRAKE], o.lit[LT_BRAKE], 0xff2214, .28f, r * .95f, r * .44f);
  if (rev)
    lit(o.lit[LT_REV], o.lit[LT_REV], 0xf4f8ff, .25f, r * .42f, .001f);
  else
    lit(o.lit[LT_IND_L], o.lit[LT_IND_R], 0xff9a1e, .3f, r * .42f, .001f);
}

void CarBuild::muscle() {
  const CarDef &c = sh.d;
  seatF = S(0x17181a, M_PLAIN, .5f);
  inner = S(0x1c1d20, M_PLAIN, .6f);
  handleF = chrome;
  setHelm(.50f, .28f);
  hood(2.36f, .74f, c.bowF * .8f);
  trunk(-2.36f, -2.12f, c.bowR * .5f, .0f, 0);
  float w0 = .575f, w1 = .725f;
  fascia(o.body, false, 0, sh.uOf(2.20f), c.yF + .004f, {{0, .80f, w0, w1}}, paint);
  grille(0, .80f, w0, w1, 0, 9, S(0x2c2e31, M_METAL, .4f, 0, .4f), .07f);
  surround(o.body, false, 0, .80f, w0, w1, .012f, chrome);
  pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
    for (float t : {.52f, .69f}) {
      vec3 p = F(t, .65f, .012f);
      k.m.st = chrome;
      k.turn(p, {1, 0, 0}, {{.078f, -.05f}, {.080f, .012f}, {.070f, .014f}, {.066f, .0f}}, 20);
      k.m.st = S(0xf2f4f6, M_METAL, .14f, 0, .55f);
      if (hi) {
        k.turn(p, {1, 0, 0}, {{.012f, -.06f}, {.045f, -.045f}, {.066f, .0f}}, 16);
        k.m.st = S(0xffffff, M_PLAIN, .1f);
        k.m.ball(p - vec3{.04f, 0, 0}, {.014f, .012f, .012f}, 8, 5);
      } else
        k.turn(p, {1, 0, 0}, {{.066f, 0}, {.001f, .004f}}, 10);
    }
  });
  if (hi)
    pair(o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], [&](Pen &k) {
      k.m.st = S(0xc8d2d6, M_PANE, .05f, 0, .02f);
      for (float t : {.52f, .69f}) k.turn(F(t, .65f, .012f), {1, 0, 0}, {{.066f, .004f}, {.045f, .013f}, {.001f, .018f}}, 16);
    });
  pair(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], [&](Pen &k) {
    k.m.st = S(0xfff0d0, M_GLOW, .5f, .5f);
    for (float t : {.52f, .69f}) k.turn(F(t, .65f, .0f), {1, 0, 0}, {{.062f, .010f}, {.001f, .012f}}, 14);
  });
  o.head = F(.60f, .65f);
  pair(o.lit[LT_IND_L], o.lit[LT_IND_R], [&](Pen &k) {
    k.m.st = S(0xff9a1e, M_GLOW, .5f, .3f);
    k.grid({.50f, .66f}, {.315f, .355f}, [&](float t, float w) { return F(t, w, -.014f); });
  });
  if (hi)
    both(o.body, [&](Pen &k) {
      k.m.st = S(0xb86a18, M_PLAIN, .15f);
      k.grid({.50f, .58f, .66f}, {.315f, .355f}, [&](float t, float w) { return F(t, w, -.008f); });
      k.m.st = S(0xa02a1c, M_PLAIN, .15f);
      k.grid({-2.18f, -2.10f}, {.60f, .635f}, [&](float x, float w) { return sh.side(x, w, .006f); });
    });
  both(o.body, [&](Pen &k) {
    float te = sh.uOf(c.axF + c.ra);
    k.m.st = paint;
    k.grid(cuts(0, te, step), {.20f, .29f, .375f}, [&](float t, float w) { return F(t, w); });
    float tr = sh.L - sh.uOf(c.axR - c.ra);
    k.grid(cuts(0, tr, step), {.22f, .30f, .385f}, [&](float t, float w) { return B(t, w); });
  });
  bumper(false, .37f, c.yF, 0, 0, 0, chrome, .030f);
  bumper(true, .38f, c.yR, 0, 0, 0, chrome, .030f);
  fascia(o.body, true, 0, sh.L - sh.uOf(-2.20f), c.yR + .004f, {{0, .84f, .59f, .77f}}, paint);
  both(o.body, [&](Pen &k) {
    k.m.st = S(0x111214, M_PLAIN, .4f);
    k.grid(cuts(0, .84f, step), {.59f, .77f}, [&](float t, float w) { return B(t, w, .012f); });
  });
  for (int i = 0; i < 3; i++) taillamp(.30f + i * .17f, .455f + i * .17f, .62f, .745f, i == 0 ? 0 : i == 1 ? 0 : 0, 50);
  taillamp(.655f, .78f, .625f, .650f, 1, 0);
  taillamp(.21f, .275f, .64f, .72f, 2, 0);
  surround(o.body, true, 0, .84f, .59f, .77f, .010f, chrome);
  const Edge a = line(.60f, .605f), d = line(-.70f, -.74f);
  wing(o.body, .60f, 2.20f, a, false);
  wing(o.body, -2.20f, -.735f, d, true);
  arches(paint);
  door(0, d, a, inner, -.55f, .735f);
  o.pivot[VP_DOOR_FL] = {.60f, .55f, -.90f};
  o.pivot[VP_DOOR_FR] = {.60f, .55f, .90f};
  glasshouse({{{0, .045f, 0}, {2, -.71f, -.68f}, 0}, {{2, -.75f, -.71f}, {2, -1.40f, -.90f}, -1}}, .87f, .92f, chrome, trim);
  {
    Pen k(&o.part[VP_HOOD]);
    k.m.st = paint;
    k.hy = .8f;
    k.grid(lin(1.05f, 1.72f, n(7)), lin(-1, 1, n(12)), [&](float x, float b) {
      vec3 p = sh.top(x, b * .24f);
      p.y += scoopY(x, p.z) + .001f;
      return p;
    });
    k.m.st = dark;
    k.grid(lin(-1, 1, n(8)), {0, 1}, [&](float b, float v) {
      float z = b * .24f;
      vec3 p = sh.top(1.715f, z);
      p.y += v * .072f * powf(std::max(0.f, 1 - powf(fabsf(b), 4)), .5f);
      return p;
    });
  }
  {
    Pen k(&o.part[VP_TRUNK]);
    k.m.st = paint;
    k.hy = .85f;
    k.grid(lin(-.86f, .86f, n(12)), {0, 1, 2, 3}, [&](float z, float v) {
      static const vec2 pr[] = {{.12f, .001f}, {.02f, .035f}, {-.05f, .060f}, {-.055f, .0f}};
      int i = std::min(2, (int)v);
      vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (v - i);
      vec3 q_ = sh.top(-2.33f + .02f * z * z + std::max(-.02f, p.x), z);
      return vec3{-2.33f + p.x + .10f * powf(fabsf(z), 3), q_.y + p.y, z};
    });
  }
  seats({s.seat, {-.95f, .54f, 0}}, .56f);
  shelf(-1.22f, .86f, .74f);
  cockpit(.66f, -1.24f, .895f, .80f, inner, .25f);
  underside(.195f, 2.2f, -2.25f, .78f);
  exhaust(-2.45f, .245f, .46f, .034f, .3f, true);
  engineBay(.72f, 2.22f, .70f, .32f, .80f, 8, 0xe06a1a);
  boot(-2.30f, -2.05f, .68f, .40f, .86f);
  plates(.455f, .465f, VP_BUMP_R, .036f, .036f);
  mirrors(.42f, .945f, chrome, {.045f, .045f, .07f});
  if (hi) {
    MB g(&o.body);
    flag(g, on(sh.L, .815f, .006f), .24f, .05f, CarSigns::badge[4]);
  }
}

void CarBuild::suv() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x8a7a62, M_PLAIN, .55f);
  inner = S(0x7a6e5e, M_PLAIN, .7f);
  setHelm(.46f, .32f);
  hood(2.36f, 1.17f, c.bowF * .8f);
  Finish clad = S(0x4a4d50, M_PLAIN, .6f);
  float w0 = .735f, w1 = .915f, l0 = .54f, l1 = sh.uOf(2.24f);
  fascia(o.body, false, 0, sh.uOf(2.16f), c.yF + .006f, {{0, .50f, w0, w1 + .01f}, {l0, l1, w0 + .02f, w1}}, paint);
  grille(0, .50f, w0, w1 + .01f, 0, 4, chrome, .07f);
  surround(o.body, false, 0, .50f, w0, w1 + .01f, .022f, chrome, .012f);
  headlamp(l0, l1, w0 + .02f, w1, .09f, {{.65f, .835f, .066f}}, sh.uOf(2.40f), l1);
  float r0 = .80f, r1 = sh.L - sh.uOf(-2.27f), v0 = .74f, v1 = 1.07f;
  fascia(o.body, true, .785f, sh.L - sh.uOf(-2.18f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillamp(r0, r1, .86f, v1, 0, 40);
  taillamp(r0, r1, .80f, .855f, 1, 0);
  taillamp(r0, r1, v0, .795f, 2, 0);
  bumper(false, .38f, c.yF, .55f, .45f, .55f, clad, .014f);
  bumper(true, .40f, c.yR, 0, 0, 0, clad, .014f);
  side4(line(.985f, .995f), line(-.07f, -.08f), line(-.08f, -.09f), line(-.985f, -1.10f, .5f, 1.1f, .01f), 2.16f, -2.18f, clad);
  glasshouse({{{0, .06f, 0}, {2, -.035f, -.095f}, 0}, {{2, -.125f, -.165f}, {2, -1.06f, -1.02f}, 1}, {{2, -1.16f, -1.12f}, {1, .13f, 0}, -1}}, .86f, .92f, trim,
             trim, false);
  tailgate(.785f, c.yR + .012f, .08f);
  seats({s.seat, {-.72f, .90f, 0}, {-1.62f, .92f, 0}}, .64f);
  cockpit(1.08f, -2.30f, 1.17f, .88f, inner, .48f);
  underside(.36f, 2.25f, -2.3f, .84f);
  exhaust(-2.40f, .40f, .55f, .034f);
  engineBay(1.12f, 2.28f, .74f, .48f, 1.08f, 8, 0x3a3c40);
  plates(.585f, .585f, VP_BUMP_R, .022f, .022f);
  mirrors(.80f, 1.24f, trim, {.06f, .085f, .11f});
  doorStrips(.62f, .10f, .985f, -.07f, -.08f, -.985f, clad);
  moulding(o.body, -2.17f, -1.98f, .62f, .10f, .014f, clad);
  antenna({1.30f, 1.13f, .86f}, .70f, {-.3f, 1, 0});
  if (!hi) {
    MB m(&o.body);
    m.st = trim;
    for (float q_ : {-1.f, 1.f}) {
      vec3 a = sh.roof(.12f, q_ * .86f), b = sh.roof(.9f, q_ * .86f);
      m.box((a + b) * .5f + vec3{0, .05f, 0}, {(a.x - b.x) * .5f, .015f, .015f});
    }
    return;
  }
  Pen k(&o.body);
  k.m.st = trim;
  for (float q_ : {-1.f, 1.f}) {
    std::vector<vec3> r;
    for (int i = 0; i <= 6; i++) {
      vec3 p = sh.roof(.10f + i * .135f, q_ * .86f);
      p.y += i == 0 || i == 6 ? .0f : .055f;
      r.push_back(p);
    }
    k.m.tube(r, .014f, 6);
  }
  for (float a : {.35f, .68f}) {
    vec3 p = sh.roof(a, .86f), m_ = sh.roof(a, 0);
    k.bar({p.x, m_.y + .035f, -p.z}, {p.x, m_.y + .035f, p.z}, .025f, .010f, {0, 1, 0});
  }
  MB g(&o.part[VP_TRUNK]);
  flag(g, on(sh.L - .45f, .94f, .006f), .36f, .075f, CarSigns::badge[5]);
  MB st(&o.body);
  st.st = S(0x1a1c1e, M_PLAIN, .7f);
  for (float q_ : {-1.f, 1.f}) st.roundBox({.0f, .38f, q_ * 1.0f}, {.92f, .018f, .06f}, .012f);
}

void CarBuild::van() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x4a4e54, M_PLAIN, .6f);
  inner = S(0x5a5c5e, M_PLAIN, .8f);
  setHelm(.44f, .34f);
  o.helmTilt = .75f;
  hood(2.48f, 2.12f, c.bowF * .8f);
  Finish bump = S(0x2a2c2f, M_PLAIN, .65f);
  float w0 = .66f, w1 = .82f, l0 = .56f, l1 = sh.uOf(2.40f);
  fascia(o.body, false, 0, sh.uOf(2.26f), c.yF + .006f, {{0, .53f, w0, w1}, {l0, l1, w0, w1}}, paint);
  grille(0, .53f, w0, w1, 1, 12, S(0x3a3c3f, M_PLAIN, .5f));
  headlamp(l0, l1, w0, w1, .08f, {{.66f, .74f, .062f}}, sh.uOf(2.53f), l1);
  bumper(false, .36f, c.yF, .50f, .42f, .50f, bump, .02f);
  bumper(true, .38f, c.yR, 0, 0, 0, bump, .03f);
  const Edge a = [](float w) { return 1.27f + .45f * smooth(.45f, 1.0f, w); }, b = line(.40f, .38f);
  wing(o.body, a(.9f), 2.26f, [=](float w) { return a(w); }, false);
  arches(paint);
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.grid(
        cols(-2.55f, .38f), rows(),
        [&](float x, float v) {
          float u = sh.uOf(x);
          return sh.tub(u, row(u, low(x), v));
        },
        2 | 8);
  });
  door(0, b, a, inner, .56f, 1.02f);
  o.pivot[VP_DOOR_FL] = {1.60f, .8f, -.95f};
  o.pivot[VP_DOOR_FR] = {1.60f, .8f, .95f};
  glasshouse({{{0, .06f, 0}, {2, 1.76f, 1.33f}, -1}, {{2, 1.70f, 1.27f}, {2, .46f, .44f}, 0}}, .80f, .86f, trim, trim, false);
  // rear doors: two leaves with a window each
  {
    fascia(o.body, true, .92f, sh.L - sh.uOf(-2.55f), c.yR + .006f, {{.925f, 1.02f, .66f, 1.06f}}, paint);
    taillamp(.925f, 1.02f, .82f, 1.06f, 0, 30);
    taillamp(.925f, 1.02f, .74f, .815f, 1, 0);
    taillamp(.925f, 1.02f, .66f, .735f, 2, 0);
    Mesh &d = o.part[VP_TRUNK];
    Cuts U = cuts(-1, 1, hi ? .16f : .5f, {-.86f, -.10f, .10f, .86f}), V = cuts(0, 1, hi ? .2f : .4f, {.18f, .80f});
    auto hole = [&](int i, int j) {
      float b_ = fabsf(U[i] + U[i + 1]) * .5f, h = (V[j] + V[j + 1]) * .5f;
      return b_ > .10f && b_ < .86f && h > .18f && h < .80f;
    };
    Pen k(&d);
    k.m.st = paint;
    auto P = [&](float b_, float h) { return sh.screen(true, b_, h); };
    k.grid(U, V, P, 0, hole);
    Pen g(&o.pane[VP_GLASS_R]);
    g.m.st = pane;
    g.grid(
        U, V,
        [&](float b_, float h) {
          vec3 p = P(b_, h);
          p.x += .012f;
          return p;
        },
        0, [&](int i, int j) { return !hole(i, j); });
    both(d, [&](Pen &h) {
      h.m.st = paint;
      h.grid(
          cuts(0, .92f, step), hi ? Cuts{0, .3f, .6f, .85f, .95f, 1.1f} : Cuts{0, .9f, 1.1f},
          [&](float t, float v) {
            float u = sh.L - t, y1 = sh.sh(u) - c.rs, a_ = PI / 2 * c.rs;
            return sh.tub(u, v < .85f ? lerp(c.yR + .012f, y1, v / .85f) : y1 + (v - .85f) / .25f * (a_ + sh.over(u)));
          },
          2 | 4);
      if (hi) {
        h.m.st = trim;
        h.m.box({-2.692f, .95f, .06f}, {.012f, .05f, .012f});
        h.m.st = S(0x060606, M_PLAIN, .9f);
        h.m.box({-2.686f, 1.35f, 0}, {.004f, .72f, .0035f});
        h.m.st = rubber;
        for (float y : {.80f, 1.10f}) {
          vec3 q_ = B(.925f, y);
          h.m.box(q_ + vec3{-.004f, 0, 0}, {.012f, .035f, .014f});
        }
        vec3 hp = P(.95f, .62f);
        h.m.box(hp - vec3{.004f, 0, 0}, {.012f, .035f, .014f});
      }
    });
    o.pivot[VP_TRUNK] = {-2.66f, 1.2f, -.93f};
  }
  seats({s.seat}, 0);
  cockpit(2.06f, -2.6f, 1.25f, .84f, inner, .48f, false);
  underside(.32f, 2.45f, -2.5f, .82f);
  exhaust(-2.60f, .36f, .5f, .032f);
  engineBay(1.95f, 2.52f, .66f, .45f, 1.0f, 0, 0x2a2c2e);
  plates(.50f, .72f, VP_TRUNK, .028f);
  mirrors(1.42f, 1.36f, trim, {.05f, .13f, .10f}, true);
  if (!hi) return;
  MB m(&o.body);
  m.st = S(0x8a8d90, M_PLAIN, .8f);
  for (float q_ : {-1.f, 1.f}) {
    for (float y : {.9f, 1.3f, 1.65f}) m.bbox({-2.3f, y, q_ * .72f - .16f}, {-.2f, y + .02f, q_ * .72f + .16f});
  }
  for (int i = 0; i < 9; i++) {
    m.st = S(i % 3 == 0 ? 0xa8834e : i % 3 == 1 ? 0x8a6a3c : 0x3a5a7a, M_CLOTH, .9f);
    m.roundBox({-2.1f + i * .21f, 1.0f + (i % 2) * .4f, i % 2 ? .72f : -.72f}, {.09f, .08f, .12f}, .01f);
  }
  m.st = S(0x6a6c6e, M_METAL, .5f, 0, .5f);
  for (float z = -.75f; z < .8f; z += .15f) m.cyl({.33f, .5f, z}, {.33f, 1.95f, z}, .008f, .008f, 5, false);
  both(o.body, [&](Pen &k) {
    k.in = true;
    k.m.st = S(0x8a8d90, M_PLAIN, .8f);
    k.grid(cuts(-2.6f, .30f, .4f), lin(0, 1, 5), [&](float x, float h) {
      vec3 p = sh.G(clampf(sh.sX(x, x, h), 0, .97f), h * .97f);
      p.z -= .05f;
      return p;
    });
    k.m.bbox({-2.55f, .45f, .56f}, {.30f, 1.0f, .58f});
    k.m.bbox({-2.55f, .98f, .56f}, {.30f, 1.0f, .94f});
    k.in = false;
    k.m.st = S(0x08080a, M_PLAIN, .9f);
    auto ln = [&](float x) {
      k.grid({x - .0035f, x + .0035f}, lin(c.yb, 1.14f, 5), [&](float xx, float w) { return sh.side(xx, w, .0015f); });
      k.grid({x - .0035f, x + .0035f}, lin(0, .88f, 5), [&](float xx, float h) {
        float st_ = sh.sX(xx, xx, h);
        vec3 p = sh.G(st_, h);
        p.z += .0015f;
        return p;
      });
    };
    ln(.30f);
    ln(-.92f);
    k.m.st = S(0x2a2c2f, M_PLAIN, .6f);
    strip(k, -2.5f, .28f, 1.115f, .025f, .010f, S(0x2a2c2f, M_PLAIN, .6f));
    k.m.st = trim;
    k.m.roundBox({-.78f, 1.02f, .985f}, {.07f, .016f, .012f}, .008f);
  });
}

void CarBuild::truck() {
  const CarDef &c = sh.d;
  hasLid[0] = hasLid[1] = false;
  seatF = S(0x3a3c40, M_PLAIN, .6f);
  inner = S(0x6a6c6e, M_PLAIN, .8f);
  setHelm(.50f, .38f);
  o.helmTilt = 1.05f;
  o.helmR = .225f;
  Finish steel = S(0x1a1b1d, M_PLAIN, .8f), white = S(0xf6f4ee, M_CARPAINT, .5f);
  float w0 = .86f, w1 = 1.04f;
  fascia(o.body, false, 0, sh.uOf(3.05f), c.yF + .006f, {{0, .50f, 1.10f, 1.24f}, {.56f, sh.uOf(3.50f), w0, w1}}, paint);
  grille(0, .50f, 1.10f, 1.24f, 0, 4, trim);
  headlamp(.56f, sh.uOf(3.50f), w0, w1, .09f, {{.70f, .95f, .070f}}, sh.uOf(3.62f), sh.uOf(3.50f));
  bumper(false, .48f, c.yF, .55f, .58f, .68f, S(0xe4e2da, M_PLAIN, .5f), .02f);
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.hy = 0;
    k.grid(lin(0, 1, n(8)), {0, 1}, [&](float b, float v) {
      float t = b * sh.uOf(3.45f);
      vec2 r = sh.lip(t, sh.over(t));
      vec3 p{r.x, sh.sh(t), r.y}, q_ = sh.screen(false, clampf(r.y / sh.G(0, 0).z, 0, 1), 0);
      return lerp(p, q_, v);
    });
  });
  const Edge a = line(3.04f, 3.06f, .8f, 1.5f), b = line(1.52f, 1.52f);
  door(0, b, a, inner, 1.70f, 1.30f);
  o.pivot[VP_DOOR_FL] = {3.04f, 1.4f, -1.0f};
  o.pivot[VP_DOOR_FR] = {3.04f, 1.4f, 1.0f};
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    for (int e = 0; e < 2; e++)
      k.grid(
          e ? cuts(3.054f, 3.10f, .1f) : cuts(1.36f, 1.513f, .1f), rows(),
          [&](float x, float v) {
            float u = sh.uOf(x);
            return sh.tub(u, row(u, c.yb, v));
          },
          e ? 1 : 2);
    k.grid(cuts(0, .84f, .3f), {.62f, 1.0f, 1.48f}, [&](float t, float w) { return B(t, w); });
    k.grid(cuts(1.0f, .80f, .1f), {.80f, 1.1f, 1.48f}, [&](float t, float w) { return B(t, w); });
    k.m.st = steel;
    k.grid(cuts(c.axF + c.ra, 3.30f, .15f), {c.y0, c.yb}, [&](float x, float w) { return sh.side(x, w); });
    k.grid(cuts(1.36f, c.axF - c.ra, .15f), {c.y0, c.yb}, [&](float x, float w) { return sh.side(x, w); });
  });
  lipAndWell(o.body, false);
  glasshouse({{{0, .07f, 0}, {2, 1.56f, 1.56f}, 0}}, .84f, .90f, trim, trim, false);
  wipers(3.6f, .62f, 1.52f);
  {
    Pen k(&o.body);
    k.m.st = paint;
    Cuts U = cuts(-1, 1, hi ? .25f : 1, {-.55f, .55f}), V{0, .30f, .78f, 1};
    auto hole = [&](int i, int j) { return fabsf(U[i] + U[i + 1]) * .5f < .55f && j == 1; };
    k.grid(U, V, [&](float b_, float h) { return sh.screen(true, b_, h); }, 0, hole);
    Pen g(&o.pane[VP_GLASS_R]);
    g.m.st = pane;
    g.grid(U, V, [&](float b_, float h) { return sh.screen(true, b_, h); }, 0, [&](int i, int j) { return !hole(i, j); });
  }
  seats({s.seat}, 0);
  cockpit(3.44f, 1.36f, 1.60f, .92f, inner, .80f, false);
  mirrors(2.92f, 1.86f, trim, {.05f, .20f, .10f}, true);
  // chassis
  MB m(&o.body);
  m.st = steel;
  for (float z : {-.42f, .42f}) m.bbox({-3.68f, .70f, z - .045f}, {3.5f, .90f, z + .045f});
  for (float x : {-3.2f, -2.2f, -1.0f, .2f, 1.2f}) m.bbox({x - .05f, .74f, -.42f}, {x + .05f, .86f, .42f});
  if (hi) {
    m.cyl({s.axR, .44f, -.9f}, {s.axR, .44f, .9f}, .08f, .08f, 8);
    m.ball({s.axR, .44f, 0}, {.22f, .20f, .22f}, 10, 6);
    m.cyl({s.axF, .44f, -.9f}, {s.axF, .44f, .9f}, .06f, .06f, 8);
    m.cyl({s.axR, .5f, 0}, {1.9f, .66f, 0}, .05f, .05f, 8);
    m.st = S(0x2a2c2e, M_PLAIN, .6f);
    m.roundBox({2.6f, .72f, 0}, {.6f, .22f, .34f}, .05f);
    m.st = S(0xa8acb0, M_METAL, .3f, 0, .8f);
    m.cyl({.2f, .66f, -.82f}, {1.05f, .66f, -.82f}, .24f, .24f, 18);
    m.st = steel;
    m.roundBox({.55f, .66f, .82f}, {.35f, .2f, .2f}, .03f);
    for (float z : {-.95f, .95f}) {
      m.box({-3.02f, .55f, z}, {.008f, .32f, .22f});
      m.bbox({s.axR - .62f, .98f, z - .24f}, {s.axR + .62f, 1.0f, z + .24f});
    }
    m.cyl({1.25f, .55f, -.5f}, {1.25f, .55f, -1.0f}, .045f, .045f, 8);
  }
  // the box: panels, corner posts, roll-up door, lights
  const float x0 = -3.72f, x1 = 1.12f, y0 = 1.02f, y1 = 3.16f, z1 = 1.13f;
  m.st = white;
  for (float q_ : {-1.f, 1.f}) {
    Pen k(&o.body);
    k.m.st = white;
    k.hy = 2;
    k.grid(cuts(x0 + .05f, x1 - .05f, hi ? .25f : 1.2f), lin(y0 + .06f, y1 - .06f, hi ? 6 : 1),
           [&](float x, float y) { return vec3{x, y, q_ * (z1 - .012f)}; });
  }
  {
    Pen k(&o.body);
    k.hy = 0;
    k.m.st = white;
    k.grid(cuts(x0, x1, hi ? .3f : 1.2f), lin(-1, 1, n(8)), [&](float x, float b_) { return vec3{x, y1 - .012f + .012f * (1 - b_ * b_), b_ * z1}; });
    k.grid(lin(-1, 1, n(8)), lin(y0, y1, n(6)), [&](float b_, float y) { return vec3{x1, y, b_ * z1}; });
    k.m.st = S(0x5a4a38, M_WOOD, .9f);
    k.grid(cuts(x0, x1, hi ? .3f : 1.2f), lin(-1, 1, n(6)), [&](float x, float b_) { return vec3{x, y0, b_ * z1}; });
  }
  m.st = S(0xa8acb0, M_METAL, .35f, 0, .8f);
  for (float z : {-z1, z1}) {
    for (float x : {x0, x1}) m.roundBox({x, (y0 + y1) * .5f, z}, {.05f, (y1 - y0) * .5f, .04f}, .02f);
    m.roundBox({(x0 + x1) * .5f, y1 - .02f, z}, {(x1 - x0) * .5f, .045f, .035f}, .015f);
    m.roundBox({(x0 + x1) * .5f, y0 + .02f, z}, {(x1 - x0) * .5f, .06f, .035f}, .015f);
  }
  for (float x : {x0, x1}) m.roundBox({x, y1 - .03f, 0}, {.045f, .06f, z1}, .02f);
  {
    Mesh &d = o.part[VP_TRUNK];
    Pen k(&d);
    k.m.st = S(0xb8b6ae, M_CORRUGATE, .5f);
    k.m.quadUV({x0 - .01f, y0 + .06f, -z1 + .06f}, {x0 - .01f, y0 + .06f, z1 - .06f}, {x0 - .01f, y1 - .09f, z1 - .06f}, {x0 - .01f, y1 - .09f, -z1 + .06f},
               {0, 0, 2.1f, 2.0f});
    if (hi) {
      k.m.st = S(0x8a8e92, M_METAL, .4f, 0, .7f);
      k.m.box({x0 - .025f, y0 + .14f, 0}, {.012f, .02f, .10f});
      flag(k.m, mTrans({x0 - .022f, 1.62f, .45f}) * mQuat(qbasis({0, 0, 1}, {0, 1, 0})), .60f, .20f, CarSigns::truckRear);
    }
    o.pivot[VP_TRUNK] = {x0, y1, 0};
  }
  Mesh &rb = o.part[VP_BUMP_R];
  MB b_(&rb);
  b_.st = steel;
  b_.bbox({x0 - .02f, .46f, -1.0f}, {x0 + .05f, .56f, 1.0f});
  for (float z : {-.5f, .5f}) b_.bbox({x0, .5f, z - .03f}, {x0 + .05f, .95f, z + .03f});
  b_.st = S(0xc02a20, M_PLAIN, .4f);
  if (hi)
    for (int i = -4; i < 5; i += 2) b_.box({x0 - .023f, .51f, i * .2f}, {.002f, .03f, .1f});
  o.plateOn[1] = -1;
  o.plate[1] = mTrans({x0 - .02f, .72f, -.55f}) * mQuat(qbasis({0, 0, 1}, {0, 1, 0}));
  o.plate[0] = on(0, .63f, .024f);
  o.tail = {x0, .86f, .85f};
  for (float q_ : {-1.f, 1.f}) {
    m.st = steel;
    m.roundBox({x0 + .03f, .86f, q_ * .85f}, {.05f, .07f, .19f}, .015f);
    auto lens = [&](float z, float w_, unsigned c0, Mesh &lt, unsigned c1, float e) {
      m.st = S(c0, M_PLAIN, .1f);
      m.box({x0 - .024f, .86f, q_ * z}, {.004f, .05f, w_});
      MB l(&lt);
      l.st = S(c1, M_GLOW, .4f, e);
      l.box({x0 - .030f, .86f, q_ * z}, {.002f, .045f, w_ * .92f});
    };
    lens(.95f, .055f, 0x9a1016, o.lit[LT_TAIL], 0xa80f12, 0);
    lens(.95f, .055f, 0x9a1016, o.lit[LT_BRAKE], 0xff2214, .28f);
    lens(.83f, .05f, 0xc46a12, o.lit[q_ < 0 ? LT_IND_L : LT_IND_R], 0xff9a1e, .3f);
    lens(.72f, .045f, 0xc9ced0, o.lit[LT_REV], 0xf4f8ff, .25f);
    for (float x : {x0 - .055f, x1 + .055f}) {
      bool r = x < 0;
      m.st = S(r ? 0x9a1016 : 0xc46a12, M_PLAIN, .15f);
      m.box({x, y1 - .03f, q_ * .95f}, {.008f, .018f, .04f});
      MB l(&o.lit[LT_TAIL]);
      l.st = S(r ? 0xc01014 : 0xd87a14, M_GLOW, .4f, .02f);
      l.box({x + (r ? -.004f : .004f), y1 - .03f, q_ * .95f}, {.008f, .014f, .036f});
    }
  }
  {
    MB l(&o.lit[LT_TAIL]);
    for (float z : {-.35f, 0.f, .35f}) {
      vec3 p = sh.roof(.05f, z / .9f) + vec3{0, .02f, 0};
      m.st = S(0xc46a12, M_PLAIN, .15f);
      m.roundBox(p, {.035f, .02f, .05f}, .01f);
      l.st = S(0xd87a14, M_GLOW, .4f, .02f);
      l.roundBox(p, {.037f, .022f, .052f}, .01f);
    }
  }
}

void CarBuild::busSide(float q_, const std::vector<vec2> &gaps) {
  const CarDef &c = sh.d;
  const float yW = 1.30f, h0 = .02f, h1 = .70f;
  Mesh t;
  Pen k(&t);
  k.hy = 1;
  auto solid = [&](float a, float b) {
    k.m.st = paint;
    k.grid(cols(a, b), hi ? Cuts{0, .2f, .4f, .6f, .8f, 1} : Cuts{0, .5f, 1}, [&](float x, float v) { return sh.side(x, lerp(low(x), yW, v)); });
  };
  std::vector<float> e{-5.44f};
  for (auto &g : gaps) {
    e.push_back(g.x);
    e.push_back(g.y);
  }
  e.push_back(5.30f);
  auto G = [&](float x, float h, float d) {
    vec3 p = sh.G(sh.sX(x, x, h), h);
    p.z -= d;
    return p;
  };
  for (size_t i = 0; i + 1 < e.size(); i += 2) {
    float a = e[i], b = e[i + 1];
    solid(a, b);
    k.m.st = paint;
    k.grid(cuts(a, b, step * 2), {0, h0}, [&](float x, float h) { return G(x, h, 0); });
    int m = std::max(1, (int)((b - a) / 1.45f + .5f));
    for (int j = 0; j < m; j++) {
      float x0 = lerp(a, b, (float)j / m), x1 = lerp(a, b, (j + 1.f) / m), pw = .045f;
      k.m.st = S(0x101214, M_PLAIN, .35f);
      if (!hi) {
        k.m.st = pane;
        k.grid({x0, x1}, {h0, h1}, [&](float x, float h) { return G(x, h, 0); });
        continue;
      }
      k.grid(
          {x0, x0 + pw, x1 - pw, x1}, {h0, h0 + .02f, h1 - .02f, h1}, [&](float x, float h) { return G(x, h, 0); }, 0,
          [](int i_, int j_) { return i_ == 1 && j_ == 1; });
      k.m.st = S(0x7a7e82, M_METAL, .4f, 0, .6f);
      k.grid({x0 + pw, x1 - pw}, {h1 - .19f, h1 - .175f}, [&](float x, float h) { return G(x, h, -.004f); });
      Mesh pt;
      Pen pk(&pt);
      pk.m.st = pane;
      pk.grid(lin(x0 + pw, x1 - pw, 3), lin(h0 + .02f, h1 - .02f, 3), [&](float x, float h) { return G(x, h, .008f); });
      addMesh(o.pane[q_ > 0 ? VP_GLASS_RT : VP_GLASS_L], pt, q_ < 0);
    }
  }
  k.m.st = paint;
  k.grid(cuts(-5.50f, 5.40f, hi ? .4f : 1.6f), hi ? Cuts{h1, .78f, .86f, .92f, .96f, 1} : Cuts{h1, .9f, 1}, [&](float x, float h) {
    float st = clampf(sh.sX(x, x, h), 0, 1);
    return sh.G(st, h);
  });
  k.m.st = S(0x1a4a9a, M_METAL, .3f, 0, 0);
  for (size_t i = 0; i + 1 < e.size(); i += 2) {
    k.grid(cuts(e[i], e[i + 1], .5f), {1.17f, 1.27f}, [&](float x, float w) { return sh.side(x, w, .003f); });
  }
  k.m.st = S(0x101214, M_PLAIN, .35f);
  k.grid(lin(5.30f, 5.50f, 2), lin(0, h1, 4), [&](float x, float h) {
    float st = clampf(sh.sX(x, x, h), 0, .999f);
    return sh.G(st, h);
  });
  k.m.st = paint;
  k.grid(lin(5.30f, 5.45f, 2), {0, .5f, 1}, [&](float x, float v) { return sh.side(x, lerp(c.yF, yW, v)); });
  k.grid(lin(-5.56f, -5.44f, 2), lin(0, h1, 4), [&](float x, float h) { return sh.G(clampf(sh.sX(x, x, h), 0, 1), h); });
  addMesh(o.body, t, q_ < 0);
}

void CarBuild::bus() {
  const CarDef &c = sh.d;
  hasLid[0] = hasLid[1] = false;
  const std::vector<vec2> doors{{-.62f, .62f}, {4.42f, 5.22f}};
  setHelm(.34f, .40f);
  o.helmTilt = 1.05f;
  o.helmR = .25f;
  inner = S(0x7a7e80, M_PLAIN, .8f);
  busSide(-1, {});
  busSide(1, doors);
  lipAndWell(o.body, false);
  lipAndWell(o.body, true);
  rocker(o.body, trim);
  // nose: windscreen, destination box, lamps, bumper with the bicycle rack folded up
  screen(false, o.body, o.pane[VP_GLASS_F], .0f, .03f, .02f, .30f);
  {
    MB m(&o.body);
    vec3 a = sh.screen(false, 0, .86f), b = sh.screen(false, 0, .94f);
    vec3 up = norm(b - a), nn = norm(cross(vec3{0, 0, -1}, up));
    if (nn.x < 0) nn = -nn;
    mat4 X = mTrans(a + nn * .012f) * mQuat(qbasis(cross(up, nn), up));
    m.X = X;
    m.st = S(0x060606, M_PLAIN, .2f);
    m.box({0, 0, 0}, {.86f, .16f, .008f});
    m.X = mat4();
    if (hi)
      for (int i = 0; i < 4; i++) flag(o.livery[i], X * mTrans({0, 0, .010f}), 1.62f, .23f, CarSigns::busDest[i % 3], .10f);
  }
  const float w0 = .82f, w1 = 1.0f;
  fascia(o.body, false, 0, sh.uOf(5.44f), c.yF + .006f, {{.72f, 1.10f, w0, w1}}, paint, false);
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.grid(lin(0, sh.uOf(5.42f), n(10)), {0, 1}, [&](float t, float v) {
      vec3 p = F(t, sh.sh(t) - c.rs), q_ = sh.screen(false, clampf(p.z / sh.G(0, 0).z, 0, 1), 0);
      return lerp(p, q_, v);
    });
  });
  headlamp(.72f, 1.10f, w0, w1, .08f, {{.80f, .91f, .065f}, {.95f, .91f, .065f}}, 1.03f, 1.10f);
  bumper(false, .32f, c.yF, 0, 0, 0, trim, .03f);
  bumper(true, .34f, c.yR, 0, 0, 0, trim, .03f);
  if (hi) {
    MB m(&o.part[VP_BUMP_F]);
    m.st = S(0x2a2c2e, M_METAL, .5f, 0, .3f);
    for (float y : {.62f, .82f, 1.02f}) m.tube({{5.76f, y, -.62f}, {5.76f, y, .62f}}, .014f, 6);
    for (float z : {-.62f, -.2f, .2f, .62f}) m.tube({{5.74f, .56f, z}, {5.76f, 1.04f, z}}, .014f, 6);
  }
  both(o.body, [&](Pen &k) {
    k.m.st = S(0x1a4a9a, M_METAL, .3f, 0, 0);
    k.grid(cuts(0, sh.L - sh.uOf(-5.44f), step * 1.6f), {1.17f, 1.27f}, [&](float t, float w) { return B(t, w, -.004f); });
  });
  // tail: panelled, with the engine grille and round lamps
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.grid(cuts(0, sh.L - sh.uOf(-5.44f), step * 1.6f), hi ? Cuts{c.yR + .004f, .95f, 1.12f, 1.28f} : Cuts{c.yR + .004f, 1.28f},
           [&](float t, float w) { return B(t, w); });
  });
  {
    Pen k(&o.body);
    k.m.st = paint;
    k.hy = 1;
    k.grid(lin(-1, 1, n(12)), lin(0, 1, n(8)), [&](float b, float h) { return sh.screen(true, b, h); });
    k.m.st = S(0x15181b, M_PLAIN, .5f);
    for (int i = 0; i < (hi ? 9 : 1); i++) {
      float h = hi ? .06f + i * .035f : .06f, hh = hi ? .026f : .30f;
      k.grid({-.62f, 0, .62f}, {h, h + hh}, [&](float b, float hq) {
        vec3 p = sh.screen(true, b, hq);
        p.x -= hi ? .004f + (hq > h ? .014f : 0) : .004f;
        return p;
      });
    }
  }
  for (float y : {.86f, 1.06f}) {
    float t = 1.02f;
    int cc = y < 1 ? 1 : 0;
    both(o.body, [&](Pen &k) {
      k.m.st = S(cc ? 0xc46a12 : 0x9a1016, M_PLAIN, .1f);
      k.turn(B(t, y, -.002f), {-1, 0, 0}, {{.075f, 0}, {.05f, .016f}, {.001f, .020f}}, n(16) + 4);
    });
    auto lit = [&](Mesh &a, Mesh &b, unsigned cl, float e) {
      pair(a, b, [&](Pen &k) {
        k.m.st = S(cl, M_GLOW, .5f, e);
        k.turn(B(t, y, -.010f), {-1, 0, 0}, {{.070f, 0}, {.05f, .016f}, {.001f, .020f}}, 12);
      });
    };
    if (cc)
      lit(o.lit[LT_IND_L], o.lit[LT_IND_R], 0xff9a1e, .3f);
    else {
      lit(o.lit[LT_TAIL], o.lit[LT_TAIL], 0xa80f12, 0);
      lit(o.lit[LT_BRAKE], o.lit[LT_BRAKE], 0xff2214, .28f);
    }
  }
  o.tail = B(1.0f, 1.06f);
  both(o.body, [&](Pen &k) {
    k.m.st = S(0xc9ced0, M_PLAIN, .1f);
    k.grid({.80f, .90f}, {.82f, .90f}, [&](float t, float w) { return B(t, w, -.004f); });
  });
  both(o.lit[LT_REV], [&](Pen &k) {
    k.m.st = S(0xf4f8ff, M_GLOW, .4f, .25f);
    k.grid({.80f, .90f}, {.82f, .90f}, [&](float t, float w) { return B(t, w, -.007f); });
  });
  {
    Pen r(&o.body);
    r.m.st = S(0xf2f2ee, M_CARPAINT, .5f);
    r.hy = 0;
    r.grid(cuts(0, 1, hi ? .04f : .2f), lin(-1, 1, n(12)), [&](float s_, float b) { return sh.roof(s_, b); });
    r.m.st = S(0xe4e4e0, M_PLAIN, .6f);
    r.m.roundBox({-3.6f, 3.09f, 0}, {1.3f, .10f, .72f}, .06f);
    if (hi) r.m.roundBox({2.6f, 3.07f, 0}, {.35f, .05f, .35f}, .03f);
  }
  // doors: pairs of glazed leaves
  for (int d = 0; d < 2; d++) {
    vec2 g = doors[1 - d];
    int part = d ? VP_DOOR_RR : VP_DOOR_FR, gi = d ? 3 : 1;
    Pen k(&o.part[part]);
    k.hy = 1;
    auto P = [&](float x, float y, float in_) {
      vec3 p;
      if (y < 1.30f)
        p = sh.side(x, y);
      else {
        float h = (y - 1.30f) / 1.62f;
        p = sh.G(sh.sX(x, x, h), h);
      }
      p.z -= in_;
      return p;
    };
    float xm = (g.x + g.y) * .5f;
    for (int e = 0; e < 2; e++) {
      float a = (e ? xm : g.x) + .008f, b = (e ? g.y : xm) - .008f;
      k.m.st = S(0x16181a, M_PLAIN, .4f);
      Cuts U{a, a + .05f, b - .05f, b}, V{.36f, .50f, 1.10f, 1.18f, 2.22f, 2.38f};
      auto hole = [](int i, int j) { return i == 1 && (j == 1 || j == 3); };
      k.grid(U, V, [&](float x, float y) { return P(x, y, .02f); }, 0, hi ? std::function<bool(int, int)>(hole) : nullptr);
      if (hi) {
        Pen w(&o.dpane[gi]);
        w.hy = 1;
        w.m.st = pane;
        w.grid(U, V, [&](float x, float y) { return P(x, y, .03f); }, 0, [&](int i, int j) { return !hole(i, j); });
        k.m.st = S(0xd8a81a, M_METAL, .3f, 0, .3f);
        vec3 p = P(b - .10f, 1.0f, .08f);
        k.m.cyl(p, p + vec3{0, .5f, 0}, .014f, .014f, 6);
      }
    }
    {
      Pen t(&o.body);
      t.hy = 1;
      t.m.st = paint;
      t.grid(cuts(g.x, g.y, .3f), {2.38f, 2.45f}, [&](float x, float y) { return P(x, y, 0); });
    }
    o.pivot[part] = {g.y, 1.3f, 1.2f};
  }
  mirrors(5.30f, 2.05f, trim, {.05f, .16f, .11f}, true);
  plates(.55f, .95f, -1);
  underside(.30f, 5.4f, -5.4f, 1.0f);
  busCabin();
  o.floorY = .78f;
  o.roofY = 2.9f;
}

void CarBuild::busCabin() {
  if (!hi) return;
  MB m(&o.body);
  const float fy = .44f, ry = .82f, xs = -1.55f;
  m.st = S(0x3a3e42, M_PLAIN, .8f);
  m.bbox({xs, fy - .06f, -1.2f}, {4.35f, fy, 1.2f});
  m.bbox({4.35f, fy - .06f, -.2f}, {5.35f, fy, 1.2f});
  m.bbox({-5.45f, .5f, -1.2f}, {xs, ry, 1.2f});
  m.st = S(0xd8b01a, M_PLAIN, .6f);
  m.box({xs + .005f, ry - .02f, 0}, {.006f, .02f, .4f});
  m.st = S(0x23262a, M_PLAIN, .7f);
  m.bbox({4.28f, .5f, -1.18f}, {5.40f, .78f, -.18f});
  for (float x : {4.15f, -2.90f})
    for (float q_ : {-1.f, 1.f}) m.roundBox({x, .80f, q_ * .70f}, {.66f, .36f, .22f}, .05f);
  Pen k(&o.body);
  k.in = true;
  k.m.st = S(0xd8d8d2, M_PLAIN, .8f);
  k.grid(cuts(0, 1, .1f), lin(-.97f, .97f, 8), [&](float s_, float b) {
    vec3 p = sh.roof(s_, b);
    p.y -= .06f;
    return p;
  });
  both(o.body, [&](Pen &h) {
    h.in = true;
    h.m.st = S(0xb8bcbc, M_PLAIN, .8f);
    h.grid(cols(-5.4f, 5.2f), {0, 1}, [&](float x, float v) {
      vec3 p = sh.side(x, lerp(std::max(.45f, low(x) + .03f), 1.28f, v));
      p.z -= .07f;
      if (x > 4.2f || fabsf(x) < .7f) p.z += .055f;
      return p;
    });
    h.m.st = S(0xe4e8e4, M_PLAIN, .4f);
    h.m.box({-.2f, 2.66f, .80f}, {4.9f, .02f, .06f});
  });
  both(o.lit[LT_ROOF], [&](Pen &h) {
    h.m.st = S(0xf0f6ee, M_GLOW, .4f, .25f);
    h.m.box({-.2f, 2.655f, .80f}, {4.9f, .02f, .062f});
  });
  Finish sf = S(0x2a4a8a, M_PLAIN, .55f), rail_ = S(0xc4a020, M_METAL, .3f, 0, .35f);
  auto pew = [&](float x, float y, float z, bool two) {
    m.st = sf;
    float w = two ? .43f : .22f;
    m.roundBox({x, y + .42f, z}, {.21f, .035f, w}, .03f);
    mat4 X = mTrans({x - .22f, y + .74f, z}) * mQuat(qaxis({0, 0, 1}, .16f));
    m.X = X;
    m.roundBox({0, 0, 0}, {.03f, .33f, w}, .025f);
    m.st = rail_;
    m.cyl({0, .34f, -w * .8f}, {0, .34f, w * .8f}, .014f, .014f, 6);
    m.X = mat4();
    m.st = S(0x4a4e52, M_METAL, .5f, 0, .5f);
    m.box({x, y + .2f, z}, {.03f, .2f, .03f});
  };
  for (float x = 3.0f; x > -1.4f; x -= .80f) {
    pew(x, fy, -.74f, true);
    if (x > 1.0f || x < -.9f) pew(x, fy, .74f, true);
  }
  for (float x : {-3.95f, -4.70f})
    for (float q_ : {-1.f, 1.f}) pew(x, ry, q_ * .74f, true);
  m.st = sf;
  m.roundBox({-5.2f, ry + .42f, 0}, {.2f, .05f, 1.1f}, .03f);
  m.roundBox({-5.38f, ry + .78f, 0}, {.05f, .36f, 1.1f}, .03f);
  m.st = rail_;
  for (float x : {3.4f, 1.8f, .7f, -.7f, -1.5f, -3.4f})
    for (float q_ : {-1.f, 1.f}) m.cyl({x, x < xs ? ry : fy, q_ * .32f}, {x, 2.85f, q_ * .36f}, .017f, .017f, 7, false);
  for (float q_ : {-1.f, 1.f}) m.cyl({-5.0f, 2.52f, q_ * .42f}, {3.9f, 2.52f, q_ * .42f}, .016f, .016f, 6, false);
  seat(o.body, {s.seat.x, s.seat.y, s.seat.z}, .24f, S(0x26282c, M_CLOTH, .8f), .18f, .36f);
  m.st = S(0x2e3236, M_PLAIN, .7f);
  m.roundBox({5.28f, 1.22f, s.seat.z + .05f}, {.12f, .18f, .46f}, .06f);
  flag(m, mTrans({5.155f, 1.32f, s.seat.z}) * mQuat(qbasis({0, 0, 1}, norm(vec3{.5f, 1, 0}))), .34f, .11f, CarSigns::dials, .06f);
  vec3 h = o.helm;
  m.cyl(h, {5.26f, 1.05f, h.z}, .035f, .045f, 8);
  m.st = S(0x8a8e92, M_METAL, .4f, 0, .7f);
  m.roundBox({4.95f, .92f, .02f}, {.13f, .45f, .12f}, .02f);
  m.st = S(0x4a5054, M_PLAIN, .6f);
  m.bbox({4.28f, .5f, -1.15f}, {4.31f, 1.9f, -.25f});
}

void CarBuild::extras(Mesh &d) {
  MB m(&d);
  if (kind == VK_CAB) {
    m.st = S(0xf4f0e0, M_PLAIN, .4f);
    vec3 p = sh.roof(.16f, 0);
    m.box(p + vec3{0, .08f, 0}, {.055f, .07f, .19f}, 4);
  }
  if (kind == VK_POLICE) {
    vec3 p = sh.roof(.34f, 0);
    m.st = S(0xb0141c, M_PLAIN, .1f);
    m.box(p + vec3{0, .1f, -.3f}, {.1f, .06f, .26f}, 4);
    m.st = S(0x1838b0, M_PLAIN, .1f);
    m.box(p + vec3{0, .1f, .3f}, {.1f, .06f, .26f}, 4);
  }
  if (kind == VK_TRUCK) {
    m.st = S(0xf6f4ee, M_CARPAINT, .5f);
    m.bbox({-3.72f, 1.02f, -1.13f}, {1.12f, 3.16f, 1.13f});
    m.st = S(0x1a1b1d, M_PLAIN, .8f);
    m.bbox({-3.6f, .7f, -.45f}, {1.4f, 1.02f, .45f});
    for (float z : {-.95f, .95f}) m.box({s.axR, .44f, z}, {.38f, .4f, .2f});
  }
}

void CarBuild::sheetSign(Mesh &d, float x0, float x1, float h0, float h1, vec4 uv, int lr) {
  MB m(&d);
  m.st = S(0xffffff, M_SIGN, .4f);
  auto P = [&](float a, float b) {
    float x = lerp(x0, x1, lr > 0 ? a : 1 - a), h = lerp(h0, h1, b);
    vec3 p = sh.G(sh.sX(x, x, h), h);
    return vec3{p.x, p.y, (p.z + .005f) * lr};
  };
  for (int j = 0; j < 4; j++)
    for (int i = 0; i < 6; i++) {
      float a = i / 6.f, b = j / 4.f;
      m.quadUV(P(a, b), P(a + 1 / 6.f, b), P(a + 1 / 6.f, b + .25f), P(a, b + .25f),
               {lerp(uv.x, uv.z, a), lerp(uv.y, uv.w, b), lerp(uv.x, uv.z, a + 1 / 6.f), lerp(uv.y, uv.w, b + .25f)});
    }
}

void CarBuild::livery(int i) {
  Mesh &d = o.livery[i];
  if (kind == VK_VAN)
    for (int q_ : {1, -1}) sheetSign(d, -2.35f, .20f, .10f, .86f, CarSigns::van[i], q_);
  if (kind == VK_TRUCK)
    for (int q_ : {1, -1}) {
      MB m(&d);
      m.st = S(0xffffff, M_SIGN, .45f);
      const Cuts X = cuts(-3.67f, 1.07f, .25f), Y = lin(1.08f, 3.10f, 6);
      vec4 u = CarSigns::truck[i];
      auto T = [&](float x) {
        float a = (x + 3.67f) / 4.74f;
        return lerp(u.x, u.z, q_ > 0 ? a : 1 - a);
      };
      auto V = [&](float y) { return lerp(u.y, u.w, (y - 1.08f) / 2.02f); };
      for (size_t a = 0; a + 1 < X.size(); a++)
        for (int b = 0; b < 6; b++) {
          float x0 = q_ > 0 ? X[a] : X[a + 1], x1 = q_ > 0 ? X[a + 1] : X[a];
          m.quadUV({x0, Y[b], 1.124f * q_}, {x1, Y[b], 1.124f * q_}, {x1, Y[b + 1], 1.124f * q_}, {x0, Y[b + 1], 1.124f * q_},
                   {T(x0), V(Y[b]), T(x1), V(Y[b + 1])});
        }
    }  // same grid as the panel under it, so that both bend alike
  if (kind == VK_BUS) {
    decal(d, sh.uOf(-.35f), .82f, 2.9f, .60f, CarSigns::busAd[i], -1, 0, {1, 1, 1}, .008f, 8);
    decal(d, sh.uOf(2.08f), .82f, 2.6f, .56f, CarSigns::busAd[(i + 1) % 4], 1, 0, {1, 1, 1}, .008f, 8);
    for (int q_ : {1, -1}) decal(d, sh.uOf(-4.35f), 1.06f, .95f, .20f, CarSigns::busNum, q_, 0, {1, 1, 1}, .008f);
  }
  if (kind == VK_CAB && i < 3) {
    MB m(&d);
    vec3 p = sh.roof(.68f, 0);
    m.st = trim;
    for (float x : {-.34f, .34f}) m.box(p + vec3{x, .02f, 0}, {.03f, .03f, .30f});
    m.st = S(0xb8bcc0, M_METAL, .35f, 0, .7f);
    for (int q_ : {1, -1}) {
      auto P = [&](float x, float y) { return p + vec3{x, .035f + y, (.17f - .32f * y) * q_}; };
      if (q_ > 0)
        m.quad(P(-.50f, 0), P(.50f, 0), P(.50f, .31f), P(-.50f, .31f));
      else
        m.quad(P(.50f, 0), P(-.50f, 0), P(-.50f, .31f), P(.50f, .31f));
      for (float x : {-.50f, .50f}) m.quad(p + vec3{x, .035f, 0}, P(x, 0), P(x, .31f), p + vec3{x, .345f, 0});
    }
    m.box(p + vec3{0, .35f, 0}, {.50f, .006f, .075f});
    for (int q_ : {1, -1})
      flag(m, mTrans(p + vec3{0, .19f, .1225f * q_}) * mQuat(qbasis({(float)q_, 0, 0}, norm(vec3{0, 1, -.32f * q_}))), .93f, .27f, CarSigns::cabAd[i], .06f);
  }
  if (kind == VK_MUSCLE && i < 2)
    both(d, [&](Pen &k) {
      k.m.st = S(0xffffff, M_CARPAINT, .32f);
      const Cuts Z{.045f, .13f, .215f};
      k.hy = 0;
      k.grid(
          cuts(.93f, 2.40f, .08f), Z,
          [&](float x, float z) {
            vec3 p = sh.top(x, z);
            p.y += .0035f + (x > 1.045f && x < 1.715f ? scoopY(x, z) + .001f : 0);
            return p;
          },
          0,
          [&](int a, int) {
            float x = .93f + a * (1.47f / 18);
            return x < 1.715f && x + 1.47f / 18 > 1.715f;
          });
      k.grid(cuts(0, 1, .12f), Z, [&](float s_, float z) {
        vec3 p = sh.roof(s_, z / sh.G(s_, 1).z);
        p.y += .004f;
        return p;
      });
    });
}

void CarBuild::build() {
  switch (kind) {
    case VK_CAB:
      cab();
      break;
    case VK_SEDAN:
      sedan();
      break;
    case VK_COMPACT:
      compact();
      break;
    case VK_SPORT:
      sport();
      break;
    case VK_MUSCLE:
      muscle();
      break;
    case VK_SUV:
      suv();
      break;
    case VK_LIMO:
      limo();
      break;
    case VK_POLICE:
      police();
      break;
    case VK_VAN:
      van();
      break;
    case VK_TRUCK:
      truck();
      break;
    default:
      bus();
  }
  if (hi)
    for (int i = 0; i < 4; i++) livery(i);
}
