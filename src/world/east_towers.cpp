// Kit::East: Grand Terminal, the towers, the hotel and the circle.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/math.h"
#include "map/map.h"
#include "render/mesh.h"
#include "world/kit.h"
#include "world/world_types.h"

// ---- Grand Terminal, the raised drive round it, and the slab tower at its back ----
void Kit::East::rampLeg(float x0, float x1, float z0, float z1, float ya, float yb, bool wallW, bool wallE) {
  m.st = S(0x3a3a3c, M_ASPHALT, .9f);
  m.quad({x0, ya, z0}, {x0, yb, z1}, {x1, yb, z1}, {x1, ya, z0});
  m.st = lime();
  m.quad({x0, 0, z1}, {x1, 0, z1}, {x1, yb, z1}, {x0, yb, z1});
  if (nr) {
    k.solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, (z0 + z1) * .5f}, {(z1 - z0) * .5f, 0, (x1 - x0) * .5f}, PI / 2, 0, ya, yb, SF_ASPHALT);
    m.st = S(0xe8b52a, M_PAINT, .7f);
    float c = (x0 + x1) * .5f;
    for (float s : {-.12f, .12f})
      m.quad({c + s - .05f, ya + .012f, z0}, {c + s - .05f, yb + .012f, z1}, {c + s + .05f, yb + .012f, z1}, {c + s + .05f, ya + .012f, z0});
  }
  for (int e = 0; e < 2; e++) {
    if (!(e ? wallE : wallW)) continue;
    float a = e ? x1 - .3f : x0 - .1f, b = a + .4f;
    m.st = lime();
    vec3 v[8] = {{a, 0, z0}, {b, 0, z0}, {b, 0, z1}, {a, 0, z1}, {a, ya + 1, z0}, {b, ya + 1, z0}, {b, yb + 1, z1}, {a, yb + 1, z1}};
    m.quad(v[0], v[3], v[7], v[4]);
    m.quad(v[2], v[1], v[5], v[6]);
    m.quad(v[4], v[7], v[6], v[5]);
    m.quad(v[1], v[0], v[4], v[5]);
    if (nr) {
      k.solid(SOL_WEDGE, {(a + b) * .5f, 0, (z0 + z1) * .5f}, {(z1 - z0) * .5f, 0, .2f}, PI / 2, 0, ya + 1, yb + 1, SF_CONCRETE, true);
      k.rail({{a + .2f, ya + 1, z0}, {a + .2f, yb + 1, z1}}, SF_CONCRETE, "Viaduct Wall");
    }
  }
}

void Kit::East::deckBox(float x0, float x1, float z0, float z1, bool beams) {
  box({x0, DK - .9f, z0}, {x1, DK - .02f, z1}, S(0x9a9282, M_STONE, .8f, 0, 1), -1, false, 8);
  paving(x0, x1, z0, z1, DK, S(0x3a3a3c, M_ASPHALT, .9f));
  if (nr) k.solidBox({x0, DK - .9f, z0}, {x1, DK, z1}, SF_ASPHALT);
  if (beams && nr)
    for (float x = x0 + .8f; x < x1; x += 2.8f) box({x - .18f, DK - 1.5f, z0}, {x + .18f, DK - .9f, z1}, S(0x3f5a50, M_METAL, .6f, 0, .1f), -1, false, 8);
}

void Kit::East::terminal(const Block &b) {
  keep = {{1152, 1175, 226, 372}, {1290, 1313, 226, 372}, {1185, 1282, 297, 311}, {1150, 1163, 340, 372}};
  street(b);
  Finish st = S(0xc4b89e, M_STONE, .75f, 0, .9f), dk = S(0xa89c84, M_STONE, .8f, 0, 1), cu = verdigris(), wn = curtain(0x3a3226, 1);
  const float cx = 1233.5f, W0 = 1159, W1 = 1172, E0 = 1295, E1 = 1308;
  const bool south = b.n == 42;
  if (!south) {
    slabTower(st, dk);
    return;
  }
  // street level: shops under the roadway, the main doors in the middle of the 42nd Street side
  Poly p = rc(1161, 1306, 316, 362);
  solidP(p, 0, DK - .9f);
  lid(p, DK - .95f, roofing());
  shopRow(p[3], p[0], C, DK - .9f, 0xb8ac94, 17, 2);
  shopRow(p[1], p[2], C, DK - .9f, 0xb8ac94, 29, 1);
  shopRow(p[0], {cx - 14, 362}, C, DK - .9f, 0xb8ac94, 37, 1);
  shopRow({cx + 14, 362}, p[1], C, DK - .9f, 0xb8ac94, 43, 2);
  wall(p[2], p[3], C, DK - .9f, dk);
  {
    MB w = fr({cx - 14, 362}, {cx + 14, 362}, C);
    w.st = st;
    w.quad({0, 0, 0}, {28, 0, 0}, {28, 5.4f, 0}, {0, 5.4f, 0});
    for (int i = 0; i < 5; i++) {
      float x = 1.6f + i * 5;
      decal(w, {x, 0, .06f}, {3, 0, 0}, {0, 4, 0}, tEntry, .02f);
      if (nr) {
        w.st = bronze();
        w.bbox({x - .3f, 0, 0}, {x, 4.3f, .3f}, 16);
        w.bbox({x + 3, 0, 0}, {x + 3.3f, 4.3f, .3f}, 16);
        w.bbox({x - .3f, 4, 0}, {x + 3.3f, 4.4f, .5f}, 16);
      }
    }
    if (nr) {
      w.st = bronze();
      w.bbox({1, 4.45f, 0}, {27, 4.7f, 4.6f});
      w.st = lit(0xffdca0, .22f);
      for (int i = 0; i < 12; i++) w.box({2 + i * 2.2f, 4.43f, 3}, {.2f, .02f, .2f});
    }
    decal(w, {6, 4.72f, 4.62f}, {16, 0, 0}, {0, .72f, 0}, tTerm, .05f);
  }
  for (float z : {317.f, 340.f})
    for (float x : {1161.f, 1306.f})
      if (nr) k.prop(PR_TRASH, {x + (x < 1200 ? -1.4f : 1.4f), C, z});
  // the deck: up the west side, across the front, down the east side
  deckBox(W0, W1, 304, 316, true);
  deckBox(E0, E1, 304, 316, true);
  deckBox(W0, W1, 316, 353);
  deckBox(E0, E1, 316, 353);
  deckBox(W0, E1, 353, 364);
  for (float e : {-1.f, 1.f}) {
    float a = e < 0 ? 1169 : 1295, c = e < 0 ? 1172 : 1298;
    box({a, DK, 304}, {c, DK + C, 353}, S(0xb4aca0, M_STONE, .8f, 0, 1), SF_CONCRETE, true, 4);
  }
  box({1172, DK, 353}, {1295, DK + C, 355.6f}, S(0xb4aca0, M_STONE, .8f, 0, 1), SF_CONCRETE, true, 4);
  if (nr) {
    for (float x : {1163.4f, 1163.65f, 1303.4f, 1303.65f}) {
      m.st = S(0xe8b52a, M_PAINT, .7f);
      m.quad({x, DK + .012f, 352}, {x + .1f, DK + .012f, 352}, {x + .1f, DK + .012f, 304}, {x, DK + .012f, 304});
    }
    for (float z : {359.7f, 359.95f}) {
      m.st = S(0xe8b52a, M_PAINT, .7f);
      m.quad({1168, DK + .012f, z + .1f}, {1299, DK + .012f, z + .1f}, {1299, DK + .012f, z}, {1168, DK + .012f, z});
    }
  }
  Finish par = S(0xbcb096, M_STONE, .7f, 0, 1);
  balustrade({W0, DK, 304}, {W0, DK, 341.6f}, 1, par, true, "Viaduct Wall");
  balustrade({E1, DK, 364}, {E1, DK, 304}, 1, par, true, "Viaduct Wall");
  balustrade({1166, DK, 364}, {E1, DK, 364}, 1, par, true, "Viaduct Wall");
  balustrade({1172, DK, 316}, {1172, DK, 304}, 1, par);
  balustrade({1295, DK, 304}, {1295, DK, 316}, 1, par);
  if (nr)
    for (int i = 0; i < 15; i++)
      if (fabsf(1166 + i * 10 - cx) > 6) lantern({1166.6f + i * 10, DK + .9f, 364}, 2.8f);
  stub();
  // the terminal: three great arched windows between paired columns
  const float y0 = DK + C, H = 30;
  Poly t = rc(1172, 1295, 316, 353);
  solidP(t, DK, H);
  MB w = fr({1172, 353}, {1295, 353}, 0);
  auto lx = [&](float x) { return x - 1172; };
  for (int i = -1; i <= 1; i++) {
    Arch a{lx(cx + i * 20), 6, y0 + 1.4f, 18.4f, 6};
    arched(w, lx(cx + i * 20 - 10), lx(cx + i * 20 + 10), y0, 26, a, 1.6f, st, dk);
    pane(w, a, -1.6f, wn, nullptr, 64.f * (3 + i));
    if (nr) {
      archTrim(w, a, .7f, .35f, S(0xd0c4a8, M_STONE, .7f, 0, 1));
      w.st = S(0x3f5a50, M_METAL, .5f, 0, .2f);
      for (int j = 1; j < 6; j++) {
        float X = a.cx - 6 + j * 2, dx = X - a.cx;
        w.bbox({X - .12f, a.sill, -1.6f}, {X + .12f, 18.4f + sqrtf(36 - dx * dx), -1.3f}, 16);
      }
      for (float y : {11.f, 14.7f, 18.4f}) w.bbox({a.cx - 6, y - .14f, -1.6f}, {a.cx + 6, y + .14f, -1.25f}, 16);
      w.st = st;
      w.bbox({a.cx - .8f, 24.0f, 0}, {a.cx + .8f, 26, .9f}, 16);
      decal(w, {a.cx - 1.9f, y0, -1.5f}, {3.8f, 0, 0}, {0, 3.6f, 0}, tEntry, .02f);
    }
  }
  for (int i = 0; i < 4; i++) {
    float x = cx + (i - 1.5f) * 20;
    box({x - 3.1f, y0, 352.6f}, {x + 3.1f, y0 + 1.6f, 355.4f}, dk, SF_CONCRETE, true, 4);
    for (float e : {-1.55f, 1.55f}) column({x + e, y0 + 1.6f, 354.3f}, 17.6f, .92f, st, true);
    box({x - 3, 25.6f, 352.8f}, {x + 3, 27.8f, 355.5f}, st);
  }
  for (float e : {-1.f, 1.f}) {
    float a = e < 0 ? 0 : lx(cx + 30), c = e < 0 ? lx(cx - 30) : 123;
    w.st = st;
    w.quad({a, y0, 0}, {c, y0, 0}, {c, 26, 0}, {a, 26, 0});
    int n = 5;
    for (int i = 0; i < n; i++) {
      float x = lerp(a, c, (i + .5f) / n) + e * 1.2f;
      Arch g{x, 1.7f, y0 + 1.4f, 11.4f, 1.7f};
      pane(w, g, .05f, wn, nullptr, i * 20.f);
      archTrim(w, g, .4f, .3f, st);
      w.st = wn;
      w.quadUV({x - 1.5f, 17.2f, .05f}, {x + 1.5f, 17.2f, .05f}, {x + 1.5f, 23.6f, .05f}, {x - 1.5f, 23.6f, .05f}, {i * 20.f, 0, i * 20.f + 3.2f, 7.8f});
      if (nr) {
        w.st = st;
        w.bbox({x - 1.9f, 16.7f, 0}, {x + 1.9f, 17.2f, .5f}, 16);
        w.bbox({x - 2, 23.6f, 0}, {x + 2, 24.1f, .6f}, 16);
      }
    }
    if (nr)
      for (int i = 0; i <= n; i++) {
        float x = clampf(lerp(a, c, (float)i / n) + e * 1.2f, a + .6f, c - .6f);
        w.st = st;
        w.bbox({x - .55f, y0, 0}, {x + .55f, 26, .5f}, 16);
      }
  }
  w.st = st;
  w.quad({0, 26, 0}, {123, 26, 0}, {123, H, 0}, {0, H, 0});
  for (int i : {1, 3}) {
    MB g = fr(t[i], t[(i + 1) & 3], 0);
    for (int j = 0; j < 3; j++) {
      Arch a{6.6f + j * 11.9f, 3.2f, y0 + 1.6f, 16, 3.2f};
      arched(g, j * 12.33f, (j + 1) * 12.33f, y0, H, a, .9f, st, dk);
      pane(g, a, -.9f, wn, nullptr, 64.f * j);
      archTrim(g, a, .5f, .3f, st);
    }
  }
  wall(t[2], t[3], DK, H, face(0xc4b89e, 1), 3, 6.8f);
  cornice(t, 27.6f, 2.6f, 1.5f, st);
  {
    MB q = fr({cx - 13, 355.52f}, {cx + 13, 355.52f}, 0);
    q.st = st;
    q.bbox({-19, 25.7f, -2}, {45, 27.9f, -.05f});
    decal(q, {0, 25.75f, .02f}, {26, 0, 0}, {0, 2.1f, 0}, tTerm);
  }
  lid(t, H, roofing());
  balustrade({1173, H, 352.4f}, {cx - 9, H, 352.4f}, 1.2f, st, false);
  balustrade({cx + 9, H, 352.4f}, {1294, H, 352.4f}, 1.2f, st, false);
  hip(1194, 1273, 319, 348, H, H + 11, 13, cu);
  if (nr) {
    m.st = verdigris(.85f);
    for (float x = 1207; x < 1261; x += 2.2f) m.bbox({x - .05f, H + 11, 333.2f}, {x + .05f, H + 11.5f, 333.8f});
  }
  for (float e : {-1.f, 1.f}) hip(e < 0 ? 1174 : 1276, e < 0 ? 1192 : 1293, 320, 346, H, H + 6, 6, cu);
  {  // clock and the messenger with his two companions, facing down Park Avenue
    box({cx - 8.4f, H, 348.5f}, {cx + 8.4f, H + 2.2f, 354.6f}, st);
    box({cx - 3, H + 2.2f, 349}, {cx + 3, H + 5.4f, 353.2f}, st);
    MB q = fr({cx - 3, 353.25f}, {cx + 3, 353.25f}, H);
    q.st = gold();
    q.cyl({3, 4.4f, -.4f}, {3, 4.4f, .25f}, 2.15f, 2.15f, nr ? 28 : 10);
    decal(q, {1, 2.4f, .28f}, {4, 0, 0}, {0, 4, 0}, tClock, .06f);
    Finish g = S(0xb8ad94, M_STONE, .8f, 0, .1f);
    figure({cx, H + 6.4f, 351.6f}, PI / 2, 3.3f, g,
           {{0, .95f, 0},
            {.05f, 1.36f, 0},
            {.10f, 1.70f, 0},
            {.10f, 1.02f, -.44f},
            {-.02f, 1.18f, -.36f},
            {.34f, 1.82f, .62f},
            {.10f, 1.52f, .46f},
            {.12f, .52f, -.10f},
            {.02f, .06f, -.12f},
            {.04f, .50f, .13f},
            {-.14f, .08f, .16f}});
    figure({cx - 5, H + 2.2f, 351.6f}, PI / 2 + .5f, 3.1f, g, seated(), true);
    figure({cx + 5, H + 2.2f, 351.6f}, PI / 2 - .5f, 3.1f, g, seated(), true);
    for (float e : {-1.f, 1.f}) {
      m.st = g;
      for (int i = 0; i < (nr ? 5 : 1); i++) {
        vec3 a{cx + e * .5f, H + 10.2f, 350.6f}, c{cx + e * (3.6f - i * .5f), H + 13.2f - i * 1.0f, 350.4f};
        m.quad(a, a + vec3{0, -.8f, 0}, c + vec3{0, -1.2f, 0}, c);
      }
    }
  }
  {
    vec3 q{cx, y0, 356.6f};
    box(q + vec3{-1.1f, -C, -1.1f}, q + vec3{1.1f, 2.1f, 1.1f}, granite(0x6a6a66), SF_CONCRETE);
    figure(q + vec3{0, 2.1f, 0}, PI / 2, 1.65f, bronze(), standing());
  }
  if (nr) {
    flag({cx - 28, H, 352.6f}, 9, tFlags[0], .3f);
    flag({cx + 28, H, 352.6f}, 9, tFlags[7], .3f);
  }
  // the concourse carried over 43rd Street; this half reaches the middle of the road
  overpass(304, 316);
}

