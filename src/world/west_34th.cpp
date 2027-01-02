// Kit: Herald Square, the arena, the post office and the bus terminal.

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/math.h"
#include "map/map.h"
#include "render/mesh.h"
#include "world/kit.h"
#include "world/world_types.h"

// ---- the department store that fills a whole block, and the little square in front of it ----
void Kit::herald(const Block &b, bool nr) {
  wStreet(b, nr);
  Poly p = wLine(b.pad[0]);
  float xm = 512;
  Finish brick = wStyle(7, 0x8c6450), lime = wStyle(1, 0xc4bcaa);
  Poly corner = wCut(p, 588, 640, b.z1 - 20, b.z1), front = wCut(p, xm, 640, 0, 2000), back = wCut(p, 400, xm, 0, 2000);
  Poly f1 = wCut(front, 0, 587.6f, 0, 2000), f2 = wCut(front, 587.6f, 640, 0, b.z1 - 20.4f);
  wMass(f1, 0, 51, brick, 31, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
  wMass(f2, 0, 51, brick, 32, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
  wMass(back, 0, 71.4f, lime, 33, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
  wMass(wIn(back, 7), 71.4f, 92, lime, 34, nr, WM_CORNICE, 0xd0c0a0);
  wRoof(wIn(back, 9), 92, 35, nr);
  wRoof(f1, 51, 36, nr, true);
  // the hold-out: a five-storey corner nobody would sell, wrapped in a picture of a shopping bag
  wMass(corner, nr ? 4.3f : 0, 19, S(0x745044, M_BRICK, .9f, 0, .5f), 37, nr, WM_NOSOLID);
  if (nr) solidPoly(corner, 0, CURB + 19, SF_CONCRETE);  // the shops below bring their own fronts and rooms
  for (auto &w : wWalls(corner))
    if (w.n.x > .5f || w.n.z > .5f) {
      wShops(w, 0, w.w, w.n.x > .5f ? 15 : 2, nr, w.n.x > .5f ? 1 : 2);
      wBoard(w, .5f, 5, w.w - 1, 15.5f, twBag, .06f, nr, .4f);
    }
  Finish stone = S(0xc4b490, M_STONE, .8f, 0, .8f);
  int k = 0;
  for (Poly *q : {&f1, &f2, &back})
    for (auto &w : wWalls(*q)) {
      bool inner = fabsf(w.n.x) > .9f && fabsf(w.o.x - xm) < 1;
      if (inner || (fabsf(w.o.x - 587.6f) < .6f && fabsf(w.n.x) > .9f && w.o.z > b.z1 - 21 - w.w)) continue;
      if (w.n.z > .5f && w.o.z < b.z1 - 12) continue;
      MB m = wAt(w);
      m.st = stone;
      m.quad({0, 0, .05f}, {w.w, 0, .05f}, {w.w, 8.4f, .05f}, {0, 8.4f, .05f});
      wBelt(w, 8.4f, .8f, .5f, stone);
      wBelt(w, 15.3f, .4f, .3f, stone);
      int n = std::max(1, (int)roundf(w.w / 7.6f));
      for (int i = 0; i < n; i++) {  // show windows under awnings
        float a = w.w * i / n + .7f, c = w.w * (i + 1) / n - .7f;
        decal(m, {a, .7f, .08f}, {c - a, 0, 0}, {0, 3.1f, 0}, twWin[(i + k) & 3], .09f);
        m.st = S(0x7a1218, M_CLOTH, .9f);
        m.quad({a - .2f, 3.9f, 1.7f}, {c + .2f, 3.9f, 1.7f}, {c + .2f, 5.1f, .06f}, {a - .2f, 5.1f, .06f});
        m.quad({a - .2f, 3.6f, 1.7f}, {c + .2f, 3.6f, 1.7f}, {c + .2f, 3.9f, 1.7f}, {a - .2f, 3.9f, 1.7f});
        if (!nr) continue;
        m.st = S(0x2a2420, M_STONE, .4f, 0, 1);
        m.bbox({a - .7f, 0, 0}, {c + .7f, .6f, .2f}, 16);
        m.st = S(0xb08a40, M_METAL, .3f, 0, .85f);
        for (float q : {a, (a + c) * .5f, c}) m.bbox({q - .05f, .6f, 0}, {q + .05f, 3.85f, .16f}, 16);
        m.bbox({a, 3.8f, 0}, {c, 3.95f, .16f}, 16);
        m.st = stone;
        m.bbox({a - .7f - (i ? 0 : LAP), .6f, 0}, {a - .1f, 8.4f, .3f}, 16);
        m.st = S(0xffffff, M_WINDOW, .1f);
        m.quadUV({a + .3f, 5.6f, .09f}, {c - .3f, 5.6f, .09f}, {c - .3f, 7.8f, .09f}, {a + .3f, 7.8f, .09f},
                 {(float)k * 9 + i * 6.2f, 5.6f, (float)k * 9 + i * 6.2f + c - a, 7.8f});
      }
      k++;
    }
  // grand entrance and the signs
  WWall e = wFace(f2, {1, 0});
  {
    MB m = wAt(e);
    float c = e.w * .5f;
    m.st = stone;
    m.bbox({c - 7, 0, 0}, {c + 7, 17, .7f}, 16);
    m.st = S(0xffe0a8, M_GLOW, .5f, .05f);
    m.quad({c - 4.8f, .1f, .74f}, {c + 4.8f, .1f, .74f}, {c + 4.8f, 5.5f, .74f}, {c - 4.8f, 5.5f, .74f});
    decal(m, {c - 4.6f, 0, .78f}, {9.2f, 0, 0}, {0, 4, 0}, twDoor[0], .08f);
    wBoard(e, c - 11, 5.8f, 22, 2.8f, twName[0], .14f, nr, 1.1f);
    if (nr) {
      for (float s : {-1.f, 1.f}) {
        wColumn(m, {c + s * 5.6f, 0, 1.4f}, .55f, 9, S(0xd4c6a4, M_STONE, .7f, 0, .6f));
        solid(SOL_CYL, wPt(e, c + s * 5.6f, 0, 1.4f), {.6f, 0, .6f}, 0, 0, 9, 9, SF_CONCRETE);
      }
      m.st = stone;
      m.bbox({c - 7, 9, 0}, {c + 7, 10.4f, 2.2f}, 16);
      decal(m, {c - 2, 11.4f, .74f}, {4, 0, 0}, {0, 4, 0}, twClock, .06f);
      wLamp(wPt(e, c, 5, 4), {1.8f, 1.4f, .9f}, 18);
    }
    for (int i = 0; i < 6; i++) {
      float x = e.w * (.06f + i * .176f);
      MB q = wAt(e);
      if (nr) {
        q.st = S(0xd8b050, M_METAL, .3f, 0, .8f);
        q.cyl({x, 27.6f, 0}, {x, 27.6f, 3.1f}, .06f, .05f, 6);
        q.ball({x, 27.6f, 3.15f}, {.12f, .12f, .12f}, 7, 5);
      }
      for (float s : {-1.f, 1.f}) decal(q, {x + s * .01f, 17.2f, s < 0 ? .35f : 2.95f}, {0, 0, s < 0 ? 2.6f : -2.6f}, {0, 10.2f, 0}, twFlag);
    }
  }
  WWall s = wFace(f1, {0, 1}), n = wFace(f1, {0, -1});
  wBoard(s, s.w * .5f - 26, 54, 52, 6.6f, twName[0], .16f, nr, .5f);
  wBoard(e, e.w * .5f - 15, 53.5f, 30, 3.9f, twName[5], .16f, nr, .5f);
  wBoard(n, n.w * .5f - 20, 54, 40, 5.1f, twName[5], .14f, nr, .5f);
  {
    MB m = wAt(s);
    decal(m, {s.w * .5f - 34, 46.3f, .3f}, {68, 0, 0}, {0, 2, 0}, twCarve[2]);
  }
  WWall bw = wFace(wIn(back, 7), {1, 0});
  wName(bw, bw.w * .5f, 80, 4.6f, twName[0], .15f);
  if (!nr) return;
  for (float q : {.2f, .5f, .8f}) {
    wLamp(wPt(s, s.w * q, 4, 3), {1.3f, 1, .65f}, 15);
    wLamp(wPt(n, n.w * q, 4, 3), {1.3f, 1, .65f}, 15);
  }
  manhole(530, 984, true);
  // the square: a wedge of paving between Broadway and the avenue with the bell ringers' clock
  MB m = mb();
  Finish gr = S(0x6a5c54, M_STONE, .5f, 0, 1), cap = S(0x82746a, M_STONE, .35f, 0, 1), bz = S(0x4a5a48, M_METAL, .5f, 0, .5f);
  vec3 c{603.4f, CURB, 858};
  m.st = gr;
  m.bbox({c.x - 1.6f, CURB, c.z - 1.6f}, {c.x + 1.6f, CURB + .5f, c.z + 1.6f}, 4);
  m.bbox({c.x - 1.1f, CURB + .5f, c.z - .9f}, {c.x + 1.1f, CURB + 4.6f, c.z + .9f}, 4);
  m.st = cap;
  m.bbox({c.x - 1.3f, CURB + 4.6f, c.z - 1.1f}, {c.x + 1.3f, CURB + 5, c.z + 1.1f});
  for (float q : {-1.f, 1.f}) decal(m, {c.x - q * .85f, CURB + 2.5f, c.z + q * .92f}, {q * 1.7f, 0, 0}, {0, 1.7f, 0}, twClock, .06f);
  m.st = bz;
  lathe(m, {c.x, CURB + 5.2f, c.z}, {0, 1, 0}, {{.62f, 0}, {.55f, .15f}, {.42f, .6f}, {.3f, .95f}, {.05f, 1.05f}}, 14);
  wFigure(m, {c.x - .95f, CURB + 5, c.z}, 0, 1.7f, bz, 1);
  wFigure(m, {c.x + .95f, CURB + 5, c.z}, PI, 1.7f, bz, 1);
  m.X = mat4();
  m.st = gr;
  m.bbox({c.x - .35f, CURB + 6.4f, c.z - .35f}, {c.x + .35f, CURB + 6.7f, c.z + .35f});
  wFigure(m, {c.x, CURB + 6.7f, c.z}, PI / 2, 2.4f, bz);
  solidBox({c.x - 1.6f, 0, c.z - 1.6f}, {c.x + 1.6f, CURB + .5f, c.z + 1.6f}, SF_CONCRETE);
  solidBox({c.x - 1.2f, 0, c.z - 1}, {c.x + 1.2f, CURB + 5, c.z + 1}, SF_CONCRETE);
  std::vector<vec3> r;
  for (vec2 q : {vec2{-1, -1}, vec2{1, -1}, vec2{1, 1}, vec2{-1, 1}}) r.push_back({c.x + q.x * 1.6f, CURB + .505f, c.z + q.y * 1.6f});
  rail(r, SF_CONCRETE, "Clock Ledge", true);
  ledge({602.6f, CURB, 866}, {603.6f, CURB + .45f, 876}, gr, SF_CONCRETE, "Herald Ledge", cap);
  bench(605.6f, 870, PI / 2);
  prop(PR_TREE_A, {602.6f, CURB, 847});
  prop(PR_TREE_B, {604.6f, CURB, 880});
  wLamp({603, 5, 860}, {1.1f, .95f, .7f}, 12);
}

// ---- the round arena behind its office slab ----
void Kit::wOvalSolid(float x, float z, float a, float b, float y0, float y1) {
  const int N = 10;
  for (int i = 0; i < N; i++) {
    float t0 = PI * i / N, t1 = PI * (i + 1) / N, xa = x - cosf(t0) * a, xb = x - cosf(t1) * a, za = std::max(.4f, sinf(t0) * b),
          zb = std::max(.4f, sinf(t1) * b);
    solidPoly({{xa, z - za}, {xb, z - zb}, {xb, z + zb}, {xa, z + za}}, y0, y1, SF_CONCRETE);
  }
}

void Kit::arena(const Block &b, bool nr) {
  wStreet(b, nr);
  const float x = 327, z = 1027.5f, A = 44, B = 27.5f, H = 27;
  int seg = nr ? 64 : 32;
  Finish pan = S(0xc6b08c, M_STONE, .85f, 0, .7f), rib = S(0xd2be9c, M_STONE, .8f, 0, .4f);
  MB m = mb();
  auto ring = [&](float a, float bb, float y0, float y1, Finish f, float a2 = -1, float b2 = -1) {
    m.st = f;
    if (a2 < 0) {
      a2 = a;
      b2 = bb;
    }
    patch(m, seg, 1,
          [&](float u, float v) {
            float t = -u * TAU;
            return vec3{x + cosf(t) * lerp(a, a2, v), CURB + lerp(y0, y1, v), z + sinf(t) * lerp(bb, b2, v)};
          },
          {0, y0, (A + B) * PI, y1});
  };
  ring(A - 4, B - 4, 0, 6.5f, S(0x3a2a1c, M_CURTAIN, .1f, 0, 1 / 8.f));
  ring(A, B, 6.5f, 8.2f, S(0x5a5048, M_STONE, .6f, 0, 1), A + .5f, B + .5f);
  ring(A + .5f, B + .5f, 8.2f, 22.5f, pan);
  ring(A + .9f, B + .9f, 22.5f, 24.3f, S(0x4a3a2c, M_METAL, .5f, 0, .3f));
  ring(A + .5f, B + .5f, 24.3f, H, pan);
  m.st = S(0x8a8478, M_ROOF, .9f);
  patch(m, seg, 2, [&](float u, float v) {
    float t = -u * TAU, r = 1 - v;
    return vec3{x + cosf(t) * (A + .5f) * r, CURB + H - 3.4f * (1 - r * r), z + sinf(t) * (B + .5f) * r};
  });
  m.st = S(0x8a7a64, M_STONE, .8f, 0, 1);
  patch(m, seg, 1, [&](float u, float v) {
    float t = u * TAU, r = lerp(1, .905f, v);
    return vec3{x + cosf(t) * A * r, CURB + 6.5f, z + sinf(t) * B * (r - .05f * v)};
  });
  if (nr) {
    wOvalSolid(x, z, A - 4, B - 4, 0, CURB + 6.5f);
    wOvalSolid(x, z, A, B, CURB + 6.5f, CURB + H);
    m.st = rib;
    for (int i = 0; i < 56; i++) {
      float t = TAU * i / 56;
      vec3 d = norm(vec3{cosf(t) / A, 0, sinf(t) / B}), s{-d.z * .3f, 0, d.x * .3f}, o{x + cosf(t) * (A + .45f), CURB, z + sinf(t) * (B + .45f)};
      vec3 y0{0, 8.2f, 0}, y1{0, H + .4f, 0}, q = o + d * .55f;
      m.quad(q + s + y0, q - s + y0, q - s + y1, q + s + y1);
      m.quad(o + s + y0, q + s + y0, q + s + y1, o + s + y1);
      m.quad(q - s + y0, o - s + y0, o - s + y1, q - s + y1);
      m.quad(q + s + y1, q - s + y1, o - s + y1, o + s + y1);
    }
    for (int i = 0; i < 28; i++) {
      float t = TAU * (i + .5f) / 28;
      vec3 c{x + cosf(t) * (A - 1.4f), CURB, z + sinf(t) * (B - 1.4f)};
      m.st = S(0xa89a80, M_STONE, .8f, 0, .5f);
      m.cyl(c, c + vec3{0, 6.5f, 0}, .42f, .42f, 10, false);
      solid(SOL_CYL, c, {.45f, 0, .45f}, 0, 0, CURB + 6.5f, CURB + 6.5f, SF_CONCRETE);
      if (i % 2 == 0) {
        m.st = S(0xffe8c0, M_GLOW, .5f, .12f);
        vec3 l{x + cosf(t + .11f) * (A - 2.6f), CURB + 6.42f, z + sinf(t + .11f) * (B - 2.6f)};
        m.box(l, {.5f, .04f, .5f});
      }
    }
  }
  // screens on the drum toward both avenues, the marquee and the slab
  auto screen = [&](float t, float w, float y, float h, int ch, vec4 *uv) {
    vec3 n = norm(vec3{cosf(t) / A, 0, sinf(t) / B}), o{x + cosf(t) * (A + 1.2f), CURB, z + sinf(t) * (B + 1.2f)}, r = cross(vec3{0, 1, 0}, n);
    wBoard(wSide({o.x - r.x * w * .5f, o.z - r.z * w * .5f}, {o.x + r.x * w * .5f, o.z + r.z * w * .5f}), 0, y, w, h, uv ? *uv : twWide[0], .16f, nr, .9f,
           uv ? -1 : ch);
  };
  screen(0, 20, 13, 9, 4, nullptr);
  screen(PI, 20, 12, 9.5f, 8, nullptr);
  vec4 g = twName[1];
  screen(0, 22, 9.4f, 2.9f, 0, &g);
  screen(PI, 22, 8.6f, 2.9f, 0, &g);
  screen(PI * .5f, 26, 12, 3.4f, 0, &g);
  screen(-PI * .5f, 26, 12, 3.4f, 0, &g);
  vec4 t10 = twTall[10];
  screen(PI * .36f, 6.5f, 9, 13, 0, &t10);
  screen(-PI * .64f, 6.5f, 9, 13, 0, &t10);
  screen(PI * .64f, 6.5f, 9, 13, 0, &t10);
  screen(-PI * .36f, 6.5f, 9, 13, 0, &t10);
  Poly slab_ = wRect(400, 426, b.z0 + WALK_ST, b.z1 - WALK_ST);
  wMass(slab_, 6.8f, 126, wStyle(11, 0x5a4a3a), 51, nr, WM_PIERS);
  wMass(wRect(400, 426, b.z0 + 5.5f, b.z1 - 5.5f), 126, 131, S(0x3a342c, M_METAL, .5f), 52, nr, WM_PLAINTOP);
  Poly lob = wIn(slab_, 3);
  for (auto &w : wWalls(lob)) wGlass(w, 0, w.w, 5, nr, 6.8f, 0x4a4038, true);
  if (nr) {
    solidPoly(lob, 0, CURB + 7, SF_CONCRETE);
    for (auto &w : wWalls(slab_))
      for (int i = 0; i < 6; i++) {
        vec3 c = wPt(w, w.w * i / 6 + .5f, 0, -.5f);
        m.st = S(0xc8b898, M_STONE, .6f, 0, 1);
        m.bbox({c.x - .5f, CURB, c.z - .5f}, {c.x + .5f, CURB + 6.8f, c.z + .5f});
        solidBox({c.x - .5f, 0, c.z - .5f}, {c.x + .5f, CURB + 6.8f, c.z + .5f}, SF_CONCRETE);
      }
  }
  m.st = S(0xd8d0c0, M_PLAIN, .8f, .05f);
  m.quad({400, CURB + 6.79f, b.z0 + 5.5f}, {426, CURB + 6.79f, b.z0 + 5.5f}, {426, CURB + 6.79f, b.z1 - 5.5f}, {400, CURB + 6.79f, b.z1 - 5.5f});
  WWall av = wFace(slab_, {1, 0});
  wBoard(av, av.w * .5f - 13, 7.4f, 26, 3.4f, twName[1], .16f, nr, 2.2f);
  wBoard(av, av.w * .5f - 10, 11.4f, 20, 11, twWide[0], .2f, nr, 1.6f, 6);
  if (!nr) return;
  // the plaza between them: a terrace with stairs, ledges and bars, and a covered way at first-floor height
  const float T = CURB + .96f;
  Finish gt = S(0x9a9288, M_STONE, .7f, 0, 1), dk = S(0x55504c, M_STONE, .5f, 0, 1), dc = S(0x6a6560, M_STONE, .35f, 0, 1),
         ch = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
  padPoly(wRect(368, 399.5f, b.z0 + 6, b.z1 - 6), CURB + .012f, S(0x8a8478, M_PAVER, .85f), Finish(), 0);
  slab({376, 0, 1016}, {394, T, 1039}, gt, SF_CONCRETE);
  padPoly(wRect(376, 394, 1016, 1039), T + .008f, S(0x86807a, M_PAVER, .85f), Finish(), 0);
  wSteps({385, CURB, 1041.1f}, -PI / 2, 6, .16f, .35f, 5, gt);
  wSteps({385, CURB, 1013.9f}, PI / 2, 6, .16f, .35f, 5, gt);
  for (float s : {-1.f, 1.f}) {
    float zf = 1027.5f + s * 13.9f, zh = 1027.5f + s * 11.3f;
    for (float q : {379.6f, 390.4f}) wHubba({q, CURB, zf}, {q, T, zh}, .3f, .42f, dk);
    rail({{385, T + .8f, zh - s * .3f}, {385, T + .8f, 1027.5f + s * 11.5f}, {385, CURB + .78f, zf}}, SF_METAL, "Garden Handrail");
    m.st = ch;
    m.cyl({385, T + .77f, zh - s * .3f}, {385, T + .77f, 1027.5f + s * 11.5f}, .035f, .035f, 8);
    m.cyl({385, T + .77f, 1027.5f + s * 11.5f}, {385, CURB + .75f, zf}, .035f, .035f, 8);
    m.cyl({385, T, zh - s * .2f}, {385, T + .77f, zh - s * .2f}, .03f, .03f, 6, false);
    m.cyl({385, CURB, zf - s * .1f}, {385, CURB + .75f, zf - s * .1f}, .03f, .03f, 6, false);
  }
  wSlope({370.5f, CURB, 1027.5f}, {376, T, 1027.5f}, 5, S(0x9a9288, M_SIDEWALK, .9f), gt, SF_CONCRETE, nr);
  ledge({378, T, 1021}, {379, T + .42f, 1034}, dk, SF_CONCRETE, "Garden Ledge", dc);
  ledge({391, T, 1021}, {392, T + .42f, 1034}, dk, SF_CONCRETE, "Garden Ledge", dc);
  pipeRail({385, T + .4f, 1022}, {385, T + .4f, 1033}, .036f, S(0xd8301f, M_METAL, .35f), "Garden Bar", 3, true);
  planter({372, CURB, 1044}, {382, CURB + .5f, 1046}, "Planter Ledge", 11);
  planter({388, CURB, 1009}, {398, CURB + .5f, 1011}, "Planter Ledge", 12);
  m.st = S(0x5a5048, M_METAL, .5f, 0, .3f);
  m.bbox({370.4f, CURB + 6.9f, 1022.5f}, {400, CURB + 7.4f, 1032.5f});
  m.st = S(0x9ab0b4, M_CURTAIN, .1f, 0, 2 / 8.f);
  m.bbox({370.4f, CURB + 7.4f, 1023}, {400, CURB + 10.6f, 1032}, 7);
  solidBox({370, CURB + 6.9f, 1022.5f}, {400, CURB + 10.7f, 1032.5f}, SF_CONCRETE);
  m.st = S(0xffe8c0, M_GLOW, .5f, .12f);
  for (float q = 373; q < 399; q += 4) m.bbox({q, CURB + 6.84f, 1027}, {q + 2, CURB + 6.89f, 1028});
  wLamp({385, 6, 1027}, {1.7f, 1.4f, 1}, 22);
  wLamp({433, 8, 1027}, {1.2f, 1.2f, 1.6f}, 24);
  wLamp({276, 8, 1027}, {1.2f, 1.1f, 1.5f}, 24);
  wLamp({385, 5, 1010}, {1.1f, 1, .8f}, 14);
  wLamp({385, 5, 1045}, {1.1f, 1, .8f}, 14);
}

// ---- the post office: twenty columns' worth of granite over a full-width flight of steps, and a truck run straight through the mail hall ----
void Kit::postOffice(const Block &b, bool nr) {
  wStreet(b, nr);
  const float x0 = 101, xb = 229, z0 = b.z0 + 5.5f, z1 = b.z1 - 5.5f, zc = 1027.5f, F = 3.4f, H = 23, xs = 239.2f, gap = 4.9f, ceil = 9.4f;
  Finish gr = S(0xc8bca4, M_STONE, .85f, 0, .9f), lt = S(0xd6ccb6, M_STONE, .8f, 0, .7f), wall = S(0xc0b49c, M_STONE, .85f, 0, .6f);
  MB m = mb();
  Poly full = wRect(x0, xb, z0, z1);
  for (auto &w : wWalls(full)) {
    bool east = w.n.x > .9f, west = w.n.x < -.9f;
    MB q = wAt(w);
    q.st = wall;
    float c = w.w * .5f, g = gap + .1f, y0 = east ? F : 0;
    if (east || west) {
      q.quad({0, 0, 0}, {c - g, 0, 0}, {c - g, H, 0}, {0, H, 0});
      q.quad({c + g, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {c + g, H, 0});
      q.quad({c - g, y0 + (east ? 6 : 5.2f), 0}, {c + g, y0 + (east ? 6 : 5.2f), 0}, {c + g, H, 0}, {c - g, H, 0});
    } else
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {0, H, 0});
    wBelt(w, H - 3.6f, .5f, .4f, lt);
    wBelt(w, H - 1, 1, 1, lt);
    if (west) {
      q.st = gr;
      q.bbox({-.3f, 0, 0}, {c - g, 1.2f, .3f}, 16);
      q.bbox({c + g, 0, 0}, {w.w + .3f, 1.2f, .3f}, 16);
    } else
      wBelt(w, 0, 1.2f, .3f, gr);
    if (nr && !east) {
      int nd = (int)(w.w / 1.1f);
      q.st = lt;
      for (int i = 0; i <= nd; i++) {
        float a = lerp(.4f, w.w - .4f, (float)i / nd);
        q.bbox({a - .2f, H - 1.6f, 0}, {a + .2f, H - 1, .8f}, 24);
      }
    }
    if (east) continue;
    int n = west ? 9 : 22;
    float bw = w.w / n;
    for (int i = 0; i < n; i++) {
      float a = (i + .5f) * bw;
      if (west && fabsf(a - c) < g + 1.4f) continue;
      Finish glass = S(0xffffff, M_WINDOW, .1f);
      if (nr) {
        wArch(q, a, 7.6f, bw * .5f, 9.8f, glass, lt, .3f, i * 9.3f, 2);
        q.st = lt;
        q.bbox({a - bw * .5f - .45f, 1.2f, 0}, {a - bw * .5f + .45f, H - 3.6f, .36f}, 16);
        q.bbox({a - bw * .5f - .6f, H - 4.6f, 0}, {a - bw * .5f + .6f, H - 3.6f, .5f}, 16);
        if (west)
          rollGate(q, a - 1.9f, 0, 3.8f, 4.2f, twGate, i);
        else
          barWindow(q, a - 1.1f, 2.2f, 2.2f, 2.6f, i);
      } else {
        q.st = lt;
        q.quad({a - bw * .33f, 7.4f, .02f}, {a + bw * .33f, 7.4f, .02f}, {a + bw * .33f, 17.6f, .02f}, {a - bw * .33f, 17.6f, .02f});
        q.st = glass;
        q.quadUV({a - bw * .25f, 7.6f, .06f}, {a + bw * .25f, 7.6f, .06f}, {a + bw * .25f, 17, .06f}, {a - bw * .25f, 17, .06f},
                 {i * 9.3f, 7.6f, i * 9.3f + bw * .5f, 17});
      }
    }
  }
  padPoly(full, CURB + H, S(0x6a655c, M_ROOF, .9f), Finish(), 0);
  wMass(wRect(120, 205, z0 + 9, z1 - 9), H, H + 7, wStyle(1, 0xb8ac94), 5, nr);
  if (nr) {
    wBalustrade({x0, CURB + H, z0 - .2f}, {xb, CURB + H, z0 - .2f}, lt, 1.1f, false);
    wBalustrade({x0, CURB + H, z1 + .2f}, {xb, CURB + H, z1 + .2f}, lt, 1.1f, false);
  }
  // portico: pavilions at the ends, five pairs of columns, a wide middle bay
  m.st = gr;
  m.quad({xb, CURB + F, z1}, {xs, CURB + F, z1}, {xs, CURB + F, z0}, {xb, CURB + F, z0});
  m.quad({xb, 0, z1}, {xs, 0, z1}, {xs, CURB + F, z1}, {xb, CURB + F, z1});
  m.quad({xs, 0, z0}, {xb, 0, z0}, {xb, CURB + F, z0}, {xs, CURB + F, z0});
  for (float s : {-1.f, 1.f}) {
    float a = s < 0 ? z0 : z1 - 6, c = a + 6;
    Poly pv = wRect(xb, xs - .6f, a, c);
    for (auto &w : wWalls(pv)) {
      MB q = wAt(w);
      q.st = wall;
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {0, H, 0});
      wBelt(w, H - 1, 1, 1, lt);
      wBelt(w, H - 3.6f, .5f, .4f, lt);
      if (nr && w.n.x > .9f) {
        wArch(q, w.w * .5f, F + 1, 2.4f, 8.5f, S(0x4a443a, M_STONE, .8f, 0, 1), lt, .35f, 0, 0);
        wFigure(q, {w.w * .5f, F + 1, .45f}, -PI / 2, 3.4f, S(0xd8d0bc, M_RUBBER, .8f));
      }
    }
    if (nr) solidBox({xb, 0, a}, {xs - .6f, CURB + H, c}, SF_CONCRETE);
  }
  m.st = lt;
  m.bbox({xb, CURB + 17.4f, z0 + 6}, {xs - .7f, CURB + H - .02f, z1 - 6}, 1);
  {
    WWall w = wSide({xs - .7f, z1 - 6}, {xs - .7f, z0 + 6});
    wBelt(w, H - 1, 1, 1, lt);
    wBelt(w, 17.4f, .4f, .25f, lt);
    MB q = wAt(w);
    decal(q, {.6f, 18.8f, .06f}, {w.w - 1.2f, 0, 0}, {0, 1.25f, 0}, twCarve[0]);
    if (nr) {
      int nd = (int)(w.w / 1.1f);
      q.st = lt;
      for (int i = 0; i <= nd; i++) {
        float a = w.w * i / nd;
        q.bbox({a - .2f, H - 1.6f, 0}, {a + .2f, H - 1, .8f}, 24);
      }
      wBalustrade({xs - 1, CURB + H, z0}, {xs - 1, CURB + H, z1}, lt, 1.1f, false);
    }
    wName(w, w.w * .5f, 20.4f, 1.3f, twName[3], .02f, .1f);
  }
  for (int i = 0; i < 5; i++)
    for (float s : {-1.f, 1.f}) {
      vec3 c{xs - 2, CURB + F, zc + s * (gap + 1 + i * 3.35f)};
      if (c.z < z0 + 6.4f || c.z > z1 - 6.4f) continue;
      if (nr) {
        wColumn(m, c, .74f, 14, lt, 16);
        solid(SOL_CYL, c, {.8f, 0, .8f}, 0, 0, CURB + 17.4f, CURB + 17.4f, SF_CONCRETE);
      } else {
        m.st = lt;
        m.cyl(c, c + vec3{0, 14, 0}, .8f, .72f, 8, false);
      }
    }
  if (nr) {
    MB q = wAt(wSide({xb, z1}, {xb, z0}));
    for (int i = 0; i < 4; i++)
      for (float s : {-1.f, 1.f}) {
        float a = (z1 - z0) * .5f + s * (gap + 2.8f + i * 3.35f);
        if (fabsf(a - 25) > 18) continue;
        wArch(q, a, F, 1.9f, 6.4f, S(0xffffff, M_WINDOW, .1f), lt, .2f, i * 12.4f, 1);
        m.st = S(0xffe0a8, M_GLOW, .5f, .16f);
        vec3 l{xb + 4.5f, CURB + 14.5f, zc + s * (gap + 2.8f + i * 3.35f)};
        m.ball(l, {.32f, .42f, .32f}, 10, 7);
        m.st = S(0x6a5a3a, M_METAL, .4f, 0, .7f);
        m.cyl(l, l + vec3{0, 2.9f, 0}, .03f, .03f, 5, false);
      }
  }
  // two flights with a landing between, cheek walls and bronze rails
  const int N = 10;
  const float rs = .17f, tr = .36f, land = 2.6f, xf = xs + 2 * N * tr + land;
  if (nr) {
    float w2 = (z1 - z0) * .5f;
    solidBox({xb, 0, z0}, {xs, CURB + F, z1}, SF_CONCRETE);
    solidBox({xs + N * tr, 0, z0}, {xs + N * tr + land, CURB + N * rs, z1}, SF_CONCRETE);
    m.st = gr;
    m.quad({xs + N * tr, CURB + N * rs, z1}, {xs + N * tr + land, CURB + N * rs, z1}, {xs + N * tr + land, CURB + N * rs, z0},
           {xs + N * tr, CURB + N * rs, z0});
    wSteps({xf, CURB, zc}, PI, N, rs, tr, w2 - .8f, gr);
    wSteps({xs + N * tr, CURB + N * rs, zc}, PI, N, rs, tr, w2 - .8f, gr);
    for (float s : {-1.f, 1.f}) {
      float zq = zc + s * (w2 - .4f);
      wHubba({xf, CURB, zq}, {xs + N * tr + land, CURB + N * rs, zq}, .4f, .5f, lt);
      wHubba({xs + N * tr, CURB + N * rs, zq}, {xs, CURB + F, zq}, .4f, .5f, lt);
      ledge({xs + N * tr, CURB + N * rs, zq - .4f}, {xs + N * tr + land, CURB + N * rs + .5f, zq + .4f}, lt, SF_CONCRETE, "Post Office Ledge", lt, false);
      float zr = zc + s * 12.5f;
      for (int f = 0; f < 2; f++) {
        vec3 a = f ? vec3{xs + N * tr, CURB + N * rs + .82f, zr} : vec3{xf, CURB + .82f, zr}, d{a.x - N * tr, a.y + N * rs, zr}, e{d.x - .5f, d.y, zr};
        m.st = S(0x8a6a34, M_METAL, .35f, 0, .8f);
        m.cyl(a - vec3{0, .035f, 0}, d - vec3{0, .035f, 0}, .036f, .036f, 8);
        m.cyl(d - vec3{0, .035f, 0}, e - vec3{0, .035f, 0}, .036f, .036f, 8);
        for (vec3 p : {a, lerp(a, d, .5f), d}) m.cyl({p.x, p.y - .95f, p.z}, {p.x, p.y - .04f, p.z}, .028f, .028f, 6, false);
        rail({e, d, a}, SF_METAL, "Post Office Handrail");
      }
    }
  } else {
    m.st = gr;
    float hy = N * rs, xa = xs + N * tr, xc = xa + land;
    m.quad({xf, CURB, z1}, {xf, CURB, z0}, {xc, CURB + hy, z0}, {xc, CURB + hy, z1});
    m.quad({xc, CURB + hy, z1}, {xc, CURB + hy, z0}, {xa, CURB + hy, z0}, {xa, CURB + hy, z1});
    m.quad({xa, CURB + hy, z1}, {xa, CURB + hy, z0}, {xs, CURB + F, z0}, {xs, CURB + F, z1});
    return;
  }
  // the mail run: in from 9th Avenue at street level, up a ramp through the sorting hall and out between the columns
  for (float s : {-1.f, 1.f}) {
    float a = s < 0 ? z0 : zc + gap, c = s < 0 ? zc - gap : z1;
    solidBox({x0, 0, a}, {xb, CURB + H, c}, SF_CONCRETE);
  }
  solidBox({x0, CURB + ceil, zc - gap}, {xb, CURB + H, zc + gap}, SF_CONCRETE);
  const float r0 = 150, r1 = 192;
  m.st = S(0x8a8680, M_SIDEWALK, .9f);
  m.quad({x0, CURB + .006f, zc + gap}, {r0, CURB + .006f, zc + gap}, {r0, CURB + .006f, zc - gap}, {x0, CURB + .006f, zc - gap});
  wSlope({r0, CURB, zc}, {r1, CURB + F, zc}, gap, S(0x7a766e, M_ASPHALT, .9f), gr, SF_ASPHALT, true);
  m.st = S(0x9a948a, M_SIDEWALK, .9f);
  m.quad({r1, CURB + F, zc + gap}, {xb, CURB + F, zc + gap}, {xb, CURB + F, zc - gap}, {r1, CURB + F, zc - gap});
  solidBox({r1, 0, zc - gap}, {xb, CURB + F, zc + gap}, SF_CONCRETE);
  for (float s : {-1.f, 1.f}) {
    float zq = zc + s * gap;
    WWall w = s < 0 ? wSide({x0, zq}, {xb, zq}) : wSide({xb, zq}, {x0, zq});
    MB q = wAt(w);
    q.st = S(0xa8b0a4, M_BRICK, .7f, 0, .5f);
    q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, ceil, 0}, {0, ceil, 0});
    Rng r(s > 0 ? 5 : 6);
    for (float x = 4; x < w.w - 4; x += 8) {
      float wx = s < 0 ? x0 + x : xb - x, fy = wx < r0 ? 0 : wx > r1 ? F : F * (wx - r0) / (r1 - r0);
      q.st = S(0x6a706a, M_METAL, .5f, 0, .3f);
      q.bbox({x - .2f, 0, 0}, {x + .2f, ceil, .3f}, 16);
      if (wx > r0 - 6 && wx < r1 + 4) continue;
      float hx = 2.9f;
      for (int j = 0; j < 4; j++) {
        q.st = S(0x7a8286, M_METAL, .5f, 0, .5f);
        q.bbox({x + .7f, fy + .3f + j * .65f, 0}, {x + .7f + hx * 1.9f, fy + .35f + j * .65f, .32f}, 16);
        for (int c = 0; c < 9; c++)
          if (r.chance(.8f)) {
            static const unsigned mc[] = {0xc8a468, 0xe8e4d8, 0xa87c44, 0x6a86a8, 0xd8c8a0};
            float e = x + .8f + c * .6f, h = r.r(.2f, .5f);
            q.st = S(mc[r.i(5)], M_PLAIN, .8f);
            q.bbox({e, fy + .35f + j * .65f, .04f}, {e + r.r(.3f, .52f), fy + .35f + j * .65f + h, .28f}, 20);
          }
      }
    }
    if (s > 0) {
      q.st = S(0x3a3e40, M_METAL, .5f, 0, .5f);
      q.cyl({3, 7.4f, .8f}, {w.w - 3, 7.4f, .8f}, .16f, .16f, 8, false);
      q.cyl({3, 7, .5f}, {w.w - 3, 7, .5f}, .09f, .09f, 6, false);
    }
  }
  m.st = S(0x8a8c88, M_PLAIN, .8f, .02f);
  m.quad({x0, CURB + ceil, zc - gap}, {xb, CURB + ceil, zc - gap}, {xb, CURB + ceil, zc + gap}, {x0, CURB + ceil, zc + gap});
  for (float x = x0 + 6; x < xb; x += 9) {
    m.st = S(0xf4fff0, M_GLOW, .5f, .26f);
    m.bbox({x, CURB + ceil - .5f, zc - .14f}, {x + 3, CURB + ceil - .42f, zc + .14f});
    m.st = S(0x5a5e60, M_METAL, .5f);
    m.bbox({x - .1f, CURB + ceil - .42f, zc - .3f}, {x + 3.1f, CURB + ceil - .3f, zc + .3f});
  }
  for (float x = x0 + 10; x < xb; x += 22) wLamp({x, CURB + ceil - 1.2f, zc}, {1.1f, 1.2f, 1}, 15);
  WWall w = wFace(full, {-1, 0});
  wBoard(w, w.w * .5f - 6, 5.6f, 12, 1.55f, twName[9], .06f, nr, .3f);
  wBoard(w, w.w * .5f - gap - 4.4f, 5.4f, 3, 1.5f, twWork[2], .05f, nr, .2f);
  {
    MB q = wAt(w);
    for (float s : {-1.f, 1.f}) {
      q.st = S(0xf5c518, M_METAL, .5f);
      q.cyl({w.w * .5f + s * (gap - .3f), 0, .4f}, {w.w * .5f + s * (gap - .3f), 1.1f, .4f}, .13f, .13f, 10);
    }
  }
  for (float s : {-1.f, 1.f}) solid(SOL_CYL, {x0 - .4f, 0, zc + s * (gap - .3f)}, {.15f, 0, .15f}, 0, 0, 1.2f, 1.2f, SF_METAL, true);
  wLamp({x0 - 4, 6, zc}, {1.3f, 1, .6f}, 14);
  for (float s : {-15.f, 0.f, 15.f}) wLamp({xb + 6, CURB + 13, zc + s}, {1.6f, 1.25f, .8f}, 20);
  prop(PR_MAILBOX, {253, CURB, z0 + 4}, 0);
  prop(PR_MAILBOX, {253, CURB, z0 + 5}, 0);
  prop(PR_MAILBOX, {253, CURB, z1 - 4}, 0);
  wFlag({252.4f, CURB, z0 + 1}, 15, 4);
  wFlag({252.4f, CURB, z1 - 1}, 15, 5);
}