void Kit::East::overpass(float z0, float z1) {
  Finish st = S(0xc4b89e, M_STONE, .75f, 0, .9f);
  const float x0 = 1190, x1 = 1277, y0 = 6.2f, y1 = 26;
  for (float x : {x0, x1}) {
    MB w = x == x0 ? fr({x, z0}, {x, z1}, 0) : fr({x, z1}, {x, z0}, 0);
    w.st = st;
    w.quad({0, y0, 0}, {z1 - z0, y0, 0}, {z1 - z0, y1, 0}, {0, y1, 0});
    Arch a{6, 3.4f, 10, 17, 3.4f};
    pane(w, a, .06f, curtain(0x3a3226, 1));
    archTrim(w, a, .5f, .35f, st);
    w.st = S(0xa89c84, M_STONE, .8f, 0, 1);
    w.bbox({0, y0 - .5f, -.2f}, {z1 - z0, y0 + .5f, .35f});
    if (nr) decal(w, {4.6f, y0 - .42f, .38f}, {2.6f, 0, 0}, {0, .9f, 0}, tLow);
  }
  m.st = S(0x8a8272, M_STONE, .8f, 0, 1);
  m.quad({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1});
  paving(x0, x1, z0, z1, y1, roofing());
  if (nr) k.solidBox({x0, y0, z0}, {x1, y1, z1}, SF_CONCRETE);
  float zk = z0 > 300 ? 310.8f : 297.2f;
  m.st = verdigris();
  float zr = z0 > 300 ? 316 : 292;
  m.quad({x0, y1, zr}, {x1, y1, zr}, {x1, y1 + 6, 304}, {x0, y1 + 6, 304});
  for (float x = x0 + 5; x < x1; x += 11) {
    box({x - .5f, 0, zk - .4f}, {x + .5f, y0, zk + .4f}, S(0xa89c84, M_STONE, .8f, 0, 1), SF_CONCRETE, false, 12);
    if (nr) {
      m.st = lit(0xffd9a0, .35f);
      m.bbox({x + 3.5f, y0 - .1f, z0 > 300 ? 306.f : 299.f}, {x + 7.5f, y0 - .02f, z0 > 300 ? 306.4f : 299.4f});
      m.st = S(0xa89c84, M_STONE, .8f, 0, 1);
      m.bbox({x - .35f, y0 - .55f, z0}, {x + .35f, y0, z1}, 8);
    }
  }
}

void Kit::East::stub() {
  const float yaw = 1.905f;
  vec3 d = yawDir(yaw), s{-d.z, 0, d.x}, o{1164.6f, DK, 337};
  const float L0 = 6.3f, L1 = 34, hw = 3.7f;
  auto P = [&](float a, float e, float y) { return o + d * a + s * e + vec3{0, y, 0}; };
  Finish st = S(0x9a9282, M_STONE, .8f, 0, 1);
  m.st = S(0x3a3a3c, M_ASPHALT, .9f);
  m.quad(P(L0, hw, .006f), P(L1, hw, .006f), P(L1, -hw, .006f), P(L0, -hw, .006f));
  m.st = st;
  m.quad(P(L0, -hw, -.9f), P(L1, -hw, -.9f), P(L1, hw, -.9f), P(L0, hw, -.9f));
  for (float e : {-hw, hw}) m.quad(P(L0, e, -.9f), P(L1, e, -.9f), P(L1, e, 0), P(L0, e, 0));
  m.quad(P(L1, hw, -.9f), P(L1, -hw, -.9f), P(L1, -hw, 0), P(L1, hw, 0));
  cyl({1156.4f, C, 361.5f}, DK - 1, .7f, .7f, 14, st, SF_CONCRETE);
  if (!nr) {
    wheelRamp(P(L1 - 2.6f, 0, 0), yaw, 5.2f, 5, 1.05f);
    return;
  }
  k.solid(SOL_BOX, P((L0 + L1) * .5f, 0, 0), {(L1 - L0) * .5f, 0, hw}, yaw, DK - .9f, DK, DK, SF_ASPHALT);
  vec3 r = P(L1 - 2.6f, 0, 0);
  k.kicker(r.x, r.z, yaw, 2.6f, 2.5f, 1.05f, DK);
  for (float e : {-hw + .15f, hw - .15f}) {
    vec3 a = P(e < 0 ? 24 : 26, e, 0), c = P(L1, e, 0);
    m.st = st;
    vec3 u{0, .8f, 0}, z = s * .15f;
    m.quad(a - z, c - z, c - z + u, a - z + u);
    m.quad(c + z, a + z, a + z + u, c + z + u);
    m.quad(a + z + u, a - z + u, c - z + u, c + z + u);
    m.quad(c + z, c - z, c - z + u, c + z + u);
    k.solid(SOL_BOX, (a + c) * .5f, {len(c - a) * .5f, 0, .15f}, yaw, DK - .9f, DK + .8f, DK + .8f, SF_CONCRETE, true);
  }
  Rng q(9);
  m.st = S(0x6a3a22, M_METAL, .8f);
  for (int i = 0; i < 15; i++) {
    vec3 a = P(L1 - .1f, -hw + .4f + i * .5f, -.25f - .3f * (i & 1));
    m.cyl(a, a + d * q.r(.4f, 1.3f) + vec3{0, q.r(-.35f, .1f), 0} + s * q.r(-.15f, .15f), .018f, .018f, 4, false);
  }
  for (int i = 0; i < 5; i++) {
    vec3 a = P(L1 - .2f, -hw + .3f + i * 1.8f, -.5f);
    m.st = st;
    m.roundBox(a, {q.r(.2f, .5f), q.r(.2f, .4f), q.r(.3f, .7f)}, .08f);
  }
  // barricades across most of it: somebody has already pushed one aside, which leaves room for a car
  for (float e : {-2.9f, -1.0f}) k.prop(PR_SAWHORSE, P(13.4f, e, 0), yaw + PI / 2);
  k.prop(PR_SAWHORSE, P(16.8f, 3.3f, 0), yaw + .12f);
  for (float e : {-3.3f, -1.6f, 3.45f}) k.prop(PR_CONE, P(12, e, 0));
  {
    MB w = fr({P(12.6f, -3.1f, 0).x, P(12.6f, -3.1f, 0).z}, {P(12.6f, -.1f, 0).x, P(12.6f, -.1f, 0).z}, DK);
    decal(w, {2.9f, 1, -.05f}, {-2.9f, 0, 0}, {0, .88f, 0}, tClosed);
    w.st = iron();
    for (float x : {.2f, 2.6f}) w.bbox({x, 0, -.04f}, {x + .06f, 1.9f, .02f});
    decal(w, {0, 1, .03f}, {2.9f, 0, 0}, {0, .88f, 0}, tClosed);
  }
}

void Kit::East::slabTower(Finish st, Finish dk) {
  // the ramps climb from 44th Street on both sides and leave over 43rd
  struct Leg {
    float z0, z1, a, b;
  };
  for (Leg g : {Leg{239, 249, C, .80f}, Leg{249, 288, .80f, 5.75f}, Leg{288, 298, 5.75f, DK}}) {
    rampLeg(1159, 1168, g.z0, g.z1, g.a, g.b, true, true);
    rampLeg(1299, 1308, g.z0, g.z1, g.a, g.b, true, true);
  }
  for (float x : {1159.f, 1295.f}) deckBox(x, x + 13, 298, 304, true);
  Finish par = S(0xbcb096, M_STONE, .7f, 0, 1);
  balustrade({1159, DK, 298}, {1159, DK, 304}, 1, par, true, "Viaduct Wall");
  balustrade({1308, DK, 304}, {1308, DK, 298}, 1, par, true, "Viaduct Wall");
  balustrade({1172, DK, 304}, {1172, DK, 298}, 1, par);
  balustrade({1295, DK, 298}, {1295, DK, 304}, 1, par);
  balustrade({1172, DK, 298}, {1168, DK, 298}, 1, par);
  balustrade({1299, DK, 298}, {1295, DK, 298}, 1, par);
  // tower base, arcaded, with the concourse coming in from the south
  Poly p = rc(1176, 1291, 245, 292);
  solidP(p, 0, 26);
  lobby(p[2], p[3], C, 6.8f, S(0xb8bcc0, M_METAL, .3f, 0, .8f), 6);
  wall(p[0], p[1], C, 6.9f, dk);
  for (int i : {1, 3}) wall(p[i], p[(i + 1) & 3], C, 6.9f, st);
  walls(p, 6.9f, 26, face(0xa8a090, 4), 9, 6.8f);
  lid(p, 26, roofing());
  parapet(p, 26, 1.2f, st);
  if (nr)
    for (int i = 0; i < 18; i++) {
      float x = 1178 + i * 6.6f;
      box({x - .5f, C, 243.6f}, {x + .5f, 7.6f, 245}, st, SF_CONCRETE, true);
    }
  const float x0 = 1188, x1 = 1279, z0 = 250, z1 = 286;
  auto oct = [&](float i) {
    return Poly{{x0 + 25, z1 - i}, {x1 - 25, z1 - i}, {x1 - i, z1 - 11}, {x1 - i, z0 + 11},
                {x1 - 25, z0 + i}, {x0 + 25, z0 + i}, {x0 + i, z0 + 11}, {x0 + i, z1 - 11}};
  };
  Poly o = oct(0), in = oct(1.6f);
  Finish f = face(0xb0aa9c, 4), t = S(0xb4aea0, M_STONE, .7f, 0, 1);
  float ys[] = {26, 108, 115, 196, 203, 233};
  for (int i = 0; i < 5; i++) {
    if (i % 2) {
      walls(in, ys[i], ys[i + 1], S(0x2a2a2a, M_CORRUGATE, .7f));
      if (nr) ribs(o, ys[i], ys[i + 1], 3.2f, .7f, 0, t);
    } else {
      walls(o, ys[i], ys[i + 1], f, i * 3 + 2, ys[i] - 26 + 6.8f);
      if (nr) ribs(o, ys[i], ys[i + 1], 3.2f, .5f, .35f, t);
    }
  }
  walls(o, 233, 246, t);
  solidP(o, 26, 246);
  lid(o, 246, roofing());
  for (float y : {107.4f, 114.8f, 195.4f, 202.8f, 232.6f, 245.f}) course(o, y, 1.1f, .5f, t);
  for (int i : {0, 4}) {
    MB w = fr(o[i], o[i + 1], 234);
    float L = len(o[i + 1] - o[i]);
    decal(w, {(L - 40) * .5f, 3.4f, .3f}, {40, 0, 0}, {0, 5.2f, 0}, tTrans, .25f);
  }
  plant(1200, 1262, 256, 280, 246, 7);
  {
    m.st = S(0x55585a, M_PLAIN, .8f);
    m.cyl({1266, 246, 268}, {1266, 247.2f, 268}, 8, 8, nr ? 28 : 8);
    if (nr) {
      m.st = S(0xf2c21a, M_PLAIN, .6f);
      hoop({1266, 247.25f, 268}, {1, 0, 0}, {0, 0, 1}, 6.6f, .12f, 32);
      for (float x : {-1.6f, 1.6f}) m.box({1266 + x, 247.24f, 268}, {.3f, .03f, 2.4f});
      m.box({1266, 247.24f, 268}, {1.4f, .03f, .3f});
    }
  }
  if (nr) {
    bed({1173.4f, C, 249}, {1175.4f, C + .5f, 262}, "Planter Ledge", 3, .2f);
    bed({1292, C, 249}, {1294, C + .5f, 262}, "Planter Ledge", 4, .2f);
    flag({1180, C, 241}, 9, tFlags[5], .2f);
    flag({1287, C, 241}, 9, tFlags[9], .2f);
  }
  overpass(292, 304);
}

// ---- the gatehouse: an ornate tower sitting astride Park Avenue, traffic running through its base ----
void Kit::East::gate(const Block &b) {
  street(b);
  const bool west = b.i == AMAD;
  const float cx = 1144, z0 = 90, z1 = 138, H = 62;
  Finish st = S(0xc2b28e, M_STONE, .75f, 0, .9f), dk = S(0xa89a78, M_STONE, .8f, 0, 1), f = face(0xc2b28e, 1);
  auto X = [&](float u) { return west ? cx - u : cx + u; };
  for (float z : {z1, z0}) {  // both street fronts: a carriage arch, a footway arch, then shops
    bool so = z == z1;
    float a = std::min(X(0), X(48)), e = std::max(X(0), X(48));
    MB w = so ? fr({a, z}, {e, z}, 0) : fr({e, z}, {a, z}, 0);
    auto lx = [&](float u) {
      float x = X(u);
      return so ? x - a : e - x;
    };
    auto rng = [&](float u, float v) {
      float p = lx(u), q = lx(v);
      return vec2{std::min(p, q), std::max(p, q)};
    };
    vec2 r1 = rng(0, 11.4f), r2 = rng(11.4f, 16), r3 = rng(16, 48);
    arched(w, r1.x, r1.y, 0, 11, {lx(5.9f), 4.7f, 0, 5.4f, 3.6f}, 24, st, dk);
    arched(w, r2.x, r2.y, 0, 11, {lx(13.8f), 1.6f, 0, 4.2f, 1.6f}, 24, st, dk);
    archTrim(w, {lx(5.9f), 4.7f, 0, 5.4f, 3.6f}, .7f, .4f, st);
    archTrim(w, {lx(13.8f), 1.6f, 0, 4.2f, 1.6f}, .4f, .3f, st);
    vec3 s0 = xform(w.X, {r3.x, 0, 0}), s1 = xform(w.X, {r3.y, 0, 0});
    shopRow({s0.x, z}, {s1.x, z}, C, 6.8f, 0xb8a884, so ? 19 : 23);
    w.st = st;
    w.quad({r3.x, 6.8f, 0}, {r3.y, 6.8f, 0}, {r3.y, 11, 0}, {r3.x, 11, 0});
    wall({so ? a : e, z}, {so ? e : a, z}, 11, H, f, 5, 10.2f);
    if (nr) {
      for (int i = 0; i < 5; i++) {
        float x = lx(17 + i * 7.6f);
        w.st = st;
        w.bbox({x - .6f, 7, 0}, {x + .6f, H - 4, .5f}, 16);
      }
      w.st = gold();
      w.box({lx(5.9f), 10, .3f}, {1.2f, .8f, .4f});
    }
  }
  {
    vec2 o0{X(48), west ? z0 : z1}, o1{X(48), west ? z1 : z0};
    wall(o0, o1, C, H, f, 9, 0);
  }
  Poly base = rc(std::min(X(0), X(48)), std::max(X(0), X(48)), z0, z1);
  lid(base, H, roofing());
  if (nr) {
    auto bx = [&](float u, float v, float y0, float y1) { k.solidBox({std::min(X(u), X(v)), y0, z0}, {std::max(X(u), X(v)), y1, z1}, SF_CONCRETE); };
    bx(0, 1.2f, 0, H);
    bx(10.6f, 12.2f, 0, H);
    bx(15.4f, 48, 0, H);
    bx(1.2f, 10.6f, 8.6f, H);
    bx(12.2f, 15.4f, 5.6f, H);
    for (float z = z0 + 5; z < z1; z += 7.6f) {
      m.st = lit(0xffd9a0, .4f);
      vec3 q{X(5.9f), 8.86f, z};
      m.box(q, {.5f, .05f, .5f});
    }
  }
  for (float z : {z0, z1}) {
    bool so = z == z1;
    vec2 a{std::min(X(0), X(48)), z}, e{std::max(X(0), X(48)), z};
    if (!so) std::swap(a, e);
    MB w = fr(a, e, 0);
    w.st = st;
    w.bbox({0, 10.6f, 0}, {48, 11.4f, .6f}, 16 | 3);
    w.bbox({-.3f, H - 2.6f, 0}, {48.3f, H - .4f, 1.3f}, 16);
    w.bbox({0, H - .4f, -.3f}, {48, H + 1.2f, .2f}, 16);
    if (nr)
      for (int i = 0; i < 48; i++) w.bbox({i + .25f, H - 3.1f, 0}, {i + .75f, H - 2.6f, .8f}, 16);
  }
  if (west) {
    Poly t = rc(cx - 25, cx + 25, 95, 133);
    prism(t, H, 150, f, 13, H - 11 + 10.2f);
    if (nr) {
      ribs(t, H, 146, 6.4f, 1, .5f, st);
      parapet(t, 150, 1.6f, st);
    }
    cornice(t, 144, 4, 1.6f, st);
    for (vec2 q : t) {
      m.st = st;
      m.bbox({q.x - 2.4f, 138, q.y - 2.4f}, {q.x + 2.4f, 155, q.y + 2.4f}, 4);
      cone(rc(q.x - 2.4f, q.x + 2.4f, q.y - 2.4f, q.y + 2.4f), 155, {q.x, 161, q.y}, verdigris());
    }
    hip(cx - 22, cx + 22, 98, 130, 151, 172, 17, verdigris(.92f), 11.5f);
    if (nr)
      for (int r2 = 0; r2 < 3; r2++)
        for (int i = 0; i < 5 - r2; i++)
          for (float e : {-1.f, 1.f}) {
            float u = (r2 + .45f) / 3.4f, y = 151 + u * 21, z = 114 + e * (16 - 11.5f * u), x = cx + (i - (4 - r2) * .5f) * 7;
            m.st = gold();
            m.bbox({x - .8f, y, z - .9f}, {x + .8f, y + 1.9f, z + .9f});
            m.st = dark();
            m.bbox({x - .5f, y + .3f, z - .95f}, {x + .5f, y + 1.5f, z + .95f});
          }
    Poly l = ngon(cx, 114, 4.4f, 8, PI / 8);
    prism(l, 172, 174, st, 0, -1, false);
    for (int i = 0; i < 8; i++) column({cx + cosf(TAU * i / 8 + .39f) * 3.8f, 174, 114 + sinf(TAU * i / 8 + .39f) * 3.8f}, 6, .42f, gold());
    m.st = lit(0xffc860, .3f);
    m.cyl({cx, 174, 114}, {cx, 180, 114}, 2.2f, 2.2f, nr ? 12 : 6);
    prism(ngon(cx, 114, 4.7f, 8, PI / 8), 180, 181.2f, gold(), 0, -1, false);
    m.st = gold();
    m.ball({cx, 181.2f, 114}, {3.7f, 4.4f, 3.7f}, nr ? 16 : 8, nr ? 9 : 5);
    m.cyl({cx, 185, 114}, {cx, 194, 114}, .5f, .04f, 8);
    for (float e : {-1.f, 1.f}) {
      MB w = e > 0 ? fr({cx - 6, z1}, {cx + 6, z1}, 11) : fr({cx + 6, z0}, {cx - 6, z0}, 11);
      w.st = st;
      w.bbox({0, .6f, 0}, {12, 1.6f, 1.8f}, 16);
      w.st = gold();
      w.cyl({6, 4.6f, 0}, {6, 4.6f, .8f}, 2.6f, 2.6f, nr ? 28 : 10);
      decal(w, {3.7f, 2.3f, .84f}, {4.6f, 0, 0}, {0, 4.6f, 0}, tClock, .06f);
      for (float x : {2.2f, 9.8f}) figure(xform(w.X, {x, 1.6f, 1}), e > 0 ? PI / 2 : -PI / 2, 2.4f, S(0xb8a884, M_STONE, .8f), seated(), true);
    }
    plain(981, 1015, 87.5f, 140.5f, 88, 0xb0a48c, 2, 0xc8bca2, 81, 13);
    plain(1017, 1054, 87.5f, 140.5f, 118, 0x8a5a44, 7, 0xc8bca2, 85, 5, 70, 5);
    plain(1056, 1094, 87.5f, 140.5f, 76, 0xb8aa8c, 1, 0xc8bca2, 89, 5);
  } else {
    plain(1194, 1230, 87.5f, 140.5f, 84, 0xb8aa8c, 1, 0xc8bca2, 91, 5);
    plain(1232, 1268, 87.5f, 140.5f, 132, 0x9a9488, 4, 0xa8a298, 93, 5);
    plain(1270, 1307, 87.5f, 140.5f, 66, 0x7a4636, 7, 0xc8bca2, 97, 7);
  }
}