// ---- the bus terminal: two wings joined over 41st Street, steel X-trusses, a ramp up to rooftop parking and a gap to jump between the roofs ----
void Kit::wTruss(const WWall &w, float x0, float x1, float y0, float y1, float bay, bool nr, float out) {
  MB m = wAt(w);
  m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
  int n = std::max(1, (int)roundf((x1 - x0) / bay));
  float bw = (x1 - x0) / n;
  for (float y : {y0, y1}) m.bbox({x0 - .3f, y - .4f, out - .35f}, {x1 + .3f, y + .4f, out + .35f});
  for (int i = 0; i < n; i++) {
    float a = x0 + i * bw;
    wBeam(m, {a + .2f, y0, out}, {a + bw - .2f, y1, out}, .26f, .34f);
    wBeam(m, {a + bw - .2f, y0, out + .02f}, {a + .2f, y1, out + .02f}, .26f, .34f);
  }
  for (int i = 0; i <= n; i++) {
    float a = x0 + i * bw;
    m.bbox({a - .28f, y0, out - .3f}, {a + .28f, y1, out + .3f}, 12);
    if (nr)
      for (float y : {y0, y1}) m.bbox({a - .7f, y - .75f, out + .34f}, {a + .7f, y + .75f, out + .42f}, 16);
  }
  if (nr)
    for (int i = 0; i < n; i++) {
      float a = x0 + (i + .5f) * bw, y = (y0 + y1) * .5f;
      m.bbox({a - .6f, y - .6f, out + .34f}, {a + .6f, y + .6f, out + .44f}, 16);
    }
}