// ---- the steel-crowned tower, 319 m to the tip of its needle ----
void Kit::East::crown(const Block &b) {
  street(b);
  const float cx = 1363, cz = 340.5f;
  Finish br = face(0xc6c2b8, 1), st = S(0xcac6bc, M_STONE, .7f, 0, .5f), bk = S(0x18191c, M_STONE, .18f, 0, 1), sl = steel();
  Poly a = rc(1333, 1393, 315.5f, 365.5f);
  shopRow(a[1], a[2], C, 5.1f, 0x24262a, 31, 3);
  shopRow(a[2], a[3], C, 5.1f, 0x24262a, 37, 3);
  for (int i : {0, 3}) {
    float L = len(a[(i + 1) & 3] - a[i]), c = L * .5f;
    MB w = fr(a[i], a[(i + 1) & 3], C);
    vec2 p0 = a[i], d = norm(a[(i + 1) & 3] - a[i]);
    shopRow(p0, p0 + d * (c - 6), C, 5.1f, 0x24262a, 41 + i, 1);
    shopRow(p0 + d * (c + 6), a[(i + 1) & 3], C, 5.1f, 0x24262a, 47 + i, 2);
    // black granite portal three storeys tall with a nickel fan over the doors
    w.st = bk;
    w.quad({c - 6, 0, .06f}, {c + 6, 0, .06f}, {c + 6, 14, .06f}, {c - 6, 14, .06f});
    w.bbox({c - 6, 0, -.2f}, {c - 3.6f, 14.6f, .9f}, 16);
    w.bbox({c + 3.6f, 0, -.2f}, {c + 6, 14.6f, .9f}, 16);
    w.bbox({c - 6, 13, -.2f}, {c + 6, 15.4f, 1.0f}, 16);
    decal(w, {c - 3.6f, 3.4f, .1f}, {7.2f, 0, 0}, {0, 9.7f, 0}, tDeco, .04f);
    for (int j = 0; j < 3; j++) decal(w, {c - 3.5f + j * 2.35f, 0, .1f}, {2.3f, 0, 0}, {0, 3.3f, 0}, tEntry, .03f);
    if (nr) {
      w.st = sl;
      w.bbox({c - 3.8f, 3.25f, -.1f}, {c + 3.8f, 3.5f, 1.8f});
      w.st = lit(0xffe2b0, .3f);
      for (int j = 0; j < 5; j++) w.box({c - 3 + j * 1.5f, 3.23f, 1}, {.3f, .02f, .2f});
      w.st = sl;
      for (int j = -3; j <= 3; j++) w.bbox({c + j * 1.0f - .05f, 3.5f, .1f}, {c + j * 1.0f + .05f, 13 - fabsf(j * 1.0f), .3f}, 16);
    }
  }
  std::vector<Tier> t = {{a, 62}, {rc(1338, 1388, 319.5f, 361.5f), 96}, {rc(cx - 16, cx + 16, cz - 16, cz + 16), 205}};
  solidP(a, 0, C + 5.1f);
  tower(t, C + 5.1f, br, st, 5, 6.4f, 1.2f, .45f, 6.8f);
  for (auto &q : t) cornice(q.p, q.y1 - 1.6f, 1.6f, .6f, st, false);
  // brickwork motor-car frieze, its winged caps at the corners, and the eagles further up
  const Poly &s = t[2].p;
  for (int i = 0; i < 4; i++) {
    MB w = fr(s[i], s[(i + 1) & 3], 0);
    decal(w, {.4f, 121, .5f}, {31.2f, 0, 0}, {0, 3, 0}, tFrieze);
    if (nr) {
      w.st = S(0x55585c, M_STONE, .7f);
      for (float y : {120.4f, 124.2f, 196.f, 199.f}) w.bbox({0, y, 0}, {32, y + .5f, .6f}, 16);
    }
  }
  for (int i = 0; i < 4; i++) {
    vec3 c{s[i].x, 0, s[i].y}, d = norm(vec3{s[i].x - cx, 0, s[i].y - cz});
    MB w = k.mb();
    w.X = mAt(c + vec3{0, 126, 0}, atan2f(d.z, d.x));
    w.st = sl;
    if (nr) {
      lathe(w, {.6f, 0, 0}, {0, 1, 0}, {{1.3f, 0}, {1.3f, .4f}, {.7f, 1}, {1.0f, 2.2f}, {.5f, 3}, {.2f, 4.4f}, {0, 4.6f}}, 12);
      for (float e : {-1.f, 1.f})
        for (int j = 0; j < 4; j++)
          w.quad({.4f, 1 + j * .7f, e * .7f}, {-1.4f - j * .5f, 1.6f + j * .9f, e * (2.4f + j * .4f)}, {-1.4f - j * .5f, 2.3f + j * .9f, e * (2.4f + j * .4f)},
                 {.4f, 1.7f + j * .7f, e * .7f});
    }
    w.X = mAt(c + vec3{0, 203.4f, 0}, atan2f(d.z, d.x));
    w.st = sl;
    auto R = [&](float x, float y, float h, float z) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, z}, sl.col, sl.mat, sl.rough}; };
    Ring g[] = {R(-1, .2f, 1.5f, 1.3f),   R(1.6f, .5f, 1.2f, 1.0f), R(3.0f, 1.0f, .9f, .75f),
                R(4.0f, 1.2f, .75f, .6f), R(4.8f, .8f, .35f, .25f), R(5.1f, .25f, .08f, .06f)};
    w.loft(g, 6, nr ? 10 : 5);
  }
  // seven nested vaults, each with its fan of triangular windows
  const float W[] = {15.2f, 12.9f, 10.7f, 8.6f, 6.6f, 4.7f, 3.0f}, Y[] = {225, 238, 249.5f, 259.5f, 268, 275.5f, 282};
  float y0 = 205;
  int nt[] = {11, 11, 9, 9, 7, 5, 3};
  for (int i = 0; i < 7; i++) {
    float w = W[i], rise = w * 1.18f, sp = Y[i] - rise;
    int seg = nr ? 20 : 8;
    Poly q = rc(cx - w, cx + w, cz - w, cz + w);
    for (int f = 0; f < 4; f++) {
      MB g = fr(q[f], q[(f + 1) & 3], 0);
      g.st = sl;
      for (int j = 0; j < seg; j++) {
        vec2 u = arcAt((float)j / seg, w, rise, false), v = arcAt((j + 1.f) / seg, w, rise, false);
        g.st = sl;
        g.quad({w + u.x, y0, 0}, {w + v.x, y0, 0}, {w + v.x, sp + v.y, 0}, {w + u.x, sp + u.y, 0});
        auto n = [&](vec2 e) { return norm(vec3{e.x / (w * w), e.y / (rise * rise), 0}); };
        uint32_t id = g.vert({w + u.x, sp + u.y, 0}, n(u), {0, 0});
        g.vert({w + v.x, sp + v.y, 0}, n(v), {1, 0});
        g.vert({w + v.x, sp + v.y, -w}, n(v), {1, w});
        g.vert({w + u.x, sp + u.y, -w}, n(u), {0, w});
        g.tri(id, id + 1, id + 2);
        g.tri(id, id + 2, id + 3);
      }
      int N = nt[i];
      for (int j = 0; j < N; j++) {
        float s1 = (j + .5f) / N;
        vec2 e = arcAt(s1, w, rise, false), t2 = norm(arcAt(s1 + .01f, w, rise, false) - arcAt(s1 - .01f, w, rise, false));
        float hw = w * 1.15f / N, r0 = i == 6 ? .35f : .70f;
        vec3 o{w, sp, .07f}, A = o + vec3{e.x, e.y, 0} * .95f, B = o + vec3{e.x, e.y, 0} * r0;
        vec3 T{t2.x * hw, t2.y * hw, 0};
        g.st = S(rgb(0xfff0cc) * .34f, M_GLOW, .5f, .85f);
        uint32_t id = g.vert(A, {0, 0, 1}, {0, 0});
        g.vert(B - T, {0, 0, 1}, {0, 0});
        g.vert(B + T, {0, 0, 1}, {0, 0});
        g.tri(id, id + 1, id + 2);
        if (nr) {
          g.st = S(0x9aa0a8, M_METAL, .3f, 0, .7f);
          for (float e2 : {-1.f, 1.f}) {
            vec3 p0 = B + T * (e2 * 1.12f), p1 = A, sd = norm(vec3{-(p1.y - p0.y), p1.x - p0.x, 0}) * .16f;
            g.quad(p0 - sd + vec3{0, 0, .1f}, p0 + sd + vec3{0, 0, .1f}, p1 + sd + vec3{0, 0, .1f}, p1 - sd + vec3{0, 0, .1f});
          }
        }
      }
      if (nr) archTrim(g, {w, w - .3f, y0, sp, rise - .3f}, .45f, .3f, sl, false);
    }
    y0 = i < 6 ? Y[i + 1] - W[i + 1] * 1.18f - 6 : 0;
    y0 = std::max(y0, 205.f);
  }
  m.st = sl;
  m.cyl({cx, 279, cz}, {cx, 290, cz}, 2.1f, 1.0f, 8, false);
  m.cyl({cx, 290, cz}, {cx, 319, cz}, 1.0f, .05f, 8, false);
  plain(1395, 1439, 315.5f, 365.5f, 132, 0x9a8a74, 1, 0xc8bca2, 101, 5);
  plain(1441, 1483, 315.5f, 365.5f, 98, 0x7a4636, 7, 0xc8bca2, 103, 7);
}

// ---- the silver tower on stilts with its sloping top, a court cut into its corner, the angular church, the market hall ----
void Kit::East::slant(const Block &b) {
  street(b);
  const float x0 = 1339, x1 = 1387, z0 = -518, z1 = -470, cx = 1363, cz = -494, U = 35, H = 231, T = C + 6 * .17f;
  Finish al = S(0xd0d4d8, M_METAL, .35f, 0, .5f), cw = curtain(0xc8ccd0, 2), gr = S(0xa89a92, M_STONE, .5f, 0, 1);
  Poly p = rc(x0, x1, z0, z1);
  wall(p[0], p[1], U, H, cw, 1);
  wall(p[2], p[3], U, H + 48, cw, 5);
  for (int i : {1, 3}) {
    wall(p[i], p[(i + 1) & 3], U, H, cw, 9 + i);
    float x = p[i].x, s = i == 1 ? 1 : -1;
    m.st = cw;
    uint32_t v = m.vert({x, H, z1}, {s, 0, 0}, {640, H});
    m.vert({x, H, z0}, {s, 0, 0}, {640 + 48, H});
    m.vert({x, H + 48, z0}, {s, 0, 0}, {640 + 48, H + 48});
    m.tri(v, v + 1, v + 2);
  }
  m.st = al;
  m.quad({x0, H, z1}, {x1, H, z1}, {x1, H + 48, z0}, {x0, H + 48, z0});
  if (nr) {
    for (int i = 1; i < 16; i++) {
      float x = x0 + i * 3;
      m.quad({x - .1f, H + .15f, z1}, {x + .1f, H + .15f, z1}, {x + .1f, H + 48.15f, z0}, {x - .1f, H + 48.15f, z0});
    }
    solidP(p, U, H);
    k.solid(SOL_WEDGE, {cx, 0, cz}, {24, 0, 24}, -PI / 2, U, H, H + 48, SF_METAL);
  }
  m.st = S(0x8a8e92, M_METAL, .5f, 0, .3f);
  m.quad({x0, U, z0}, {x1, U, z0}, {x1, U, z1}, {x0, U, z1});
  for (float y : {U, U + 5}) course(p, y - .3f, .9f, .25f, al);
  for (vec2 q : {vec2{cx, z1 + 2.5f}, vec2{cx, z0 - 2.5f}, vec2{x0 + 2.5f, cz}, vec2{x1 - 2.5f, cz}}) {
    bool ns = fabsf(q.x - cx) < 1;
    float zz = ns ? clampf(q.y, z0 + 2.5f, z1 - 2.5f) : q.y;
    box({q.x - (ns ? 3.6f : 2.5f), 0, zz - (ns ? 2.5f : 3.6f)}, {q.x + (ns ? 3.6f : 2.5f), U, zz + (ns ? 2.5f : 3.6f)}, al, SF_METAL, false, 12);
    if (nr)
      for (float y = 6; y < U; y += 3.9f) {
        m.st = S(0x9a9ea2, M_METAL, .4f, 0, .4f);
        m.bbox({q.x - (ns ? 3.64f : 2.54f), y, zz - (ns ? 2.54f : 3.64f)}, {q.x + (ns ? 3.64f : 2.54f), y + .08f, zz + (ns ? 2.54f : 3.64f)}, 12);
      }
  }
  Poly core = cham(cx - 9, cx + 9, cz - 8, cz + 8, 3);
  solidP(core, 0, U);
  for (int i = 0; i < 8; i++)
    if (nr && i % 2 == 0)
      lobby(core[i], core[(i + 1) & 7], T, 6, al, i, false);
    else
      wall(core[i], core[(i + 1) & 7], C, T + 6, S(0x3a3e40, M_METAL, .3f, 0, .5f));
  walls(core, T + 6, U, al);
  if (nr)
    for (float x = x0 + 4; x < x1; x += 8)
      for (float z = z0 + 4; z < z1; z += 8) {
        m.st = lit(0xfff0d8, .35f);
        m.box({x, U - .06f, z}, {1.1f, .05f, .25f});
      }
  // raised terrace round a court at pavement level: steps, hubbas, a cascade and long brick ledges
  auto deck = [&](float a, float c, float d, float e) {
    paving(a, c, d, e, T, S(0xa8786a, M_PAVER, .8f));
    if (nr) k.solidBox({a, 0, d}, {c, T, e}, SF_CONCRETE);
    for (int i = 0; i < 4; i++) {
      Poly q = rc(a, c, d, e);
      wall(q[i], q[(i + 1) & 3], C, T, gr);
    }
  };
  deck(1333, 1393, -520.5f, -489.6f);
  deck(1357.6f, 1393, -489.6f, -467.5f);
  paving(1333, 1357.6f, -489.6f, -467.5f, C + .012f, S(0xa8786a, M_PAVER, .8f));
  stairs({1355.2f, C, -480}, 0, 9, 6, .17f, .40f, gr, 1, 2);
  stairs({1346, C, -487.2f}, -PI / 2, 8, 6, .17f, .40f, gr, 1, 1);
  stairs({1375, C, -466.1f}, -PI / 2, 14, 6, .17f, .34f, gr, 0, 2);
  if (nr) {
    k.rail({{1357.6f, T, -474.8f}, {1357.6f, T, -467.5f}}, SF_CONCRETE, "Court Ledge");
    k.rail({{1333, T, -489.6f}, {1341.4f, T, -489.6f}}, SF_CONCRETE, "Court Ledge");
  }
  ledge({1336, C, -486.6f}, {1340, C + .46f, -485.6f}, "Court Ledge", 0x8a5a4a);
  ledge({1343, C, -471.5f}, {1352, C + .40f, -470.5f}, "Court Ledge", 0x8a5a4a);
  slope({1337.4f, C, -478}, 0, 3, 3.2f, .7f, S(0xb8a89c, M_STONE, .5f, 0, 1));
  slope({1343.4f, C, -478}, PI, 3, 3.2f, .7f, S(0xb8a89c, M_STONE, .5f, 0, 1));
  for (int i = 0; i < 5; i++) {
    float z = -484 - i * .5f;
    m.st = gr;
    box({1350.8f, C, z - .5f}, {1354.6f, C + .24f + i * .22f, z}, gr, SF_CONCRETE, true);
    m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
    m.quad({1351, C + .25f + i * .22f, z - .02f}, {1354.4f, C + .25f + i * .22f, z - .02f}, {1354.4f, C + .25f + i * .22f, z - .48f},
           {1351, C + .25f + i * .22f, z - .48f});
  }
  if (nr) {
    for (int i = 0; i < 4; i++) umbrella({1376 + i * 4.2f, T, -486.5f - 3 * (i & 1)}, i & 1 ? 0xe8e4d8 : 0x7a1420);
    for (float x : {1360.f, 1390.f}) lantern({x, T, -468.6f});
  }
  // the church: a granite rock split by a tall window
  {
    vec2 q[4] = {{1335, -502}, {1354, -502}, {1354, -519}, {1335, -519}};
    float h[4] = {13, 20, 27, 18};
    Finish f = S(0x8d8680, M_STONE, .8f, 0, 1);
    for (int i = 0; i < 4; i++) {
      vec2 a = q[i], c = q[(i + 1) & 3];
      m.st = f;
      m.quad({a.x, C, a.y}, {c.x, C, c.y}, {c.x, h[(i + 1) & 3], c.y}, {a.x, h[i], a.y});
    }
    m.st = S(0x77706a, M_STONE, .8f, 0, 1);
    m.quad({q[0].x, h[0], q[0].y}, {q[1].x, h[1], q[1].y}, {q[2].x, h[2], q[2].y}, {q[3].x, h[3], q[3].y});
    solidP(rc(1335, 1354, -519, -502), 0, 17);
    for (int i : {0, 3}) {
      MB w = fr(q[i], q[(i + 1) & 3], T);
      float L = len(q[(i + 1) & 3] - q[i]);
      w.st = curtain(0x3a4a50, 1);
      w.quadUV({L * .5f - .8f, 0, .05f}, {L * .5f + .8f, 0, .05f}, {L * .5f + .8f, 13.4f, .05f}, {L * .5f - .8f, 12.6f, .05f}, {0, 0, 1.6f, 13});
      w.st = al;
      if (nr)
        for (float e : {-.95f, .85f}) w.bbox({L * .5f + e, 0, 0}, {L * .5f + e + .1f, 13, .3f}, 16);
      decal(w, {L * .5f + 1.6f, .05f, .05f}, {2, 0, 0}, {0, 2.8f, 0}, tEntry);
    }
    if (nr) {
      m.st = steel();
      m.box({1337, 22, -516}, {.09f, 5, .09f});
      m.box({1337, 25, -516}, {.09f, .09f, 1.1f});
    }
  }
  // the market hall steps back like a staircase
  {
    Poly a = rc(1395, 1483, -520.5f, -467.5f);
    shopRow(a[0], a[1], C, 5.1f, 0x9aa0a4, 51, 2);
    shopRow(a[1], a[2], C, 5.1f, 0x9aa0a4, 57, 3);
    shopRow(a[2], a[3], C, 5.1f, 0x9aa0a4, 61, 1);
    wall(a[3], a[0], C, C + 5.1f, al);
    solidP(a, 0, C + 5.1f);
    tower({{a, 14}, {rc(1400, 1483, -515.5f, -472.5f), 20}, {rc(1405, 1483, -510.5f, -477.5f), 26}, {rc(1410, 1483, -505, -483), 32}}, C + 5.1f, cw, al, 23);
    MB w = fr(a[0], a[1], 0);
    decal(w, {30, 6.2f, .3f}, {20, 0, 0}, {0, 3.5f, 0}, tMarket, .1f);
    MB e = fr(a[3], a[0], 0);
    decal(e, {14, 6.4f, .3f}, {24, 0, 0}, {0, 3.8f, 0}, tCiti, .1f);
    plant(1420, 1475, -503, -486, 32, 12);
  }
}

// ---- two slabs across Park Avenue: green glass over an open courtyard, and bronze behind a fountain plaza ----
void Kit::East::lever(const Block &b) {
  street(b);
  if (b.n == 53) {
    const float x0 = 1160, x1 = 1216, z0 = -520.5f, z1 = -467.5f, cx0 = 1171, cx1 = 1203, cz0 = -499, cz1 = -478;
    Finish st = steel(), gl = curtain(0x2f6a5c, 4);
    Poly o = rc(x0, x1, z0, z1), in = rc(cx0, cx1, cz0, cz1);
    walls(o, 4.2f, 9.2f, gl, 3, 0);
    for (int i = 0; i < 4; i++) wall(in[(i + 1) & 3], in[i], 4.2f, 9.2f, gl, 7 + i, 0);
    course(o, 4, .5f, .2f, st);
    course(o, 9, .7f, .2f, st);
    auto ring = [&](float y, Finish f) {
      paving(x0, x1, z0, cz0, y, f);
      paving(x0, x1, cz1, z1, y, f);
      paving(x0, cx0, cz0, cz1, y, f);
      paving(cx1, x1, cz0, cz1, y, f);
    };
    ring(4.2f, S(0xe8e4d8, M_PLAIN, .8f, .03f));
    ring(9.2f, S(0x6a7a4a, M_ROOF, .95f));
    if (nr) {
      for (vec4 q : {vec4{x0, x1, z0, cz0}, vec4{x0, x1, cz1, z1}, vec4{x0, cx0, cz0, cz1}, vec4{cx1, x1, cz0, cz1}})
        k.solidBox({q.x, 4.2f, q.z}, {q.y, 9.2f, q.w}, SF_CONCRETE);
      for (float x = x0 + 1; x < x1; x += 6.75f)
        for (float z = z0 + 1; z < z1; z += 6.4f) {
          if (x > cx0 && x < cx1 && z > cz0 && z < cz1) continue;
          if (x > 1181 && z < -500) continue;
          cyl({x, C, z}, 4.1f, .3f, .3f, 12, st, SF_METAL, false);
          if (x + 3 > cx0 && x + 3 < cx1 && z + 3 > cz0 && z + 3 < cz1) continue;
          m.st = lit(0xfff0d8, .3f);
          m.cyl({x + 3, 4.12f, z + 3}, {x + 3, 4.19f, z + 3}, .22f, .22f, 8);
        }
    }
    paving(x0, x1, z0, z1, C + .012f, S(0xc8c4b8, M_STONE, .5f, 0, 1));
    Poly lo = rc(1182, 1215, -519, -501.5f);
    for (int i = 0; i < 4; i++) lobby(lo[i], lo[(i + 1) & 3], C, 4.05f, st, i, false);
    solidP(lo, 0, 4.2f);
    Poly s = rc(1163, 1216, -519, -501.5f);
    tower({{s, 96}}, 9.2f, gl, S(0x3a5a50, M_METAL, .3f, 0, .6f), 11, 0);
    if (nr) {
      ribs(s, 9.2f, 92, 3.2f, .12f, .16f, st);
    }
    plant(1175, 1205, -516, -504, 96, 5);
    {
      MB w = fr(o[3], o[0], 0);
      decal(w, {17, 6.0f, .25f}, {14, 0, 0}, {0, 2.4f, 0}, tLyra, .1f);
    }
    bed({1176, C, -494}, {1189, C + .55f, -490.4f}, "Lyra Planter", 31, .5f, .5f, 0xb8b4ac);
    ledge({1176, C, -486}, {1186, C + .42f, -484.8f}, "Lyra Ledge", 0x2a2c30);
    ledge({1191, C, -486}, {1199, C + .55f, -484.8f}, "Lyra Ledge", 0x2a2c30);
    shrub({1182.5f, C + .5f, -492.2f}, 7.5f, 0xd8a02a, 5, 220);
    shrub({1196, C, -492}, 6, 0xc8552a, 6, 160);
    if (nr)
      for (float z : {-494.f, -491.f}) bench_(1200, z, PI / 2);
    {
      m.st = S(0xe8e6e0, M_STONE, .3f, 0, 0);
      hoop({1165.6f, C + 2, -472}, {1, 0, 0}, {0, 1, 0}, 1.4f, .5f, 26);
      box({1164.6f, C, -473}, {1166.6f, C + .3f, -471}, granite());
    }
    plain(1218, 1262, z0, z1, 110, 0x8a8a84, 4, 0xa8a298, 111, 5);
    plain(1264, 1307, z0, z1, 78, 0xb8aa8c, 1, 0xc8bca2, 113, 7);
  } else {
    const float T = C + .51f, x0 = 1190, x1 = 1216, z0 = -440, z1 = -396, H = 157;
    Finish br = S(0x4a3826, M_METAL, .35f, 0, .5f), pk = S(0xb8a8a0, M_STONE, .5f, 0, 1);
    Poly s = rc(x0, x1, z0, z1);
    lobby(s[3], s[0], T, 8, br, 3, false);
    lobby(s[0], s[1], T, 8, br, 4, false);
    lobby(s[2], s[3], T, 8, br, 5, false);
    wall(s[1], s[2], C, T + 8, br);
    solidP(s, 0, T + 8);
    prism(s, T + 8, H, curtain(0x4a3420, 1), 3);
    course(s, T + 7.6f, .8f, .25f, br);
    course(s, H - 7, 7.4f, .15f, br);
    if (nr) {
      ribs(s, T + 8, H - 6, 1.6f, .10f, .28f, br);
      for (int i : {0, 2, 3}) {
        float L = len(s[(i + 1) & 3] - s[i]);
        MB w = fr(s[i], s[(i + 1) & 3], T);
        w.st = br;
        int n = (int)(L / 8.6f);
        for (int j = 0; j <= n; j++) w.bbox({clampf(L * j / n, .5f, L - .5f) - .5f, 0, .05f}, {clampf(L * j / n, .5f, L - .5f) + .5f, 8, .7f}, 16);
      }
    }
    plant(x0 + 3, x1 - 3, z0 + 5, z1 - 5, H, 9);
    // pink granite plaza: three shallow steps, two pools with jets, long dark marble benches down the sides
    paving(1161.3f, x0, -443.5f, -392.5f, T, pk);
    if (nr) k.solidBox({1161.3f, 0, -443.5f}, {x0, T, -392.5f}, SF_CONCRETE);
    paving(x0, x1, z1, -392.5f, T, pk);
    paving(x0, x1, -443.5f, z0, T, pk);
    if (nr) {
      k.solidBox({x0, 0, z1}, {x1, T, -392.5f}, SF_CONCRETE);
      k.solidBox({x0, 0, -443.5f}, {x1, T, z0}, SF_CONCRETE);
    }
    walls(rc(1161.3f, x1, -443.5f, -392.5f), C, T, S(0x9a8a84, M_STONE, .6f, 0, 1));
    stairs({1160.2f, C, -418}, 0, 27, 3, .17f, .38f, pk, 0, 0);
    for (float e : {-1.f, 1.f}) {
      float a = e < 0 ? -440.5f : -405, c = a + 9.5f;
      pool({1166, T, a}, {1184, T + .30f, c}, "Plaza Pool", 0x6a625c, .6f);
      if (nr)
        for (int i = 0; i < 6; i++) jet({1171 + (i % 3) * 4.f, T + .22f, a + 3 + (i / 3) * 3.5f});
      box({1161.3f, T, e < 0 ? -443.5f : -393.5f}, {1188, T + .55f, e < 0 ? -442.5f : -392.5f}, S(0x2c4438, M_STONE, .2f, 0, 1), SF_CONCRETE, true, 4);
      if (nr)
        for (float z : {e < 0 ? -443.5f : -393.5f, e < 0 ? -442.5f : -392.5f})
          k.rail({{1161.3f, T + .55f, z}, {1188, T + .55f, z}}, SF_CONCRETE, "Green Marble");
      for (int i = 0; i < 3; i++) shrub({1192 + i * 8.f, T, e < 0 ? -441.8f : -394.2f}, 5.5f, i & 1 ? 0xd8a02a : 0xb8b43a, i + 60, 130);
    }
    if (nr) {
      ledge({1174, T, -423}, {1182, T + .45f, -422}, "Plaza Bench", 0x2c4438);
      ledge({1174, T, -414}, {1182, T + .45f, -413}, "Plaza Bench", 0x2c4438);
      flag({1163, T, -431.5f}, 10, tFlags[0], .4f);
      flag({1163, T, -404.5f}, 10, tFlags[5], .4f);
    }
    plain(1220, 1263, -444.5f, -391.5f, 88, 0x9a9488, 4, 0xa8a298, 121, 5);
    plain(1265, 1307, -444.5f, -391.5f, 124, 0x7a4a3a, 7, 0xc8bca2, 123, 7);
  }
}