void Kit::wCoach(vec3 p, float yaw, unsigned stripe) {
  MB m = mb();
  m.X = mAt(p, yaw);
  m.st = S(0xd8dadc, M_CARPAINT, .35f);
  m.bbox({-5.9f, .42f, -1.27f}, {5.9f, 3.05f, 1.27f}, 0);
  m.st = S(0xc8cacc, M_CARPAINT, .4f);
  m.bbox({-5.7f, 3.05f, -1.12f}, {5.6f, 3.28f, 1.12f});
  m.st = S(stripe, M_CARPAINT, .4f);
  for (float s : {-1.f, 1.f}) {
    m.bbox({-5.92f, .95f, s * 1.28f - .01f}, {5.92f, 1.32f, s * 1.28f + .01f});
    m.st = S(0x1a2024, M_CARPAINT, .1f);
    m.bbox({-5.3f, 1.55f, s * 1.285f - .01f}, {5.5f, 2.75f, s * 1.285f + .01f});
    m.st = S(0x9a9ea0, M_METAL, .4f, 0, .7f);
    for (int i = 0; i < 7; i++) m.bbox({-5.3f + i * 1.8f - .03f, 1.55f, s * 1.3f - .012f}, {-5.3f + i * 1.8f + .03f, 2.75f, s * 1.3f + .012f});
    m.st = S(stripe, M_CARPAINT, .4f);
  }
  m.st = S(0x1a2024, M_CARPAINT, .1f);
  m.bbox({5.88f, 1.35f, -1.15f}, {5.93f, 2.8f, 1.15f});
  m.bbox({-5.93f, 1.9f, -.9f}, {-5.88f, 2.7f, .9f});
  m.st = S(0x202224, M_RUBBER, .9f);
  for (float x : {-3.6f, -2.5f, 3.9f})
    for (float s : {-1.f, 1.f}) m.cyl({x, .5f, s * 1.0f}, {x, .5f, s * 1.29f}, .5f, .5f, 14);
  for (float s : {-.95f, .95f}) {
    m.st = S(0xfff4d8, M_GLOW, .3f, .02f);
    m.bbox({5.9f, .8f, s - .18f}, {5.94f, 1.02f, s + .18f});
    m.st = S(0xb01810, M_PLAIN, .4f);
    m.bbox({-5.94f, .9f, s - .14f}, {-5.9f, 1.3f, s + .14f});
  }
  decal(m, {5.95f, 2.82f, .9f}, {0, 0, -1.8f}, {0, .2f, 0}, twBus[2], .1f);
  solid(SOL_BOX, p, {5.9f, 0, 1.27f}, yaw, p.y, p.y + 3.28f, p.y + 3.28f, SF_METAL);
}