// ---- the chateau hotel on its fountain square ----
void Kit::East::hotel(const Block &b) {
  street(b);
  const float x0 = 690, x1 = 738, z0 = -897.5f, z1 = -847.5f, H = 61.2f;
  Finish wh = face(0xd2cab6, 1), st = S(0xc8c0aa, M_STONE, .75f, 0, .8f), gr = verdigris(.95f);
  Poly p = rc(x0, x1, z0, z1);
  solidP(p, 0, H);
  walls(p, 11.9f, H, wh, 3, 10.2f);
  for (int i = 0; i < 4; i++) {
    MB w = fr(p[i], p[(i + 1) & 3], C);
    float L = len(p[(i + 1) & 3] - p[i]);
    int n = 8;
    for (int j = 0; j < n; j++) {
      float a = L * j / n, c = L * (j + 1) / n, mid = (a + c) * .5f;
      bool door = (i == 1 && (j == 3 || j == 4));
      if (!nr) {
        w.st = st;
        if (!j) w.quad({0, 0, 0}, {L, 0, 0}, {L, 11.8f, 0}, {0, 11.8f, 0});
        w.st = curtain(0x4a4030, 1);
        w.quad({mid - 1.7f, door ? 0 : 1.1f, .04f}, {mid + 1.7f, door ? 0 : 1.1f, .04f}, {mid + 1.7f, 5.8f, .04f}, {mid - 1.7f, 5.8f, .04f});
        continue;
      }
      Arch g{mid, 1.8f, door ? 0 : 1.1f, 4.4f, 1.8f};
      arched(w, a, c, 0, 7.4f, g, .7f, st, st);
      if (door)
        pane(w, g, -.7f, S({1, 1, 1}, M_SIGN, .5f, .02f), &tEntry);
      else
        pane(w, g, -.7f, curtain(0x4a4030, 1), nullptr, j * 20.f);
      archTrim(w, g, .35f, .2f, st);
      if (nr) {
        w.st = st;
        for (int q = 0; q < 5; q++) w.bbox({a, .9f + q * 1.3f, 0}, {a + 1.0f, 1.9f + q * 1.3f, .12f}, 16);
      }
      w.st = st;
      w.quad({a, 7.4f, 0}, {c, 7.4f, 0}, {c, 11.8f, 0}, {a, 11.8f, 0});
      w.st = curtain(0x4a4030, 1);
      w.quadUV({mid - 1.3f, 8.1f, .05f}, {mid + 1.3f, 8.1f, .05f}, {mid + 1.3f, 10.9f, .05f}, {mid - 1.3f, 10.9f, .05f}, {j * 9.f, 0, j * 9.f + 3.2f, 3.9f});
      if (nr) {
        w.st = st;
        w.bbox({mid - 1.7f, 7.5f, 0}, {mid + 1.7f, 7.8f, .7f}, 16);
        w.st = iron();
        for (int q = 0; q < 9; q++) w.box({mid - 1.6f + q * .4f, 8.2f, .62f}, {.02f, .4f, .02f});
        w.bbox({mid - 1.7f, 8.56f, .58f}, {mid + 1.7f, 8.62f, .66f});
      }
    }
  }
  cornice(p, 7.4f, .7f, .5f, st, false);
  cornice(p, 11.2f, 1.1f, .8f, st);
  course(p, 46, .7f, .4f, st);
  cornice(p, H - 2, 2.2f, 1.5f, st);
  // chateau roof: steep copper slopes, gables, dormers in two rows, chimneys, corner turrets under pointed caps
  hip(x0 + .5f, x1 - .5f, z0 + .5f, z1 - .5f, H, H + 15, 7, gr);
  if (nr) {
    m.st = S(0x5a8a78, M_METAL, .6f, 0, .2f);
    for (float x = x0 + 8; x < x1 - 7.5f; x += 1.1f)
      for (float z : {z0 + 7.5f, z1 - 7.5f}) m.box({x, H + 15.4f, z}, {.05f, .45f, .05f});
  }
  for (int i = 0; i < 4; i++) {
    MB w = fr(p[i], p[(i + 1) & 3], H);
    float L = len(p[(i + 1) & 3] - p[i]);
    gable(w, L * .5f - 8, L * .5f + 8, 0, 14, -.2f, st);
    w.st = curtain(0x4a4030, 1);
    w.quadUV({L * .5f - 3, 1, -.1f}, {L * .5f + 3, 1, -.1f}, {L * .5f + 3, 5.6f, -.1f}, {L * .5f - 3, 5.6f, -.1f}, {0, 0, 6.4f, 7.8f});
    w.st = gr;
    w.quad({L * .5f - 8, 0, -.2f}, {L * .5f, 14, -.2f}, {L * .5f, 14, -7}, {L * .5f - 8, 0, -7});
    w.quad({L * .5f, 14, -.2f}, {L * .5f + 8, 0, -.2f}, {L * .5f + 8, 0, -7}, {L * .5f, 14, -7});
    if (nr)
      for (int r2 = 0; r2 < 2; r2++)
        for (int j = 0; j < 8; j++) {
          float x = lerp(6.f, L - 6, j / 7.f);
          if (fabsf(x - L * .5f) < 9.2f - r2 * 3) continue;
          float y = 1.2f + r2 * 6, zz = -.5f - y * .467f;
          w.st = st;
          w.bbox({x - .9f, y, zz - 1.4f}, {x + .9f, y + 2.6f, zz + .5f}, 16);
          w.st = dark();
          w.quad({x - .55f, y + .4f, zz + .53f}, {x + .55f, y + .4f, zz + .53f}, {x + .55f, y + 2.2f, zz + .53f}, {x - .55f, y + 2.2f, zz + .53f});
          gable(w, x - 1.1f, x + 1.1f, y + 2.6f, 1.3f, zz + .55f, gr, false);
          w.st = gr;
          w.quad({x - 1.1f, y + 2.6f, zz + .55f}, {x, y + 3.9f, zz + .55f}, {x, y + 3.9f, zz - 2}, {x - 1.1f, y + 2.6f, zz - 2});
          w.quad({x, y + 3.9f, zz + .55f}, {x + 1.1f, y + 2.6f, zz + .55f}, {x + 1.1f, y + 2.6f, zz - 2}, {x, y + 3.9f, zz - 2});
        }
  }
  for (vec2 q : {vec2{x1 - 1.5f, z0 + 1.5f}, vec2{x1 - 1.5f, z1 - 1.5f}, vec2{x0 + 1.5f, z0 + 1.5f}, vec2{x0 + 1.5f, z1 - 1.5f}}) {
    Poly t = ngon(q.x, q.y, 4.6f, nr ? 14 : 8);
    walls(t, 11.9f, H + 5, wh, 3, 10.2f);
    m.st = st;
    m.cyl({q.x, 8, q.y}, {q.x, 11.9f, q.y}, 1.6f, 4.6f, nr ? 14 : 8);
    cornice(t, H + 3.6f, 1.6f, .7f, st, false);
    cone(ngon(q.x, q.y, 5.1f, nr ? 14 : 8), H + 5, {q.x, H + 19, q.y}, gr);
    m.st = gold();
    m.box({q.x, H + 19.8f, q.y}, {.1f, 1, .1f});
  }
  for (vec2 q : {vec2{702, -886}, vec2{726, -886}, vec2{702, -859}, vec2{726, -859}})
    box({q.x - 1, H + 8, q.y - 1.8f}, {q.x + 1, H + 19, q.y + 1.8f}, S(0xa87a5a, M_BRICK, .9f));
  {
    MB w = fr(p[1], p[2], C);
    w.st = S(0x7a1420, M_CLOTH, .85f);
    w.quad({19, 5.2f, 0}, {31, 5.2f, 0}, {31, 4.2f, 4.2f}, {19, 4.2f, 4.2f});
    decal(w, {19, 3.2f, 4.22f}, {12, 0, 0}, {0, 1.0f, 0}, tAwn, .05f);
    if (nr) {
      w.st = gold();
      for (float x : {19.2f, 25.f, 30.8f}) w.cyl({x, 0, 4.1f}, {x, 3.3f, 4.1f}, .06f, .06f, 8, false);
      w.st = S(0x8a1420, M_CLOTH, .9f);
      w.quad({22.6f, .02f, .1f}, {22.6f, .02f, 4.4f}, {27.4f, .02f, 4.4f}, {27.4f, .02f, .1f});
    }
    decal(w, {16, 12.6f, .3f}, {18, 0, 0}, {0, 2.5f, 0}, tHotel, .08f);
    if (nr)
      for (int i = 0; i < 4; i++) {
        vec3 q = xform(w.X, {13 + i * 8.f, 12.4f, .4f});
        flag(q, 5, tFlags[i * 3], .15f, 2.4f);
      }
  }
  // fountain square: five bowls stepping down from a bronze girl with a basket
  const vec3 f{760.5f, C, -872};
  Finish pv = S(0xb0a89c, M_STONE, .6f, 0, 1);
  paving(743, 779, z0, z1, C + .012f, pv);
  m.st = pv;
  auto bowl = [&](float y, float r, float h, float foot) {
    m.st = S(0xb8ae98, M_STONE, .7f, 0, .7f);
    lathe(m, f, {0, 1, 0},
          {{foot, y},
           {foot * 1.05f, y + h * .4f},
           {r * .7f, y + h * .75f},
           {r, y + h * .9f},
           {r, y + h * .9f},
           {r, y + h},
           {r, y + h},
           {r - .28f, y + h},
           {r - .28f, y + h},
           {r - .3f, y + h - .16f}},
          nr ? 40 : 14);
    m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
    m.cyl(f + vec3{0, y + h - .14f, 0}, f + vec3{0, y + h - .12f, 0}, r - .29f, r - .29f, nr ? 40 : 14);
    if (nr) {
      m.st = S(0xbfd8e0, M_WATER, .05f, .02f, .2f);
      for (int i = 0; i < 26; i++) {
        float a = TAU * i / 26;
        vec3 q = f + vec3{cosf(a) * (r - .02f), y + h - .04f, sinf(a) * (r - .02f)}, o{cosf(a) * .12f, 0, sinf(a) * .12f};
        m.cyl(q, q + o * 1.6f + vec3{0, -h - .25f, 0}, .012f, .025f, 4, false);
      }
    }
  };
  bowl(0, 8.2f, .55f, 7.9f);
  bowl(.5f, 5.6f, .8f, 3.6f);
  bowl(1.3f, 3.9f, .9f, 2.0f);
  bowl(2.2f, 2.6f, .9f, 1.2f);
  bowl(3.1f, 1.6f, .8f, .7f);
  if (nr) {
    k.solid(SOL_CYL, f, {8.2f, 0, 8.2f}, 0, 0, C + .55f, C + .55f, SF_CONCRETE, true);
    k.solid(SOL_CYL, f, {5.6f, 0, 5.6f}, 0, 0, C + 1.3f, C + 1.3f, SF_CONCRETE);
    k.solid(SOL_CYL, f, {2.6f, 0, 2.6f}, 0, 0, C + 4, C + 4, SF_CONCRETE);
    std::vector<vec3> r;
    for (int i = 0; i <= 28; i++) {
      float a = TAU * i / 28;
      r.push_back(f + vec3{cosf(a) * 8.15f, .56f, sinf(a) * 8.15f});
    }
    k.rail(r, SF_CONCRETE, "Fountain Rim");
    for (int i = 0; i < 4; i++) {
      float a = TAU * i / 4 + .7f;
      jet(f + vec3{cosf(a) * 4.6f, 1.2f, sinf(a) * 4.6f});
    }
    jet(f + vec3{0, 3.9f, 0});
  }
  cyl(f + vec3{0, 3.8f, 0}, .5f, .6f, .5f, 12, bronze());
  figure(f + vec3{0, 4.3f, 0}, 0, 1.25f, bronze(),
         {{0, .95f, 0},
          {.05f, 1.33f, .02f},
          {.12f, 1.63f, .06f},
          {.46f, 1.02f, -.20f},
          {.18f, 1.08f, -.34f},
          {.46f, 1.02f, .20f},
          {.18f, 1.10f, .34f},
          {.08f, .52f, -.10f},
          {0, .05f, -.12f},
          {.14f, .56f, .12f},
          {-.12f, .14f, .14f}},
         true);
  m.st = bronze();
  m.cyl(f + vec3{.58f, 5.48f, 0}, f + vec3{.58f, 5.76f, 0}, .2f, .34f, 10);
  for (float e : {-1.f, 1.f}) stairs({760.5f, C, -872 + e * 12.2f}, -e * PI / 2, 14, 3, .15f, .45f, pv, 0, 0);
  for (float e : {-1.f, 1.f}) {
    bed({745, C, -872 + e * 20 - 1.4f}, {755, C + .5f, -872 + e * 20 + 1.4f}, "Square Planter", 7 + (int)e, .6f, .4f);
    bed({766, C, -872 + e * 20 - 1.4f}, {776, C + .5f, -872 + e * 20 + 1.4f}, "Square Planter", 9 + (int)e, .6f, .4f);
    shrub({750, C + .4f, -872 + e * 20}, 6, 0xd8a02a, 71, 150);
    shrub({771, C + .4f, -872 + e * 20}, 6, 0xc8b43a, 72, 150);
    for (float x : {746.f, 760.5f, 775.f}) lantern({x, C, -872 + e * 15.4f});
    if (nr)
      for (float x : {749.f, 772.f}) bench_(x, -872 + e * 15.4f, e > 0 ? PI : 0);
  }
  if (nr)
    for (int i = 0; i < 3; i++) carriage({700 + i * 11.f, 0, -904.2f}, PI, i);
  plain(629, 657, z0, z1, 112, 0xb8a888, 1, 0xc8bca2, 131, 13);
  plain(659, 688, z0, z1, 84, 0xa89880, 2, 0xc8bca2, 133, 5);
}

void Kit::East::carriage(vec3 p, float yaw, int seed) {
  static const unsigned hc[] = {0x4a3020, 0xb8b0a4, 0x241a14}, cc[] = {0xf0ece0, 0x6a1420, 0x1a3a2a};
  horse(p + yawDir(yaw) * 2.4f, yaw, 1.05f, S(hc[seed % 3], M_PLAIN, .7f));
  MB w = k.mb();
  w.X = mAt(p, yaw);
  w.st = S(cc[seed % 3], M_CARPAINT, .35f);
  w.bbox({-2.0f, .62f, -.62f}, {-.2f, .72f, .62f});
  for (float z : {-.62f, .58f}) w.bbox({-1.9f, .72f, z}, {-.3f, 1.12f, z + .04f});
  w.bbox({-2.0f, .72f, -.62f}, {-1.9f, 1.55f, .62f});
  w.st = S(0x7a1420, M_CLOTH, .8f);
  w.bbox({-1.9f, .95f, -.55f}, {-1.35f, 1.1f, .55f});
  w.bbox({.1f, 1.25f, -.5f}, {.5f, 1.38f, .5f});
  w.st = dark();
  w.bbox({0, .7f, -.4f}, {.5f, 1.25f, .4f});
  patch(w, nr ? 8 : 2, 1, [](float u, float v) {
    float a = PI * .5f + u * 1.9f;
    return vec3{-1.55f + cosf(a) * .85f, 1.15f + sinf(a) * .85f, lerp(-.62f, .62f, v)};
  });
  for (float z : {-.62f, .62f})
    patch(w, nr ? 8 : 2, 1, [z](float u, float v) {
      float a = PI * .5f + u * 1.9f;
      return vec3{-1.55f + cosf(a) * .85f * v, 1.15f + sinf(a) * .85f * v, z};
    });
  for (float x : {-1.55f, .15f})
    for (float z : {-.78f, .78f}) {
      float r = x < 0 ? .58f : .42f;
      w.st = S(0xc8a050, M_PLAIN, .6f);
      int n = nr ? 20 : 8;
      for (int i = 0; i < n; i++) {
        float a = TAU * i / n, c = TAU * (i + 1) / n;
        w.quad({x + cosf(a) * r, r + sinf(a) * r, z}, {x + cosf(c) * r, r + sinf(c) * r, z}, {x + cosf(c) * r * .88f, r + sinf(c) * r * .88f, z},
               {x + cosf(a) * r * .88f, r + sinf(a) * r * .88f, z});
      }
      if (nr)
        for (int i = 0; i < 6; i++) {
          float a = PI * i / 6;
          w.cyl({x - cosf(a) * r * .9f, r - sinf(a) * r * .9f, z}, {x + cosf(a) * r * .9f, r + sinf(a) * r * .9f, z}, .016f, .016f, 4, false);
        }
    }
  w.st = dark();
  for (float z : {-.42f, .42f}) w.cyl({.4f, .75f, z}, {2.9f, 1.15f, z}, .03f, .03f, 5, false);
  if (nr) {
    vec3 c = p + yawDir(yaw) * .8f;
    k.solid(SOL_BOX, c, {2.9f, 0, .7f}, yaw, 0, 1.5f, 1.5f, SF_WOOD);
  }
}

// ---- the concert hall, the needle beside it, the tea room and the black wedge ----
void Kit::East::hall(const Block &b) {
  street(b);
  const float x0 = 453, x1 = 500, z0 = -745.5f, z1 = -695.5f;
  Finish tc = S(0x9a6a4a, M_STONE, .8f, 0, .6f), dk = S(0x7d5238, M_STONE, .8f, 0, .8f), wn = curtain(0x4a3a28, 1);
  Poly p = rc(x0, x1, z0, z1);
  solidP(p, 0, 27);
  for (int i = 0; i < 4; i++) {
    MB w = fr(p[i], p[(i + 1) & 3], C);
    float L = len(p[(i + 1) & 3] - p[i]);
    int n = i == 2 ? 7 : 8;
    bool front = i == 2;
    if (i == 1) {
      w.st = S(0x7a4a34, M_BRICK, .9f);
      w.quad({0, 0, 0}, {L, 0, 0}, {L, 27, 0}, {0, 27, 0});
      continue;
    }
    for (int j = 0; j < n; j++) {
      float a = L * j / n, c = L * (j + 1) / n, mid = (a + c) * .5f;
      bool door = front && j > 0 && j < n - 1;
      if (!nr) {
        w.st = tc;
        if (!j) w.quad({0, 0, 0}, {L, 0, 0}, {L, 27, 0}, {0, 27, 0});
        w.st = wn;
        for (vec2 y : {vec2{door ? 0 : 1.2f, 5.7f}, vec2{10, 16.3f}, vec2{20.4f, 23.6f}})
          w.quad({mid - 1.8f, y.x, .05f}, {mid + 1.8f, y.x, .05f}, {mid + 1.8f, y.y, .05f}, {mid - 1.8f, y.y, .05f});
        continue;
      }
      Arch g{mid, 2, door ? 0 : 1.2f, 4.2f, 2};
      arched(w, a, c, 0, 8, g, 1, dk, dk);
      if (door)
        pane(w, g, -1, S({1, 1, 1}, M_SIGN, .5f, .04f), &tEntry);
      else
        pane(w, g, -1, wn, nullptr, j * 20.f);
      archTrim(w, g, .4f, .25f, tc);
      Arch u{mid, 1.7f, 10, 15, 1.7f};
      arched(w, a, c, 9, 19, u, .7f, tc, dk);
      pane(w, u, -.7f, wn, nullptr, j * 20.f);
      archTrim(w, u, .35f, .3f, S(0xac7c5c, M_STONE, .8f));
      w.st = tc;
      w.quad({a, 8, 0}, {c, 8, 0}, {c, 9, 0}, {a, 9, 0});
      w.quad({a, 19, 0}, {c, 19, 0}, {c, 27, 0}, {a, 27, 0});
      w.st = wn;
      w.quadUV({mid - 1.6f, 20.4f, .05f}, {mid + 1.6f, 20.4f, .05f}, {mid + 1.6f, 23.6f, .05f}, {mid - 1.6f, 23.6f, .05f}, {j * 7.f, 0, j * 7.f + 3.2f, 3.9f});
      if (nr) {
        w.st = tc;
        w.bbox({a - .35f, 9, 0}, {a + .35f, 25, .4f}, 16);
        if (!door || j % 2) decal(w, {c - 1.0f, 1.4f, .12f}, {1.7f, 0, 0}, {0, 1.8f, 0}, tPost[(i + j) % 3], .03f);
      }
    }
    if (front) {
      decal(w, {L * .5f - 9, 8.05f, .7f}, {18, 0, 0}, {0, 2.5f, 0}, tConcert, .06f);
      if (nr) {
        w.st = bronze();
        w.bbox({L * .5f - 13, 6.9f, 0}, {L * .5f + 13, 7.3f, 3.6f});
        w.st = lit(0xffdca0, .3f);
        for (int j = 0; j < 13; j++) w.box({L * .5f - 12 + j * 2, 6.88f, 2}, {.2f, .03f, .2f});
        for (int j = 0; j < 3; j++) flag(xform(w.X, {L * .5f - 6 + j * 6, 11, .6f}), 4.5f, tFlags[j * 4], PI / 2, 2.2f);
      }
    }
  }
  cornice(p, 8.2f, 1, .6f, tc);
  cornice(p, 18.6f, .9f, .5f, tc);
  cornice(p, 25.6f, 2, 1.3f, tc);
  lid(p, 27, roofing());
  parapet(p, 27, 1.2f, tc);
  prism(rc(x0 + 4, x1 - 8, z0 + 16, z1 - 4), 27, 47, S(0x8a5a40, M_BRICK, .9f), 3);
  hip(x0 + 2, x1 - 2, z0 + 2, z0 + 15, 27, 33, 5, S(0x5a4a42, M_ROOF));
  if (nr) k.waterTower({x0 + 12, 47, z1 - 14}, 1);
  // the needle: sixty storeys, five windows wide, belts of green and ochre
  {
    Poly q = rc(502, 519.5f, z0, -713);
    shopRow(q[2], q[3], C, 5.1f, 0x8a5230, 71);
    for (int i : {0, 1, 3}) wall(q[i], q[(i + 1) & 3], C, C + 5.1f, S(0x9a5a36, M_BRICK, .9f));
    solidP(q, 0, 6);
    tower({{q, 150}, {rc(502, 519.5f, z0 + 4, -716), 231}}, C + 5.1f, face(0x8f6446, 7), S(0x6a3a22, M_STONE, .8f), 13, 0, 0, 0, 6.8f);
    for (int i = 1; i < 14; i++)
      course(i < 9 ? q : rc(502, 519.5f, z0 + 4, -716), 5 + i * 16.4f, .8f, .18f, S(i & 1 ? 0x3a5a48 : 0xc89a4a, M_STONE, .7f, 0, 1));
    Poly o = rc(502, 519.5f, z0 + 4, -716);
    for (int i : {0, 2}) {
      MB w = fr(o[i], o[(i + 1) & 3], 231);
      w.st = iron();
      w.bbox({-.4f, 0, 0}, {17.9f, 3.4f, 1.6f}, 16);
    }
  }
  {
    Poly q = rc(521.5f, 529.5f, z0, -713);
    solidP(q, 0, 15);
    walls(q, C, 15, S(0x9a3a2a, M_BRICK, .9f));
    lid(q, 15, roofing());
    cornice(q, 14, 1, .5f, gold());
    MB w = fr(q[2], q[3], C);
    w.st = S(0x7a1420, M_CLOTH, .8f);
    w.quad({.6f, 3.9f, 0}, {7.4f, 3.9f, 0}, {7.4f, 3.1f, 2.4f}, {.6f, 3.1f, 2.4f});
    decal(w, {.4f, 4.2f, .15f}, {7.2f, 0, 0}, {0, 1.16f, 0}, tVaria, .12f);
    decal(w, {3, 0, .06f}, {2, 0, 0}, {0, 2.9f, 0}, tEntry, .04f);
    w.st = S({1, 1, 1}, M_WINDOW, .3f);
    for (float x : {.6f, 5.4f}) w.quadUV({x, 1, .06f}, {x + 2, 1, .06f}, {x + 2, 2.9f, .06f}, {x, 2.9f, .06f}, {.5f, .6f, 2.6f, 2.6f});
    w.st = wn;
    for (int j = 0; j < 2; j++)
      for (int i = 0; i < 3; i++) {
        float x = .8f + i * 2.3f, y = 6.4f + j * 3.6f;
        w.quadUV({x, y, .06f}, {x + 1.7f, y, .06f}, {x + 1.7f, y + 2.4f, .06f}, {x, y + 2.4f, .06f}, {i * 3.2f, j * 3.9f, i * 3.2f + 1.6f, j * 3.9f + 3.5f});
      }
  }
  {
    Poly q = {{531.5f, -697}, {563, -697}, {567, -712}, {567, z0}, {543, z0}, {531.5f, -735}};
    for (size_t i = 0; i < 6; i++) lobby(q[i], q[(i + 1) % 6], C, 8.6f, S(0x24262a, M_METAL, .3f, 0, .5f), (int)i, i == 3);
    solidP(q, 0, C + 8.6f);
    prism(q, C + 8.6f, 196, curtain(0x14161a, 3), 17);
    Poly u = {{543, -701}, {559, -701}, {563, -714}, {563, z0 + 3}, {546, z0 + 3}, {538, -733}};
    prism(u, 196, 218, curtain(0x14161a, 3), 19);
    if (nr) ribs(q[4], q[5], C + 8.6f, 196, 3.2f, .1f, .3f, S(0x3a3c40, M_METAL, .3f));
  }
  plain(502, 529.5f, -711, z1, 52, 0x8a5a44, 7, 0xc8bca2, 141, 1);
  plain(569, 603, z0, z1, 102, 0xb0a288, 2, 0xc8bca2, 143, 7);
}