void Kit::busTerminal(const Block &b, bool nr) {
  wStreet(b, nr);
  const float R1 = 13.4f, RN = 12.2f, L2 = 6.7f, zN0 = 394.5f, zN1 = 449.5f, zS0 = 462.5f, zS1 = 520.5f, x0 = 101, x1 = 251;
  MB m = mb();
  Finish conc = S(0x8e8a82, M_STONE, .85f, 0, 1), deck = S(0x7a7874, M_ASPHALT, .9f), louv = S(0x4a4640, M_CORRUGATE, .6f),
         side = S(0x7a756c, M_STONE, .85f, 0, .8f);
  auto parapet = [&](vec3 a, vec3 c) {
    vec3 d = norm(c - a), s = vec3{-d.z, 0, d.x} * .15f;
    m.st = conc;
    vec3 u{0, .95f, 0};
    m.quad(a + s, c + s, c + s + u, a + s + u);
    m.quad(c - s, a - s, a - s + u, c - s + u);
    m.quad(a + s + u, c + s + u, c - s + u, a - s + u);
    m.quad(a - s, a + s, a + s + u, a - s + u);
    m.quad(c + s, c - s, c - s + u, c + s + u);
    if (nr) {
      float L = len(flat(c - a));
      solid(SOL_BOX, (a + c) * .5f, {L * .5f, 0, .15f}, atan2f(d.z, d.x), std::min(a.y, c.y) - .3f, std::max(a.y, c.y) + .95f, std::max(a.y, c.y) + .95f,
            SF_CONCRETE, true);
      if (fabsf(a.y - c.y) < .1f) rail({a + u, c + u}, SF_CONCRETE, "Roof Parapet");
    }
  };
  auto stalls = [&](float xa, float xb, float z, float d, float y) {
    if (nr)
      for (float x = xa; x <= xb; x += 2.7f) line(x, z, x, z + d, .1f, 0xe8e4d8, y + .02f);
  };
  auto post = [&](float x, float z, float y) {
    if (!nr) return;
    m.st = S(0x5a5e60, M_METAL, .5f, 0, .4f);
    m.cyl({x, y, z}, {x, y + 6, z}, .09f, .06f, 8);
    m.st = S(0xffe0a8, M_GLOW, .5f, .3f);
    m.bbox({x - .7f, y + 5.95f, z - .16f}, {x + .7f, y + 6.05f, z + .16f});
    solid(SOL_CYL, {x, 0, z}, {.12f, 0, .12f}, 0, y, y + 6, y + 6, SF_METAL, true);
    wLamp({x, y + 5.4f, z}, {1.5f, 1.2f, .8f}, 18);
  };
  if (b.n == 41) {  // north wing: concourse below, buses in the middle, parking on top
    Poly lo = wRect(x0, x1, zN0, 444.5f), up = wRect(x0, x1, zN0, zN1);
    wMass(up, L2 - .4f, RN, louv, 0, nr, WM_PLAINTOP | WM_NOSOLID);
    m.st = side;
    m.quad({x0, CURB + L2 - .4f, 444.5f}, {x1, CURB + L2 - .4f, 444.5f}, {x1, CURB + L2 - .4f, zN1}, {x0, CURB + L2 - .4f, zN1});
    padPoly(up, CURB + RN + .01f, deck, Finish(), 0);
    if (nr) {
      solidPoly(lo, 0, CURB + RN, SF_ASPHALT);
      solidBox({x0, CURB + L2 - .4f, 444}, {x1, CURB + RN, zN1}, SF_ASPHALT);
    }
    for (auto &w : wWalls(lo)) {
      MB q = wAt(w);
      q.st = side;
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, L2, 0}, {0, L2, 0});
      bool south = w.n.z > .5f;
      if (!south) wGlass(w, 1, w.w - 1, 2, nr, 4.4f);
      if (south && nr) {
        for (int i = 0; i < 12; i++) {
          float a = 5 + i * 12.f;
          if (i % 3 == 1)
            rollGate(q, a, 0, 7, 4.6f, twGate, i);
          else {
            q.st = S(0x0c0d0e, M_PLAIN, .9f);
            q.quad({a, 0, .04f}, {a + 7, 0, .04f}, {a + 7, 4.6f, .04f}, {a, 4.6f, .04f});
            q.st = S(0xf5c518, M_METAL, .5f);
            for (float e : {a - .15f, a + 7}) q.bbox({e, 0, 0}, {e + .15f, 4.7f, .2f}, 16);
            q.bbox({a - .15f, 4.6f, 0}, {a + 7.15f, 4.8f, .2f}, 16);
            float c = a + 3.5f;
            q.st = S(0xd4d6d8, M_CARPAINT, .35f);
            q.bbox({c - 1.27f, .4f, 0}, {c + 1.27f, 3.3f, .5f}, 16);
            q.st = S(0x161c20, M_CARPAINT, .1f);
            q.bbox({c - 1.15f, 1.3f, .5f}, {c + 1.15f, 2.72f, .53f}, 16);
            q.st = S(i & 1 ? 0x1f4fae : 0xb0301c, M_CARPAINT, .4f);
            q.bbox({c - 1.27f, .9f, .5f}, {c + 1.27f, 1.18f, .52f}, 16);
            decal(q, {c - .9f, 2.84f, .52f}, {1.8f, 0, 0}, {0, .36f, 0},
                  {twBus[2].x, lerp(twBus[2].y, twBus[2].w, .08f + (i % 5) * .175f), twBus[2].z, lerp(twBus[2].y, twBus[2].w, .24f + (i % 5) * .175f)}, .2f);
            q.st = S(0xfff0d0, M_GLOW, .4f, .3f);
            for (float e : {-.9f, .9f}) q.bbox({c + e - .17f, .62f, .5f}, {c + e + .17f, .82f, .53f}, 16);
          }
          decal(q, {a + 8.2f, 2.4f, .06f}, {2.4f, 0, 0}, {0, 1.17f, 0}, twBus[i % 3], .07f);
        }
      }
    }
    for (auto &w : wWalls(up)) {
      if (w.n.z > .5f)
        wTruss(w, .5f, w.w - .5f, L2 + .2f, RN + .2f, 9.6f, nr, .35f);
      else {
        wTruss(w, .5f, w.w - .5f, L2 + .2f, RN + 6.8f, 9.6f, nr);
      }
    }
    WWall n = wFace(up, {0, -1}), e = wFace(up, {1, 0});
    wBoard(e, e.w * .5f - 15, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
    wBoard(n, n.w - 46, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
    wBoard(n, 18, 8.4f, 18, 9, twWide[1], .08f, nr, 1.8f);
    wBoard(n, 60, 8.4f, 18, 9, twWide[0], .08f, nr, 1.8f, 10);
    wBoard(e, 4, 8.4f, 15, 7.5f, twWide[7], .08f, nr, 1.8f);
    Poly pent = wRect(108, 150, zN0 + 3, zN0 + 17);
    wMass(pent, RN, RN + 7, S(0x7a6a58, M_BRICK, .9f, 0, .5f), 61, nr);
    wName(wFace(pent, {0, 1}), 21, RN + 4.4f, 2, twName[2], .1f);
    parapet({x0, CURB + RN, zN1}, {172, CURB + RN, zN1});
    parapet({196, CURB + RN, zN1}, {204, CURB + RN, zN1});
    parapet({218, CURB + RN, zN1}, {x1, CURB + RN, zN1});
    parapet({x0, CURB + RN, zN0}, {x0, CURB + RN, zN1});
    parapet({x1, CURB + RN, zN0}, {x1, CURB + RN, zN1});
    parapet({x0, CURB + RN, zN0}, {x1, CURB + RN, zN0});
    stalls(156, 200, zN0 + 1.5f, 5, CURB + RN);
    stalls(216, 248, zN0 + 1.5f, 5, CURB + RN);
    stalls(110, 160, 432, 5, CURB + RN);
    post(160, 420, CURB + RN);
    post(238, 420, CURB + RN);
    post(200, 404, CURB + RN);
    post(120, 440, CURB + RN);
    wSlope({211, CURB + RN, zN1 - .1f}, {211, CURB + R1, zS0 + .1f}, 7, deck, side, SF_ASPHALT, nr, .7f);
    for (float s : {-7.f, 7.f}) parapet({211 + s, CURB + RN, zN1}, {211 + s, CURB + R1, zS0});
    m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
    for (float s : {-7.3f, 7.3f})
      for (int i = 0; i < 2; i++) wBeam(m, {211 + s, CURB + RN - (i ? .4f : 5), zN1}, {211 + s, CURB + R1 - (i ? 5.6f : .6f), zS0}, .22f, .3f);
    if (nr) {
      for (float x : {125.f, 151.f, 176.f}) parapet({x, CURB + RN, 414}, {x, CURB + RN, 424});
      ledge({222, CURB + RN, 432}, {232, CURB + RN + .45f, 433.2f}, conc, SF_CONCRETE, "Roof Ledge", conc, false);
      wLamp({x1 + 6, 6, 420}, {1.1f, 1.2f, 1.7f}, 24);
      wLamp({210, 6, zN0 - 4}, {1.2f, 1.2f, 1.6f}, 22);
      for (float x : {120.f, 160.f, 200.f, 240.f}) wLamp({x, 5.6f, 453}, {1.1f, 1.2f, .9f}, 16);
      m.st = S(0xf4fff0, M_GLOW, .5f, .25f);
      for (float x = 106; x < 250; x += 12) m.bbox({x, CURB + L2 - .55f, 446.6f}, {x + 3, CURB + L2 - .45f, 446.9f});
      prop(PR_CONE, {184, CURB + RN, 440}, 0);
      prop(PR_SHELTER, {120, CURB, 446.6f}, PI);
      prop(PR_SHELTER, {166, CURB, 446.6f}, PI);
    }
    return;
  }
  // south wing: ramps at the west end, the hall at the east
  const float xh = 172;
  Poly lo = wRect(xh, x1, 467.5f, zS1), up = wRect(xh, x1, zS0, zS1), arm = wRect(x0, xh, zS0, 485);
  padPoly(up, CURB + R1 + .01f, deck, Finish(), 0);
  padPoly(arm, CURB + R1 + .01f, deck, Finish(), 0);
  Poly hall = wRect(197, x1, 467.5f, zS1);
  for (auto &w : wWalls(hall)) {
    MB q = wAt(w);
    q.st = side;
    q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, L2, 0}, {0, L2, 0});
    q.st = louv;
    q.quad({0, L2, 0}, {w.w, L2, 0}, {w.w, R1, 0}, {0, R1, 0});
    if (w.n.x > .5f || w.n.z > .5f) wGlass(w, 1, w.w - 1, 5, nr, 4.4f);
  }
  m.st = side;
  m.quad({x0, CURB + R1 - .9f, zS0}, {x1, CURB + R1 - .9f, zS0}, {x1, CURB + R1 - .9f, 467.5f}, {x0, CURB + R1 - .9f, 467.5f});
  m.quad({x0, CURB + R1 - .9f, 467.5f}, {197, CURB + R1 - .9f, 467.5f}, {197, CURB + R1 - .9f, 485}, {x0, CURB + R1 - .9f, 485});
  m.quad({xh, CURB + R1 - .9f, 485}, {197, CURB + R1 - .9f, 485}, {197, CURB + R1 - .9f, zS1}, {xh, CURB + R1 - .9f, zS1});
  if (nr) {
    solidPoly(hall, 0, CURB + R1, SF_ASPHALT);
    solidBox({x0, CURB + R1 - .9f, zS0}, {x1, CURB + R1, 485}, SF_ASPHALT);
    solidBox({xh, CURB + R1 - .9f, 485}, {x1, CURB + R1, zS1}, SF_ASPHALT);
  }
  for (auto &w : wWalls(wRect(x0, x1, zS0, zS1))) {
    bool west = w.n.x < -.5f, south = w.n.z > .5f;
    if (west)
      wTruss(w, .5f, w.w - 36, L2 + .2f, R1 + .2f, 9.6f, nr, .5f);
    else if (south) {
      wTruss(w, .5f, 71, 7.4f, R1 + .2f, 9.6f, nr, .5f);
      wTruss(w, 71, w.w - .5f, L2 + .2f, R1 + 6.8f, 9.6f, nr);
    } else if (w.n.x > .5f)
      wTruss(w, .5f, w.w - .5f, L2 + .2f, R1 + 6.8f, 9.6f, nr);
    else
      wTruss(w, .5f, w.w - .5f, L2 + .8f, R1 + .2f, 9.6f, nr, .35f);
    if (w.n.x > .5f) {
      wBoard(w, w.w * .5f - 15, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
      wBoard(w, w.w * .5f - 12, 10.5f, 24, 9.5f, twWide[0], .1f, nr, 1.8f, 13);
    }
  }
  // way up: east along the south side, round on the middle level, back west, round again and onto the roof
  const float za = 511.7f, zb = 495.4f, hw = 7.6f;
  Finish rd = S(0x74726e, M_ASPHALT, .9f);
  wSlope({x0 + .3f, CURB, za}, {x0 + 67, CURB + L2, za}, hw, rd, side, SF_ASPHALT, nr);
  m.st = side;
  m.bbox({x0 + 67, 0, 485}, {197, CURB + L2, zS1}, 6);
  padPoly(wRect(x0 + 67, 197, 485, zS1), CURB + L2 + .01f, rd, Finish(), 0);
  if (nr) solidBox({x0 + 67, 0, 485}, {197, CURB + L2, zS1}, SF_ASPHALT);
  wSlope({xh, CURB + L2, zb}, {119, CURB + R1, zb}, hw, rd, side, SF_ASPHALT, nr);
  padPoly(wRect(x0, 119, 484.9f, 503.4f), CURB + R1 + .01f, deck, Finish(), 0);
  m.st = side;
  m.quad({119, 0, 503.4f}, {x0, 0, 503.4f}, {x0, CURB + R1, 503.4f}, {119, CURB + R1, 503.4f});
  m.quad({x0, 0, 485}, {x0, 0, 503.4f}, {x0, CURB + R1, 503.4f}, {x0, CURB + R1, 485});
  m.quad({x0, 0, 467.5f}, {x0, 0, 485}, {x0, CURB + R1, 485}, {x0, CURB + R1, 467.5f});
  m.quad({197, 0, 467.5f}, {x0, 0, 467.5f}, {x0, CURB + R1, 467.5f}, {197, CURB + R1, 467.5f});
  m.quad({x0, 0, 485}, {xh, 0, 485}, {xh, CURB + R1, 485}, {x0, CURB + R1, 485});
  if (nr) {
    solidBox({x0, 0, 484.9f}, {119, CURB + R1, 503.6f}, SF_ASPHALT);
    solidBox({x0, 0, 467.5f}, {197, CURB + R1, 485}, SF_ASPHALT);
  }
  parapet({x0 + 1, CURB + .1f, zS1 - .4f}, {x0 + 67, CURB + L2, zS1 - .4f});
  parapet({x0 + 67, CURB + L2, zS1 - .4f}, {197, CURB + L2, zS1 - .4f});
  parapet({x0, CURB + R1, 503.4f}, {119, CURB + R1, 503.4f});
  parapet({x0, CURB + R1, zS0}, {x0, CURB + R1, 503.4f});
  parapet({119, CURB + R1, 503.4f}, {166, CURB + L2 + .8f, 503.4f});
  parapet({xh, CURB + R1, 485.2f}, {121, CURB + R1, 485.2f});
  parapet({xh, CURB + R1, 485.2f}, {xh, CURB + R1, zS1});
  parapet({xh, CURB + R1, zS1 - .4f}, {x1, CURB + R1, zS1 - .4f});
  parapet({x1, CURB + R1, zS0}, {x1, CURB + R1, zS1});
  parapet({x0, CURB + R1, zS0}, {178, CURB + R1, zS0});
  parapet({190, CURB + R1, zS0}, {204, CURB + R1, zS0});
  parapet({218, CURB + R1, zS0}, {x1, CURB + R1, zS0});
  Poly pent = wRect(222, 246, 496, 512);
  wMass(pent, R1, R1 + 6, S(0x7a6a58, M_BRICK, .9f, 0, .5f), 62, nr);
  wBoard(wFace(pent, {0, -1}), 1, R1 + .8f, 12, 5, twWide[4], .08f, nr, .3f);
  stalls(196, 220, 514.8f, 5, CURB + R1);
  stalls(222, 248, 470, 5, CURB + R1);
  stalls(104, 166, 464.5f, 5, CURB + R1);
  // the gap: a plywood and scaffold kicker on the edge of the roof, pointing across 41st Street at the other wing
  Finish ply = S(0xb8905c, M_PLY, .55f), wd = S(0x7c5c38, M_WOOD, .8f);
  wSlope({184, CURB + R1, 471.6f}, {184, CURB + R1 + 1.15f, zS0 - .4f}, 3.2f, ply, wd, SF_WOOD, nr, 0);
  if (!nr) return;
  m.st = S(0xf0641a, M_METAL, .5f);
  for (float s : {-1.f, 1.f}) {
    for (float z : {463.f, 467.f}) m.cyl({184 + s * 3.4f, CURB + R1, z}, {184 + s * 3.4f, CURB + R1 + 2.4f, z}, .04f, .04f, 6);
    m.cyl({184 + s * 3.4f, CURB + R1 + 2.3f, 463}, {184 + s * 3.4f, CURB + R1 + 2.3f, 467}, .04f, .04f, 6);
  }
  for (float s : {-1.f, 1.f}) sign({184 + s * 5.4f - 1, CURB + R1 + 1.1f, 463.4f}, {2, 0, 0}, {0, .97f, 0}, twWork[s > 0 ? 0 : 1], .03f, {1, 1, 1}, true);
  for (int i = 0; i < 5; i++)
    for (float s : {-1.f, 1.f}) prop(PR_CONE, {184 + s * (4.2f - i * .1f), CURB + R1, 474 + i * 3.f}, 0);
  m.st = S(0x5a5e60, M_METAL, .5f, 0, .4f);
  for (float z : {484.f, zb + 7.9f, zS1 - 1.2f})
    for (float x = 124; x < xh; x += 12) {
      if (z > 484.5f && z < 504) continue;
      m.bbox({x - .25f, CURB + L2, z - .25f}, {x + .25f, CURB + R1 - .9f, z + .25f});
    }
  sign({x0 - .1f, CURB + 4.6f, za - 4}, {0, 0, 8}, {0, 1.6f, 0}, twWork[3], .1f, {1, 1, 1}, true);
  sign({x0 - .1f, CURB + 6.4f, za - 2}, {0, 0, 4}, {0, 1.5f, 0}, twWork[2], .05f, {1, 1, 1}, true);
  m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
  m.bbox({x0 - .06f, CURB + 4.3f, za - hw - .3f}, {x0 + .3f, CURB + 8.2f, za + hw + .3f});
  for (float s : {-1.f, 1.f}) {
    m.bbox({x0 - .2f, CURB, za + s * (hw + .1f) - .25f}, {x0 + .3f, CURB + 8, za + s * (hw + .1f) + .25f});
    solidBox({x0 - .2f, 0, za + s * (hw + .25f) - .25f}, {x0 + .3f, CURB + 8, za + s * (hw + .25f) + .25f}, SF_METAL);
  }
  solidBox({x0 - .1f, CURB + 4.3f, za - hw}, {x0 + .3f, CURB + 8.2f, za + hw}, SF_METAL);
  post(210, 480, CURB + R1);
  post(180, 508, CURB + R1);
  post(140, 473, CURB + R1);
  post(110, 494, CURB + R1);
  for (vec3 q : {vec3{186, L2 + 5, 500}, vec3{130, 6, 512}, vec3{x1 + 6, 6, 492}, vec3{84, 6.5f, 507}, vec3{100, 6, 511.7f}}) wLamp(q, {1.8f, 1.7f, 1.4f}, 22);
  m.st = S(0xf4fff0, M_GLOW, .5f, .25f);
  for (float z = 488; z < 518; z += 6) m.bbox({180, CURB + R1 - 1.02f, z}, {190, CURB + R1 - .92f, z + .3f});
  ledge({226, CURB + R1, 488}, {238, CURB + R1 + .45f, 489.2f}, conc, SF_CONCRETE, "Roof Ledge", conc, false);
  pipeRail({200, CURB + R1 + .42f, 488}, {212, CURB + R1 + .42f, 488}, .036f, S(0xf2c21a, M_METAL, .35f), "Roof Bar", 3, true);
  for (int i = 0; i < 4; i++)
    if (i != 2) wCoach({205.f + i * 4.4f, CURB + R1, 510.6f}, i == 3 ? PI / 2 : -PI / 2, i & 1 ? 0x1f4fae : 0xb0301c);
  prop(PR_GARBAGE, {x1 - 2, CURB + R1, 466}, 1);
}