// ---- the circle: a column in the middle of the traffic, a curved white museum piece, the big hotel sign over the park ----
void Kit::East::circle(const Block &b) {
  keep.push_back({268, 292, -905, -840});
  street(b);
  const vec3 o{264, 0, -912};
  Finish wh = S(0xd8d6ce, M_STONE, .6f, 0, 1);
  // island with ringed steps, rim, fountains and the column with its rostra and the navigator on top
  cyl(o, C + .02f, 4.6f, 4.5f, 40, S(0xb4aca0, M_STONE, .7f, 0, 1), SF_CONCRETE);
  cyl(o + vec3{0, C, 0}, .45f, 3.2f, 3.1f, 36, granite(0x9a948c), SF_CONCRETE);
  cyl(o + vec3{0, C + .45f, 0}, .5f, 2.4f, 2.3f, 30, granite(0x8a847c), SF_CONCRETE);
  box(o + vec3{-1.3f, C + .95f, -1.3f}, o + vec3{1.3f, 4.2f, 1.3f}, granite(0xa09a92), SF_CONCRETE);
  box(o + vec3{-1.6f, 4.2f, -1.6f}, o + vec3{1.6f, 4.6f, 1.6f}, granite(0xa09a92));
  column(o + vec3{0, 4.6f, 0}, 15.2f, .85f, granite(0xa8a29a));
  if (nr) {
    k.solid(SOL_CYL, o, {.9f, 0, .9f}, 0, 4, 22, 22, SF_CONCRETE);
    for (float y : {8.f, 11.f, 14.f})
      for (float e : {-1.f, 1.f}) {
        m.st = bronze();
        m.cyl(o + vec3{0, y, 0}, o + vec3{e * 1.9f, y + .25f, 0}, .32f, .08f, 8);
      }
    m.st = gold();
    for (int i = 0; i < 4; i++) {
      float a = TAU * i / 4 + PI / 4;
      jet(o + vec3{cosf(a) * 2.8f, C + .46f, sinf(a) * 2.8f});
    }
    std::vector<vec3> r;
    for (int i = 0; i <= 20; i++) {
      float a = TAU * i / 20;
      r.push_back(o + vec3{cosf(a) * 3.12f, C + .46f, sinf(a) * 3.12f});
    }
    k.rail(r, SF_CONCRETE, "Circle Ledge");
  }
  figure(o + vec3{0, 19.8f, 0}, PI / 2, 1.9f, S(0xc8c4ba, M_STONE, .7f), standing(), true);
  // the white building: a shallow curve facing the column, lollipop arcade at its foot, portholes up its edges, loggia on top
  auto xw = [](float z) { return 277.6f + .1853f * (z + 903) + 1.2f; };
  Poly p = {{xw(-860), -860}, {322, -860}, {322, -897.5f}};
  const int na = nr ? 14 : 6;
  float a0 = atan2f(-897.5f + 912, 297.f - 264), a1 = atan2f(-880.8f + 912, xw(-880.8f) - 264);
  for (int i = 0; i <= na; i++) {
    float a = lerp(a0, a1, (float)i / na);
    p.push_back({264 + cosf(a) * 36, -912 + sinf(a) * 36});
  }
  const float H = 43;
  for (size_t i = 0; i < p.size(); i++) wall(p[i], p[(i + 1) % p.size()], i < 3 || i + 1 == p.size() ? C : 5.6f, H, wh);
  lid(p, H, roofing());
  if (nr)
    for (size_t i = 1; i + 1 < p.size(); i++) k.solidPoly({p[0], p[i], p[i + 1]}, 0, H, SF_CONCRETE);
  course(p, 5.4f, .7f, .3f, wh);
  course(p, 38, .5f, .25f, wh);
  course(p, H - .6f, .9f, .3f, wh);
  {
    float L = 36 * (a1 - a0);
    int n = 9;
    for (int i = 0; i < n; i++) {
      float a = lerp(a0, a1, (i + .5f) / n);
      vec3 c{264 + cosf(a) * 35.8f, C, -912 + sinf(a) * 35.8f}, d{-cosf(a), 0, -sinf(a)}, s{-sinf(a), 0, cosf(a)};
      m.st = wh;
      m.cyl(c, c + vec3{0, 3.2f, 0}, .28f, .24f, nr ? 10 : 5, false);
      m.cyl(c + vec3{0, 3.9f, 0} - d * .2f, c + vec3{0, 3.9f, 0} + d * .2f, .95f, .95f, nr ? 24 : 8);
      m.st = S(0x3a6a4a, M_STONE, .3f);
      m.cyl(c + vec3{0, 3.9f, 0} + d * .2f, c + vec3{0, 3.9f, 0} + d * .22f, .55f, .55f, nr ? 20 : 6);
      MB w = k.facade(c + d * .25f - s * (L / n * .5f), s, d);
      Arch g{L / n * .5f, L / n * .36f, 38.8f, 41, L / n * .36f};
      pane(w, g, .02f, curtain(0x3a3630, 1));
      archTrim(w, g, .2f, .25f, wh);
      if (nr)
        for (int j = 0; j < 9; j++)
          if (i == 0 || i == n - 1 || j == 0 || j == 8) {
            m.st = dark();
            vec3 q = c + d * .22f + vec3{0, 7.6f + j * 3.5f, 0};
            m.cyl(q, q + d * .05f, .42f, .42f, 14);
            m.st = wh;
            hoop(q + d * .05f, s, {0, 1, 0}, .5f, .07f, 14);
          }
    }
    m.st = dark();
    for (int i = 0; i < na; i++) {
      vec2 e = p[3 + i], f = p[4 + i];
      vec2 in = norm(e - vec2{264, -912}) * 1.2f;
      m.quad({e.x + in.x, C, e.y + in.y}, {f.x + in.x, C, f.y + in.y}, {f.x + in.x, 5.6f, f.y + in.y}, {e.x + in.x, 5.6f, e.y + in.y});
    }
  }
  for (size_t i : {(size_t)2, p.size() - 1}) {  // the two straight sides: portholes down the edges, show windows and posters at the pavement
    MB w = fr(p[i], p[(i + 1) % p.size()], C);
    float L = len(p[(i + 1) % p.size()] - p[i]);
    int n = (int)(L / 5);
    for (int j = 0; j < n; j++) {
      float x = L * (j + .5f) / n;
      if (j % 2) {
        decal(w, {x - 1.1f, 1.1f, .06f}, {2.2f, 0, 0}, {0, 2.4f, 0}, tPost[j % 3], .03f);
        continue;
      }
      Arch g{x, 1.5f, .4f, 2.9f, 1.5f};
      pane(w, g, .05f, curtain(0x3a3630, 1), nullptr, j * 9.f);
      if (nr) archTrim(w, g, .25f, .2f, wh);
      Arch t{x, 1.5f, 38.8f, 41, 1.5f};
      pane(w, t, .05f, curtain(0x3a3630, 1));
    }
    if (nr)
      for (int j = 0; j < 9; j++)
        for (float x : {1.f, 2.6f, L - 2.6f, L - 1}) {
          if (j && j < 8 && fabsf(x - L * .5f) < L * .5f - 2) continue;
          float y = 7.6f + j * 3.5f;
          w.st = dark();
          w.cyl({x, y, 0}, {x, y, .05f}, .42f, .42f, 14);
        }
  }
  // forecourt: a curved bench of granite that begs to be ground
  if (nr) {
    std::vector<vec3> r;
    for (int i = 0; i <= 12; i++) {
      float a = lerp(a0 + .10f, a1 - .10f, i / 12.f);
      r.push_back({264 + cosf(a) * 28.5f, C + .46f, -912 + sinf(a) * 28.5f});
    }
    for (int i = 0; i < 12; i++) {
      vec3 c = (r[i] + r[i + 1]) * .5f, d = r[i + 1] - r[i];
      float L = len(d), yaw = atan2f(d.z, d.x);
      MB w = k.mb();
      w.X = mAt({c.x, C, c.z}, yaw);
      w.st = granite(0x55524e);
      w.bbox({-L * .5f - .06f, 0, -.35f}, {L * .5f + .06f, .46f, .35f}, 4);
      k.solid(SOL_BOX, c, {L * .5f + .05f, 0, .35f}, yaw, 0, C + .46f, C + .46f, SF_CONCRETE, true);
    }
    for (auto &q : r) {
      vec3 d = norm(vec3{264, 0, -912} - vec3{q.x, 0, q.z}) * .33f;
      q = q + d;
    }
    k.rail(r, SF_CONCRETE, "Circle Bench");
  }
  // hotel with the red letters on its roof
  {
    Poly q = rc(344, 386, -897.5f, -858);
    shopRow(q[0], q[1], C, 5.1f, 0xc8bca2, 81);
    shopRow(q[2], q[3], C, 5.1f, 0xc8bca2, 83);
    for (int i : {1, 3}) wall(q[i], q[(i + 1) & 3], C, C + 5.1f, S(0xa08a70, M_BRICK, .9f));
    solidP(q, 0, 6);
    tower({{q, 62}, {rc(349, 381, -897.5f, -860), 104}, {rc(354, 376, -893, -864), 134}}, C + 5.1f, face(0xb09a80, 1), S(0xc8bca2, M_STONE, .8f, 0, .5f), 21,
          3.2f, .8f, .35f, 6.8f);
    MB w = k.facade({379, 134, -894}, {-1, 0, 0}, {0, 0, -1});
    w.st = iron();
    if (nr)
      for (int i = 0; i <= 8; i++) {
        w.cyl({i * 3.5f, 0, -.4f}, {i * 3.5f, 6.4f, -.4f}, .1f, .1f, 4, false);
        w.cyl({i * 3.5f, 0, -3}, {i * 3.5f, 5, -.4f}, .08f, .08f, 4, false);
      }
    decal(w, {0, 1.2f, 0}, {28, 0, 0}, {0, 4.8f, 0}, tSussex, .5f);
  }
  plain(324, 342, -897.5f, -858, 72, 0x9a8a74, 1, 0xc8bca2, 151, 4);
  plain(388, 427, -897.5f, -847.5f, 92, 0xb8a486, 2, 0xc8bca2, 153, 7, 62, 5);
  plain(xw(-858) + 1, 330, -858, -847.5f, 34, 0x7a4636, 0, 0xc8bca2, 157, 1);
  plain(332, 386, -856, -847.5f, 48, 0x8a7a66, 6, 0xc8bca2, 159, 1);
}
