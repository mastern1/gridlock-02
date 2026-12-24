// Kit: the library, Bryant Park, the convention hall, and which place stands on which block.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "map/map.h"
#include "render/mesh.h"
#include "world/kit.h"
#include "world/world_types.h"

// ---- the park behind the library: one double block from 42nd to 40th. Tile 41 owns the library and the north half of the park, tile 40 the south half ----
void Kit::wLion(vec3 p, float yaw, Finish f) {
  MB m = mb();
  m.X = mAt(p, yaw);
  m.st = f;
  auto rg = [&](float x, float y, float h, float w) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, f.col, f.mat, f.rough}; };
  Ring body[] = {rg(-1.72f, .50f, .22f, .26f), rg(-1.5f, .56f, .50f, .56f), rg(-1.05f, .60f, .58f, .64f), rg(-.5f, .58f, .50f, .52f),
                 rg(0, .62f, .52f, .50f),      rg(.5f, .74f, .66f, .54f),   rg(.95f, .86f, .78f, .52f),   rg(1.25f, .86f, .62f, .40f)};
  m.loft(body, 8, 14);
  m.ball({.94f, 1.52f, 0}, {.46f, .56f, .50f}, 14, 9);
  m.ball({1.0f, 1.08f, 0}, {.42f, .60f, .42f}, 12, 9);
  m.ball({1.34f, 1.72f, 0}, {.38f, .36f, .33f}, 14, 9);
  m.roundBox({1.66f, 1.61f, 0}, {.21f, .13f, .17f}, .09f);
  m.ball({1.58f, 1.44f, 0}, {.22f, .10f, .15f}, 10, 6);
  m.ball({1.46f, 1.92f, 0}, {.20f, .10f, .24f}, 10, 6);
  m.st = S(f.col * .62f, f.mat, .8f);
  m.ball({1.86f, 1.68f, 0}, {.05f, .05f, .08f}, 7, 5);
  for (float s : {-1.f, 1.f}) m.ball({1.62f, 1.80f, s * .15f}, {.05f, .035f, .05f}, 6, 4);
  m.box({1.72f, 1.49f, 0}, {.10f, .010f, .14f});
  m.st = f;
  for (int k = 0; k < 3; k++)
    for (int i = 0; i < 16; i++) {
      float a = TAU * (i + k * .5f) / 16;
      vec3 n{0, sinf(a), cosf(a)}, c{1.24f - k * .22f, 1.62f - k * .05f, 0};
      float r = .52f + k * .10f + (n.y < -.3f ? .16f : 0);
      m.cyl(c + n * .24f, c + n * r + vec3{-.12f, -.10f * (1 + fabsf(n.z)), 0}, .15f, .06f, 6);
    }
  for (int i = 0; i < 9; i++) {
    float z = (i % 3 - 1) * .2f, y = 1.12f - (i / 3) * .2f;
    m.cyl({1.24f, y + .1f, z}, {1.36f, y - .22f, z * 1.1f}, .15f, .05f, 6);
  }
  for (float s : {-1.f, 1.f}) {
    m.ball({1.24f, 2.03f, s * .28f}, {.06f, .10f, .10f}, 8, 6);
    m.cyl({.75f, .34f, s * .37f}, {2.0f, .17f, s * .40f}, .23f, .15f, 10);
    m.ball({2.1f, .15f, s * .40f}, {.26f, .15f, .19f}, 10, 6);
    for (float q : {-.09f, 0.f, .09f}) m.cyl({2.2f, .12f, s * .40f + q}, {2.38f, .07f, s * .40f + q}, .055f, .04f, 6);
    m.ball({-1.05f, .44f, s * .56f}, {.56f, .42f, .22f}, 12, 8);
    m.cyl({-1.0f, .16f, s * .74f}, {-.25f, .13f, s * .78f}, .15f, .12f, 8);
    m.ball({-.16f, .12f, s * .78f}, {.20f, .12f, .15f}, 8, 5);
  }
  vec3 t[] = {{-1.68f, .45f, .1f}, {-1.95f, .2f, .5f}, {-1.5f, .11f, .98f}, {-.75f, .11f, 1.06f}};
  for (int i = 0; i < 3; i++) m.cyl(t[i], t[i + 1], .08f, .07f, 7, false);
  m.ball(t[3], {.2f, .10f, .11f}, 8, 5);
}

void Kit::wChair(MB &m, vec3 p, float yaw) {
  mat4 X = m.X;
  m.X = X * mAt(p, yaw);
  m.st = S(0x1f4a34, M_METAL, .5f, 0, .2f);
  for (int i = 0; i < 4; i++) m.box({-.17f + i * .11f, .45f, 0}, {.04f, .012f, .2f});
  for (float y : {.66f, .80f}) m.box({-.24f, y, 0}, {.012f, .045f, .2f});
  for (float s : {-.2f, .2f}) {
    m.quad({-.26f, .88f, s - .013f}, {-.26f, .88f, s + .013f}, {.2f, 0, s + .013f}, {.2f, 0, s - .013f});
    m.quad({.2f, 0, s - .013f}, {.2f, 0, s + .013f}, {-.26f, .88f, s + .013f}, {-.26f, .88f, s - .013f});
    m.quad({.18f, .46f, s - .013f}, {.18f, .46f, s + .013f}, {-.22f, 0, s + .013f}, {-.22f, 0, s - .013f});
    m.quad({-.22f, 0, s - .013f}, {-.22f, 0, s + .013f}, {.18f, .46f, s + .013f}, {.18f, .46f, s - .013f});
  }
  m.X = X;
}

void Kit::wTable(float x, float z, float y, int seed, bool open) {
  MB m = mb();
  Rng r(seed);
  m.st = S(0x1f4a34, M_METAL, .5f, 0, .2f);
  m.cyl({x, y + .70f, z}, {x, y + .73f, z}, .42f, .42f, 14);
  m.cyl({x, y, z}, {x, y + .7f, z}, .03f, .03f, 6, false);
  m.cyl({x, y, z}, {x, y + .03f, z}, .24f, .24f, 10);
  solid(SOL_CYL, {x, 0, z}, {.42f, 0, .42f}, 0, y, y + .73f, y + .73f, SF_METAL, true);
  int n = 3 + r.i(2);
  float a0 = r.r(0, 6);
  for (int i = 0; i < n; i++) {
    float a = a0 + TAU * i / n;
    wChair(m, {x + cosf(a) * .82f, y, z + sinf(a) * .82f}, a + PI + r.r(-.4f, .4f));
  }
  if (!open) return;
  static const unsigned c[] = {0x1f6a3a, 0xd8d0b8, 0xb8302a};
  m.st = S(0xc8b894, M_WOOD, .6f);
  m.cyl({x, y + .7f, z}, {x, y + 2.6f, z}, .025f, .025f, 6, false);
  m.st = S(c[r.i(3)], M_CLOTH, .9f);
  m.cyl({x, y + 2.15f, z}, {x, y + 2.6f, z}, 1.35f, .03f, 8, false);
  m.cyl({x, y + 2.6f, z}, {x, y + 2.14f, z}, .02f, 1.33f, 8, false);
}

void Kit::wKiosk(float x, float z, float y, int k) {
  MB m = mb();
  m.X = mTrans({x, y, z});
  m.st = S(0x24503c, M_WOOD, .6f);
  m.bbox({-1.7f, 0, -1.7f}, {1.7f, 2.7f, 1.7f}, 4);
  m.st = S(0x6a9a84, M_METAL, .6f, 0, .2f);
  for (int i = 0; i < 4; i++) {
    float a = i * PI / 2;
    vec3 d{cosf(a), 0, sinf(a)}, s{-d.z, 0, d.x};
    m.quad(d * 2.15f + s * 2.15f + vec3{0, 2.6f, 0}, d * 2.15f - s * 2.15f + vec3{0, 2.6f, 0}, d * .5f - s * .5f + vec3{0, 3.7f, 0},
           d * .5f + s * .5f + vec3{0, 3.7f, 0});
    m.quad(d * 2.15f - s * 2.15f + vec3{0, 2.45f, 0}, d * 2.15f - s * 2.15f + vec3{0, 2.6f, 0}, d * 2.15f + s * 2.15f + vec3{0, 2.6f, 0},
           d * 2.15f + s * 2.15f + vec3{0, 2.45f, 0});
    m.quad(d * 2.15f + s * 2.15f + vec3{0, 2.45f, 0}, d * 2.15f + s * 2.15f + vec3{0, 2.6f, 0}, d * 2.15f - s * 2.15f + vec3{0, 2.6f, 0},
           d * 2.15f - s * 2.15f + vec3{0, 2.45f, 0});
  }
  m.ball({0, 3.85f, 0}, {.3f, .42f, .3f}, 8, 6);
  m.X = mat4();
  for (int i = 0; i < 4; i++) {
    float a = i * PI / 2;
    vec3 n{cosf(a), 0, sinf(a)}, r = cross(vec3{0, 1, 0}, n), o = vec3{x, y, z} + n * 1.72f;
    m.st = S(0xffe8b8, M_GLOW, .5f, .07f);
    m.quad(o - r * 1.3f + vec3{0, 1.05f, 0}, o + r * 1.3f + vec3{0, 1.05f, 0}, o + r * 1.3f + vec3{0, 2.05f, 0}, o - r * 1.3f + vec3{0, 2.05f, 0});
    m.st = S(0xb0a890, M_WOOD, .6f);
    m.box(o + n * .12f + vec3{0, 1.02f, 0}, {fabsf(r.x) * 1.4f + .13f, .03f, fabsf(r.z) * 1.4f + .13f});
    decal(m, o - r * 1.4f + n * .02f + vec3{0, 2.1f, 0}, r * 2.8f, {0, .42f, 0}, tShop[(k * 5 + 1) % (int)tShop.size()], .06f);
  }
  solidBox({x - 1.7f, 0, z - 1.7f}, {x + 1.7f, y + 2.7f, z + 1.7f}, SF_WOOD);
  wLamp({x, y + 2.3f, z + 2.6f}, {1.2f, .95f, .6f}, 9);
}

void Kit::wCarousel(float x, float z, float y) {
  MB m = mb();
  m.X = mTrans({x, y, z});
  m.st = S(0x7a5030, M_WOOD, .6f);
  m.cyl({0, 0, 0}, {0, .28f, 0}, 5, 5, 28);
  m.st = S(0xe8dcc0, M_PLAIN, .5f);
  m.cyl({0, .28f, 0}, {0, 4, 0}, 1.1f, 1.1f, 12);
  m.st = S(0xd8b050, M_METAL, .3f, 0, .8f);
  m.cyl({0, 3.55f, 0}, {0, 4, 0}, 5.25f, 5.25f, 28);
  for (int i = 0; i < 14; i++) {
    float a = TAU * i / 14, b = TAU * (i + 1) / 14;
    m.st = S(i & 1 ? 0xf4ecd8 : 0xb8283a, M_CLOTH, .8f);
    m.quad({cosf(b) * 5.4f, 3.95f, sinf(b) * 5.4f}, {cosf(a) * 5.4f, 3.95f, sinf(a) * 5.4f}, {cosf(a) * .3f, 6, sinf(a) * .3f},
           {cosf(b) * .3f, 6, sinf(b) * .3f});
    m.st = S(0xffe0a0, M_GLOW, .5f, .2f);
    m.box({cosf(a) * 5.28f, 3.78f, sinf(a) * 5.28f}, {.07f, .07f, .07f});
  }
  static const unsigned hc[] = {0xf4f0e8, 0x6a4630, 0xd8c8a8, 0x3a2a22, 0xb88858};
  for (int i = 0; i < 12; i++) {
    float a = TAU * i / 12, r = i & 1 ? 2.7f : 4.1f, h = .95f + .28f * sinf(i * 2.4f);
    vec3 c{cosf(a) * r, h + .28f, sinf(a) * r};
    m.st = S(0xd8b050, M_METAL, .3f, 0, .9f);
    m.cyl({c.x, .28f, c.z}, {c.x, 3.6f, c.z}, .025f, .025f, 6, false);
    mat4 X = m.X;
    m.X = X * mAt(c, a + PI / 2);
    m.st = S(hc[i % 5], M_PLAIN, .45f);
    m.ball({0, 0, 0}, {.48f, .22f, .18f}, 10, 7);
    m.cyl({.32f, .1f, 0}, {.56f, .5f, 0}, .13f, .10f, 7);
    m.ball({.68f, .5f, 0}, {.19f, .11f, .09f}, 8, 6);
    for (float s : {-.09f, .09f}) {
      m.cyl({.32f, -.1f, s}, {.56f, -.34f, s}, .05f, .04f, 5);
      m.cyl({.56f, -.34f, s}, {.44f, -.58f, s}, .04f, .035f, 5);
      m.cyl({-.34f, -.1f, s}, {-.5f, -.36f, s}, .06f, .04f, 5);
      m.cyl({-.5f, -.36f, s}, {-.62f, -.6f, s}, .04f, .035f, 5);
    }
    m.st = S(i & 1 ? 0x2a4a9a : 0xb8283a, M_CLOTH, .7f);
    m.box({-.02f, .2f, 0}, {.19f, .05f, .16f});
    m.st = S(0x2a1c14, M_PLAIN, .8f);
    m.cyl({-.46f, .08f, 0}, {-.68f, -.26f, 0}, .05f, .02f, 5);
    m.box({.4f, .42f, 0}, {.05f, .2f, .03f});
    m.X = X;
  }
  solid(SOL_CYL, {x, 0, z}, {5, 0, 5}, 0, 0, y + .28f, y + .28f, SF_WOOD);
  solid(SOL_CYL, {x, 0, z}, {1.1f, 0, 1.1f}, 0, 0, y + 4, y + 4, SF_WOOD);
  solid(SOL_CYL, {x, 0, z}, {5.3f, 0, 5.3f}, 0, y + 3.5f, y + 5, y + 5, SF_WOOD, true);
  wLamp({x, y + 3.2f, z + 2.4f}, {1.7f, 1.2f, .7f}, 13);
}

void Kit::library(bool nr) {
  const float x0 = 718, x1 = 762, z0 = 398, z1 = 517, zc = 457.5f, F = 2.48f, H = 22, P = 768;
  Finish mb0 = S(0xdcd6c8, M_STONE, .7f, 0, .9f), lt = S(0xe6e0d2, M_STONE, .65f, 0, .7f), step = S(0xcac4b6, M_STONE, .75f, 0, .9f),
         glass = S(0xffffff, M_WINDOW, .1f);
  MB m = mb();
  Poly body = wRect(x0, x1, z0, z1);
  for (auto &w : wWalls(body)) {
    MB q = wAt(w);
    q.st = mb0;
    q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {0, H, 0});
    wBelt(w, H - 1, 1, .95f, lt);
    wBelt(w, H - 3.4f, .4f, .35f, lt);
    wBelt(w, 5.6f, .5f, .3f, lt);
    bool east = w.n.x > .9f, west = w.n.x < -.9f;
    int n = (int)roundf(w.w / 5.4f);
    float bw = w.w / n;
    for (int i = 0; i < n; i++) {
      float a = (i + .5f) * bw;
      if (east && fabsf(a - w.w * .5f) < 17.5f) continue;
      if (nr) {
        q.st = lt;
        float x = a - bw * .5f;
        q.bbox({x - .45f, 6.1f, 0}, {x + .45f, H - 3.4f, .4f}, 16);
        if (west) {
          q.st = glass;
          q.quadUV({a - .7f, 7, .06f}, {a + .7f, 7, .06f}, {a + .7f, 17.4f, .06f}, {a - .7f, 17.4f, .06f}, {i * 9.3f, 7, i * 9.3f + 1.4f, 17.4f});
        } else {
          if (east) wColumn(q, {x, 6.1f, .75f}, .5f, H - 9.5f, lt, 10);
          wArch(q, a, 8, bw * .5f, 9.4f, glass, lt, .3f, i * 9.3f, 2);
        }
        q.st = glass;
        q.quadUV({a - bw * .2f, 1.3f, .05f}, {a + bw * .2f, 1.3f, .05f}, {a + bw * .2f, 4.6f, .05f}, {a - bw * .2f, 4.6f, .05f},
                 {i * 6.2f, 1.3f, i * 6.2f + 2, 4.6f});
      } else {
        q.st = glass;
        float k = west ? .7f : bw * .27f;
        q.quadUV({a - k, 7.5f, .05f}, {a + k, 7.5f, .05f}, {a + k, 17.4f, .05f}, {a - k, 17.4f, .05f}, {i * 9.3f, 7.5f, i * 9.3f + k * 2, 17.4f});
      }
    }
    if (nr) {
      int nd = (int)(w.w / 1.2f);
      q.st = lt;
      for (int i = 0; i <= nd; i++) {
        float a = w.w * i / nd;
        q.bbox({a - .2f, H - 1.6f, 0}, {a + .2f, H - 1, .75f}, 24);
      }
    }
  }
  padPoly(body, CURB + H, S(0x7a8a80, M_ROOF, .9f), Finish(), 0);
  wMass(wRect(x0 + 6, x1 - 6, z0 + 24, z1 - 24), H, H + 4.6f, S(0xd0cabc, M_STONE, .7f, 0, .9f), 7, nr, WM_PLAINTOP);
  {
    float a = x0 + 6, c = x1 - 6, y = CURB + H + 4.6f, xm = (a + c) * .5f;
    m.st = S(0x6f9484, M_METAL, .6f, 0, .15f);
    m.quad({a, y, z0 + 24}, {a, y, z1 - 24}, {xm, y + 5.5f, z1 - 24}, {xm, y + 5.5f, z0 + 24});
    m.quad({c, y, z1 - 24}, {c, y, z0 + 24}, {xm, y + 5.5f, z0 + 24}, {xm, y + 5.5f, z1 - 24});
    m.st = mb0;
    for (float z : {z0 + 24, z1 - 24}) {
      uint32_t v = m.vert({a, y, z}, {0, 0, z < zc ? -1.f : 1.f}, {0, 0});
      m.vert({c, y, z}, {0, 0, z < zc ? -1.f : 1.f}, {c - a, 0});
      m.vert({xm, y + 5.5f, z}, {0, 0, z < zc ? -1.f : 1.f}, {(c - a) * .5f, 5.5f});
      if (z < zc)
        m.tri(v + 1, v, v + 2);
      else
        m.tri(v, v + 1, v + 2);
    }
  }
  // three great arches between paired columns, the attic above them
  Poly port = wRect(x1, P, zc - 17.5f, zc + 17.5f);
  for (auto &w : wWalls(port)) {
    if (w.n.x < -.9f) continue;
    MB q = wAt(w);
    bool f = w.n.x > .9f;
    q.st = mb0;
    if (!f) {
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H + 4, 0}, {0, H + 4, 0});
      wBelt(w, H - 1, 1, 1.1f, lt);
      continue;
    }
    float c = w.w * .5f, bay = 10.4f;
    const float A = 6.2f, top = 16.5f;
    q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, F, 0}, {0, F, 0});
    q.quad({0, top, 0}, {w.w, top, 0}, {w.w, H + 4, 0}, {0, H + 4, 0});
    for (int i = 0; i < 4; i++) {
      float a = i ? c + (i - 1.5f) * bay - .5f * (bay - A) : 0, b = i < 3 ? c + (i - 1) * bay - A * .5f : w.w;
      if (i) a = c + (i - 2) * bay + A * .5f;
      q.st = mb0;
      q.quad({a, F, 0}, {b, F, 0}, {b, top, 0}, {a, top, 0});
    }
    for (int i = 0; i < 3; i++) {
      float a = c + (i - 1) * bay, ys = top - .6f - A * .5f;
      q.st = mb0;
      const int N = 10;
      for (int k = 0; k < N; k++) {
        float t0 = PI * k / N, t1 = PI * (k + 1) / N;
        vec3 p0{a + cosf(t0) * A * .5f, ys + sinf(t0) * A * .5f, 0}, p1{a + cosf(t1) * A * .5f, ys + sinf(t1) * A * .5f, 0};
        q.quad({p1.x, top, 0}, p1, p0, {p0.x, top, 0});
        q.quad(p0, p1, p1 - vec3{0, 0, 3.2f}, p0 - vec3{0, 0, 3.2f});
      }
      for (float s : {-1.f, 1.f}) {
        float e = a + s * A * .5f;
        if (s < 0)
          q.quad({e, F, 0}, {e, F, -3.2f}, {e, ys, -3.2f}, {e, ys, 0});
        else
          q.quad({e, F, -3.2f}, {e, F, 0}, {e, ys, 0}, {e, ys, -3.2f});
      }
      q.st = S(0x4a3a28, M_WOOD, .6f);
      q.quad({a - A * .5f, F, -3.1f}, {a + A * .5f, F, -3.1f}, {a + A * .5f, top, -3.1f}, {a - A * .5f, top, -3.1f});
      q.st = S(0xffe0a8, M_GLOW, .5f, .07f);
      q.quad({a - 1.5f, F, -3.05f}, {a + 1.5f, F, -3.05f}, {a + 1.5f, F + 5, -3.05f}, {a - 1.5f, F + 5, -3.05f});
      q.quad({a - 2.4f, F + 6.2f, -3.05f}, {a + 2.4f, F + 6.2f, -3.05f}, {a + 2.4f, top - 2.6f, -3.05f}, {a - 2.4f, top - 2.6f, -3.05f});
      if (nr) {
        q.st = S(0x6a5030, M_METAL, .4f, 0, .7f);
        for (float s : {-1.5f, 0.f, 1.5f}) q.bbox({a + s - .1f, F, -3.05f}, {a + s + .1f, F + 5, -2.9f}, 16);
        for (float s : {-1.2f, 0.f, 1.2f}) q.bbox({a + s - .07f, F + 6.2f, -3.05f}, {a + s + .07f, top - 2.6f, -2.95f}, 16);
        q.st = lt;
        q.bbox({a - .5f, top - .9f, 0}, {a + .5f, top + .5f, .7f}, 16);
        wLamp(wPt(w, a, F + 5, 1.6f), {1.7f, 1.35f, .85f}, 15);
      }
    }
    for (int i = 0; i < 4; i++)
      for (float s : {-.95f, .95f}) {
        float x = c + (i - 1.5f) * bay + s;
        if (nr) {
          wColumn(q, {x, F, 1.5f}, .62f, 14.6f, lt, 14);
          solid(SOL_CYL, wPt(w, x, 0, 1.5f), {.68f, 0, .68f}, 0, 0, CURB + F + 14.6f, CURB + F + 14.6f, SF_CONCRETE);
        } else {
          q.st = lt;
          q.cyl({x, F, 1.5f}, {x, F + 14.6f, 1.5f}, .64f, .58f, 7, false);
        }
      }
    q.st = lt;
    q.bbox({-.4f, 17.1f, 0}, {w.w + .4f, 18.3f, 2.3f}, 16);
    q.bbox({-.7f, 18.3f, 0}, {w.w + .7f, 19, 2.9f}, 16);
    decal(q, {1.2f, 21.2f, .06f}, {w.w - 2.4f, 0, 0}, {0, (w.w - 2.4f) * 60 / 2040, 0}, twCarve[1]);
    wBelt(w, H + 3.4f, .8f, .7f, lt);
    if (nr)
      for (int i = 0; i < 4; i++)
        for (float s : {-.95f, .95f}) wFigure(q, {c + (i - 1.5f) * bay + s, 19, 1.5f}, -PI / 2, 3.3f, S(0xe8e2d4, M_RUBBER, .7f), i & 1);
  }
  padPoly(port, CURB + H + 4.2f, S(0xc8c2b4, M_ROOF, .9f), Finish(), 0);
  // terrace over Fifth Avenue, its balustrade, two flights of steps and the pair of lions
  const float T = CURB + F, X = 771.2f, sa = zc - 20.5f, sb = zc + 20.5f;
  m.st = step;
  m.quad({x1, T, z1}, {X, T, z1}, {X, T, z0}, {x1, T, z0});
  for (auto &w : wWalls(wRect(x1, X, z0, z1), 0)) {
    if (w.n.x < -.9f) continue;
    MB q = wAt(w);
    q.st = mb0;
    q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, T, 0}, {0, T, 0});
  }
  const int N = 8;
  const float rs = F / 16, tr = .36f, land = 2.04f, xm = X + N * tr + land, xf = xm + N * tr;
  if (!nr) {
    m.st = step;
    m.quad({xf, CURB, sb}, {xf, CURB, sa}, {xm, CURB + F * .5f, sa}, {xm, CURB + F * .5f, sb});
    m.quad({xm, CURB + F * .5f, sb}, {xm, CURB + F * .5f, sa}, {X + N * tr, CURB + F * .5f, sa}, {X + N * tr, CURB + F * .5f, sb});
    m.quad({X + N * tr, CURB + F * .5f, sb}, {X + N * tr, CURB + F * .5f, sa}, {X, T, sa}, {X, T, sb});
    m.st = mb0;
    for (float s : {-1.f, 1.f}) m.bbox({X, 0, zc + s * 22.6f - 2.1f}, {X + 5.6f, CURB + 1.9f, zc + s * 22.6f + 2.1f}, 4);
    return;
  }
  solidPoly(body, 0, CURB + H, SF_CONCRETE);
  solidPoly(wRect(x1, P - 3.2f, zc - 17.5f, zc + 17.5f), 0, CURB + H + 4, SF_CONCRETE);
  solidPoly(wRect(P - 3.2f, P, zc - 17.5f, zc - 13.5f), 0, CURB + H, SF_CONCRETE);
  solidPoly(wRect(P - 3.2f, P, zc + 13.5f, zc + 17.5f), 0, CURB + H, SF_CONCRETE);
  for (float s : {-5.2f, 5.2f}) solidBox({P - 3.2f, 0, zc + s - 2.1f}, {P, CURB + H, zc + s + 2.1f}, SF_CONCRETE);
  solidBox({x1, 0, z0}, {X, T, z1}, SF_CONCRETE);
  wBalustrade({X - .3f, T, z0}, {X - .3f, T, sa - 4.6f}, lt);
  wBalustrade({X - .3f, T, sb + 4.6f}, {X - .3f, T, z1}, lt);
  wBalustrade({X, T, z0 + .3f}, {x1, T, z0 + .3f}, lt, .95f, false);
  wBalustrade({x1, T, z1 - .3f}, {X, T, z1 - .3f}, lt, .95f, false);
  wSteps({xf, CURB, zc}, PI, N, rs, tr, 20.5f, step);
  wSteps({X + N * tr, CURB + F * .5f, zc}, PI, N, rs, tr, 20.5f, step);
  m.st = step;
  m.quad({X + N * tr, CURB + F * .5f, sb}, {xm, CURB + F * .5f, sb}, {xm, CURB + F * .5f, sa}, {X + N * tr, CURB + F * .5f, sa});
  solidBox({X + N * tr, 0, sa}, {xm, CURB + F * .5f, sb}, SF_CONCRETE);
  for (float s : {-1.f, 1.f}) {
    float z = zc + s * 22.6f;
    m.st = mb0;
    m.bbox({X, 0, z - 2.1f}, {X + 5.6f, CURB + 1.75f, z + 2.1f}, 4);
    m.st = lt;
    m.bbox({X - .02f, CURB + 1.75f, z - 2.25f}, {X + 5.75f, CURB + 1.95f, z + 2.25f});
    solidBox({X, 0, z - 2.15f}, {X + 5.7f, CURB + 1.95f, z + 2.15f}, SF_CONCRETE);
    m.bbox({X + .7f, CURB + 1.95f, z - 1.05f}, {X + 5.2f, CURB + 2.35f, z + 1.05f});
    wLion({X + 2.7f, CURB + 2.35f, z}, 0, S(0xe8d8cc, M_RUBBER, .7f));
    solidBox({X + .7f, 0, z - 1.05f}, {X + 5.2f, CURB + 3.2f, z + 1.05f}, SF_CONCRETE);
    rail({{X + 5.75f, CURB + 1.96f, z - 2.2f}, {X + 5.75f, CURB + 1.96f, z + 2.2f}}, SF_CONCRETE, "Lion Ledge");
    wHubba({xf, CURB, zc + s * 20.2f}, {xm, CURB + F * .5f, zc + s * 20.2f}, .32f, .48f, lt, "Library Hubba");
    float zr = zc + s * 9;
    for (int f = 0; f < 2; f++) {
      vec3 a = f ? vec3{X + N * tr, CURB + F * .5f + .8f, zr} : vec3{xf, CURB + .8f, zr}, d{a.x - N * tr, a.y + N * rs, zr}, e{d.x - .4f, d.y, zr},
           o{0, .035f, 0};
      m.st = S(0x8a6a34, M_METAL, .35f, 0, .8f);
      m.cyl(a - o, d - o, .036f, .036f, 8);
      m.cyl(d - o, e - o, .036f, .036f, 8);
      for (vec3 p : {a, lerp(a, d, .5f), d}) m.cyl({p.x, p.y - .95f, p.z}, {p.x, p.y - .04f, p.z}, .028f, .028f, 6, false);
      rail({e, d, a}, SF_METAL, "Library Handrail");
    }
    wFlag({X - 1.4f, T, zc + s * 27}, 13, s > 0 ? 6 : 7);
    wLamp({X + 4, 5.5f, zc + s * 18}, {1.3f, 1.1f, .8f}, 14);
  }
  for (float z : {z0 + 12, z0 + 26, z1 - 26, z1 - 12}) {
    ledge({x1 + 2.6f, T, z - 3}, {x1 + 3.8f, T + .45f, z + 3}, lt, SF_CONCRETE, "Library Ledge", lt, false);
    wLamp({X - 2, T + 4, z}, {.9f, .75f, .5f}, 12);
  }
}

void Kit::bryant(const Block &b0, bool nr) {
  bool north = b0.n == 41;
  Block b = b0;
  const float zm = 456;
  b.pad = {north ? wRect(b.x0, b.x1, b.z0, zm) : wRect(b.x0, b.x1, zm, b.z1)};
  if (north)
    b.z1 = 450;
  else
    b.z0 = 462;
  wStreet(b, nr, true);
  if (north) library(nr);
  const float X0 = 631, X1 = 713, Z0 = 396, Z1 = 519, T = CURB + .32f, za = north ? Z0 : zm, zb = north ? zm : Z1, s = north ? -1.f : 1.f, zc = 457.5f;
  Finish gr = S(0x9a948a, M_STONE, .7f, 0, 1), cap = S(0xaaa49a, M_STONE, .5f, 0, 1), gravel = S(0xc8b898, M_GRIP, .95f), grass = S(0x4e7038, M_GRASS, .95f);
  MB m = mb();
  padPoly(wRect(X0, X1, za, zb), T, gravel, gr, .34f);
  if (nr) solidBox({X0, 0, za}, {X1, T, zb}, SF_CONCRETE);
  const float lx0 = 645, lx1 = 699, lz0 = 427, lz1 = 488;
  padPoly(wRect(lx0, lx1, std::max(za, lz0), std::min(zb, lz1)), T + .05f, grass, Finish(), 0);
  if (nr) solidBox({lx0, 0, std::max(za, lz0)}, {lx1, T + .05f, std::min(zb, lz1)}, SF_GRASS);
  const float ze = north ? lz0 : lz1;
  for (float x : {lx0 - .25f, lx1 + .25f}) {
    m.st = cap;
    m.bbox({x - .25f, T, std::max(za, lz0)}, {x + .25f, T + .16f, std::min(zb, lz1)});
  }
  m.bbox({lx0 - .5f, T, ze - .25f}, {lx1 + .5f, T + .16f, ze + .25f});
  auto plane = [&](float x, float z, int k) {
    static const unsigned lf[] = {0xb8962a, 0x9a8a2e, 0xc87a20, 0x7a8a30};
    if (nr) {
      tree(x, z, 10.5f + (k * 7 % 5) * .5f, lf[k & 3], k * 3 + 1, false);
      return;
    }
    m.st = S(0x7a6a54, M_PLAIN, .9f);
    m.cyl({x, T, z}, {x, 5, z}, .22f, .15f, 4, false);
    m.st = S(lf[k & 3], M_PLAIN, .95f);
    m.ball({x, 8, z}, {3.7f, 3.4f, 3.7f}, 6, 4);
  };
  int k = north ? 0 : 40;
  for (int row = 0; row < 2; row++)
    for (int i = 0; i < 8; i++) {
      float x = X0 + 6 + i * 10, z = north ? Z0 + 6 + row * 11 : Z1 - 6 - row * 11;
      if (!north && row && i > 5) continue;
      plane(x, z, k++);
    }
  if (!nr) {
    if (north) return;
    m.st = S(0xb8283a, M_CLOTH, .8f);
    m.cyl({700, T + 4, 498}, {700, T + 6, 498}, 5.4f, .2f, 10, false);
    return;
  }
  // granite edge around the park, open where people come in
  auto edge = [&](vec2 a, vec2 c) {
    ledge({std::min(a.x, c.x) - (a.x == c.x ? .3f : 0), CURB, std::min(a.y, c.y) - (a.y == c.y ? .3f : 0)},
          {std::max(a.x, c.x) + (a.x == c.x ? .3f : 0), T + .42f, std::max(a.y, c.y) + (a.y == c.y ? .3f : 0)}, gr, SF_CONCRETE, "Park Ledge", cap, false);
  };
  float zo = north ? Z0 : Z1;
  edge({X0 + 4, zo}, {664, zo});
  edge({680, zo}, {X1 - 4, zo});
  edge({X0, north ? Z0 + 4 : zm + 11}, {X0, north ? zm - 11 : Z1 - 4});
  for (float x : {664.f, 680.f}) {
    m.st = gr;
    m.bbox({x - .5f, CURB, zo - .5f}, {x + .5f, T + 1.3f, zo + .5f}, 4);
    m.st = cap;
    lathe(m, {x, T + 1.3f, zo}, {0, 1, 0}, {{.62f, 0}, {.62f, .12f}, {.2f, .2f}, {.36f, .5f}, {.44f, .72f}, {.1f, .8f}}, 12);
    solidBox({x - .5f, 0, zo - .5f}, {x + .5f, T + 1.3f, zo + .5f}, SF_CONCRETE);
  }
  wSlope({672, CURB, zo + s * 1.8f}, {672, T, zo}, 7.4f, S(0x9a948a, M_SIDEWALK, .9f), gr, SF_CONCRETE, true);
  wSlope({X0 - 1.8f, CURB, zm + s * 6}, {X0, T, zm + s * 6}, 5, S(0x9a948a, M_SIDEWALK, .9f), gr, SF_CONCRETE, true);
  for (float x : {X0 + 2, X1 - 2}) wSlope({x, CURB, zo + s * 1.8f}, {x, T, zo}, 1.9f, S(0x9a948a, M_SIDEWALK, .9f), gr, SF_CONCRETE, true);
  Rng r(north ? 4 : 9);
  for (int i = 0; i < 22; i++) {
    float x = r.r(X0 + 9, X1 - 8), z = north ? r.r(Z0 + 9, lz0 - 2.5f) : r.r(lz1 + 2.5f, Z1 - 9);
    if (!north && x > 692) continue;
    if (fabsf(x - 672) < 3.4f) continue;
    bool bad = false;
    for (int q = 0; q < 2; q++)
      for (int t = 0; t < 8; t++) bad |= len(vec2{x - (X0 + 6 + t * 10), z - (north ? Z0 + 6 + q * 11 : Z1 - 6 - q * 11)}) < 1.9f;
    if (!bad) wTable(x, z, T, i * 7 + b.n, i % 4 == 0);
  }
  for (int i = 0; i < 34; i++) wChair(m, {r.r(lx0 + 2, lx1 - 2), T + .05f, north ? r.r(lz0 + 2, zm) : r.r(zm, lz1 - 2)}, r.r(0, 6));
  for (float z = lz0 + 8; z < lz1; z += 15)
    if ((z < zm) == north)
      for (float x : {lx0 - 3, lx1 + 3}) bench(x, z, x < 670 ? -PI / 2 : PI / 2);
  ledge({lx0 - 9, T, zc + s * 14}, {lx0 - 7.8f, T + .42f, zc + s * 26}, gr, SF_CONCRETE, "Gravel Ledge", cap, false);
  wKiosk(X0 + 4.5f, zm + s * 16, T, north ? 0 : 1);
  wKiosk(X1 - 5, zm + s * (north ? 50 : 26), T, north ? 2 : 3);
  for (float x : {651.f, 693.f}) {
    m.st = S(0x24302a, M_METAL, .5f, 0, .3f);
    float z = zc + s * 34;
    m.cyl({x, T, z}, {x, T + 3.6f, z}, .08f, .05f, 8);
    m.st = S(0xffe8b8, M_GLOW, .5f, .4f);
    m.ball({x, T + 3.8f, z}, {.19f, .22f, .19f}, 10, 7);
    solid(SOL_CYL, {x, 0, z}, {.1f, 0, .1f}, 0, T, T + 3.9f, T + 3.9f, SF_METAL, true);
    wLamp({x, T + 3.4f, z + s * .6f}, {1.2f, 1, .65f}, 14);
  }
  if (!north) {
    wCarousel(700, 499, T);
    return;
  }
  // the fountain toward Sixth, and the poet looking down the lawn from the library side
  const float fx = 638.5f;
  m.st = S(0xb09a92, M_STONE, .5f, 0, 1);
  lathe(m, {fx, T, zc}, {0, 1, 0}, {{4.4f, 0}, {4.4f, .5f}, {4.4f, .5f}, {3.9f, .5f}, {3.9f, .5f}, {3.9f, .1f}}, 32);
  m.cyl({fx, T, zc}, {fx, T + 1.3f, zc}, .5f, .34f, 12, false);
  lathe(m, {fx, T + 1.3f, zc}, {0, 1, 0}, {{.34f, 0}, {1.0f, .16f}, {1.75f, .5f}, {1.85f, .58f}, {1.7f, .56f}, {.4f, .3f}}, 24);
  m.cyl({fx, T + 1.6f, zc}, {fx, T + 2.3f, zc}, .2f, .15f, 8, false);
  lathe(m, {fx, T + 2.3f, zc}, {0, 1, 0}, {{.15f, 0}, {.55f, .12f}, {.85f, .32f}, {.78f, .34f}, {.1f, .22f}}, 18);
  m.st = S(0x5a7a80, M_WATER, .05f);
  for (vec2 q : {vec2{3.9f, .36f}, vec2{1.72f, 1.8f}, vec2{.78f, 2.6f}}) {
    uint32_t v = m.vert({fx, T + q.y, zc}, {0, 1, 0}, {fx, zc});
    for (int i = 0; i <= 24; i++) {
      float a = -TAU * i / 24;
      m.vert({fx + cosf(a) * q.x, T + q.y, zc + sinf(a) * q.x}, {0, 1, 0}, {fx + cosf(a) * q.x, zc + sinf(a) * q.x});
    }
    for (int i = 0; i < 24; i++) m.tri(v, v + 1 + i, v + 2 + i);
  }
  solid(SOL_CYL, {fx, 0, zc}, {4.4f, 0, 4.4f}, 0, 0, T + .5f, T + .5f, SF_CONCRETE);
  solid(SOL_CYL, {fx, 0, zc}, {1.6f, 0, 1.6f}, 0, 0, T + 2.7f, T + 2.7f, SF_CONCRETE);
  std::vector<vec3> rr;
  for (int i = 0; i < 16; i++) {
    float a = TAU * i / 16;
    rr.push_back({fx + cosf(a) * 4.4f, T + .505f, zc + sinf(a) * 4.4f});
  }
  rail(rr, SF_CONCRETE, "Fountain Rim", true);
  wLamp({fx, T + 1.2f, zc + 2.6f}, {.7f, 1, 1.2f}, 9);
  m.st = gr;
  m.bbox({707, T, zc - 3}, {711, T + .5f, zc + 3}, 4);
  m.bbox({708, T + .5f, zc - 1.2f}, {710.4f, T + 2.4f, zc + 1.2f}, 4);
  solidBox({707, 0, zc - 3}, {711, T + .5f, zc + 3}, SF_CONCRETE);
  solidBox({708, 0, zc - 1.2f}, {710.4f, T + 2.4f, zc + 1.2f}, SF_CONCRETE);
  wFigure(m, {709.2f, T + 2.4f, zc}, PI, 2.7f, S(0x4a5a48, M_METAL, .5f, 0, .5f));
  for (float q : {-1.f, 1.f})
    for (int i = 0; i < 2; i++) wColumn(m, {711.6f, T, zc + q * (3.6f + i * 1.6f)}, .28f, 4.6f, S(0xdcd6c8, M_STONE, .7f, 0, .7f), 10);
  m.st = S(0xdcd6c8, M_STONE, .7f, 0, .7f);
  m.bbox({711, T + 4.6f, zc - 6}, {712.4f, T + 5.4f, zc + 6}, 4);
  rail({{707, T + .505f, zc - 3}, {707, T + .505f, zc + 3}}, SF_CONCRETE, "Poet's Ledge");
}

// ---- the glass hall along the river: one building over four blocks, with 35th, 36th and 37th Street running underneath it ----
void Kit::wLattice(const WWall &w, float y0, float y1, float cell, bool nr) {
  MB m = wAt(w);
  Finish f = S(0xc4ccd0, M_METAL, .4f, 0, .7f);
  m.st = f;
  int n = std::max(1, (int)roundf(w.w / cell)), k = std::max(1, (int)roundf((y1 - y0) / cell));
  float bw = w.w / n, bh = (y1 - y0) / k, t = nr ? .07f : .14f;
  auto bar = [&](float xa, float ya, float xb, float yb) {
    vec3 d = norm(vec3{xb - xa, yb - ya, 0}), s{-d.y * t, d.x * t, 0};
    m.quad(vec3{xa, ya, .1f} - s, vec3{xb, yb, .1f} - s, vec3{xb, yb, .1f} + s, vec3{xa, ya, .1f} + s);
  };
  for (int j = 0; j <= k; j++) bar(0, y0 + j * bh, w.w, y0 + j * bh);
  if (nr)
    for (int i = 0; i <= n; i++) bar(i * bw, y0, i * bw, y1);
  int st = nr ? 1 : 3;
  for (int i = 0; i < n; i += st) {
    if (nr)
      for (int j = 0; j < k; j++) {
        bar(i * bw, y0 + j * bh, (i + 1) * bw, y0 + (j + 1) * bh);
        bar((i + 1) * bw, y0 + j * bh, i * bw, y0 + (j + 1) * bh);
      }
    else {
      float a = i * bw, c = std::min(w.w, (i + st) * bw);
      bar(a, y0, c, y1);
      bar(c, y0, a, y1);
    }
  }
  if (nr && w.w * (y1 - y0) < 1600) {
    m.st = S(0xe0e6e8, M_METAL, .3f, 0, .8f);
    for (int i = 0; i <= n; i++)
      for (int j = 0; j <= k; j++) m.box({i * bw, y0 + j * bh, .13f}, {.13f, .13f, .05f}, 16);
  }
}

void Kit::convention(const Block &b, bool nr) {
  wStreet(b, nr);
  const float z0 = b.n == 37 ? CV_Z0 : stZ(b.n + 1), z1 = b.n == 34 ? CV_Z1 : stZ(b.n), L1 = 7.4f, H1 = 19.4f, H2 = 28;
  Finish gl = S(0x3a4448, M_CURTAIN, .1f, 0, 3 / 8.f), gl2 = S(0x4a5a60, M_CURTAIN, .1f, 0, 0), conc = S(0x7a7872, M_STONE, .85f, 0, 1);
  MB m = mb();
  Poly pad = wCut(b.pad[0], CV_X0, CV_X1, std::max(b.z0 + 4, CV_Z0), std::min(b.z1 - 4, CV_Z1));
  wMass(pad, 0, L1, conc, 0, nr, WM_PLAINTOP);
  for (auto &w : wWalls(pad)) {
    bool east = w.n.x > .9f, west = w.n.x < -.9f;
    if (east) {
      MB q = wAt(w);
      q.st = S(0x2a3438, M_CURTAIN, .1f, 0, 1 / 8.f);
      q.quadUV({1, .4f, .06f}, {w.w - 1, .4f, .06f}, {w.w - 1, L1 - .4f, .06f}, {1, L1 - .4f, .06f}, {64, .4f, 64 + w.w - 2, L1 - .4f});
      q.st = S(0xffe8c8, M_GLOW, .5f, .10f);
      q.quad({w.w * .5f - 9, .1f, .1f}, {w.w * .5f + 9, .1f, .1f}, {w.w * .5f + 9, 3.2f, .1f}, {w.w * .5f - 9, 3.2f, .1f});
      decal(q, {w.w * .5f - 9, 0, .14f}, {9, 0, 0}, {0, 3.2f, 0}, twDoor[0], .06f);
      decal(q, {w.w * .5f, 0, .14f}, {9, 0, 0}, {0, 3.2f, 0}, twDoor[0], .06f);
      wBoard(w, w.w * .5f - 10, 4, 20, 2.6f, twName[4], .12f, nr, 1.4f);
      if (w.w > 50)
        for (float s : {-1.f, 1.f}) wBoard(w, w.w * .5f + s * 19 - 5, 2, 10, 5, twPort, .07f, nr, .3f);
      if (nr) wLamp(wPt(w, w.w * .5f, 4, 4), {1.2f, 1.2f, 1.3f}, 18);
    } else if (nr) {
      MB q = wAt(w);
      int n = (int)(w.w / (west ? 8 : 9));
      for (int i = 0; i < n; i++) {
        float x = (i + .5f) * w.w / n;
        if (west && i % 3 == 1) {
          decal(q, {x - 2.4f, 2.6f, .06f}, {4.8f, 0, 0}, {0, 2.4f, 0}, twPort, .04f);
          continue;
        }
        rollGate(q, x - 2.1f, 1.1f, 4.2f, 4.2f, twGate, i + b.n);
        q.st = S(0x1a1a1a, M_RUBBER, .9f);
        for (float s : {-2.3f, 2.3f}) q.bbox({x + s - .15f, .7f, 0}, {x + s + .15f, 1.5f, .3f}, 16);
        q.st = S(0xf5c518, M_METAL, .5f);
        q.bbox({x - 2.2f, .95f, 0}, {x + 2.2f, 1.1f, .2f}, 16);
      }
    }
  }
  // the main hall spans the streets
  Poly hall = wRect(CV_X0, CV_X1, z0, z1), up = wCut(wRect(CV_X0 + 12, CV_X1 - 12, CV_Z0 + 12, CV_Z1 - 12), -1e4f, 1e4f, z0, z1);
  auto shell = [&](const Poly &p, float y0, float y1, Finish f, float za, float zb) {
    for (auto &w : wWalls(p)) {
      bool ns = fabsf(w.n.z) > .9f;
      if (ns && fabsf(w.o.z - za) > .1f && fabsf(w.o.z - zb) > .1f) continue;
      MB q = wAt(w);
      q.st = f;
      float u = ns ? w.o.x * w.r.x : w.o.z * w.r.z;
      q.quadUV({0, y0, 0}, {w.w, y0, 0}, {w.w, y1, 0}, {0, y1, 0}, {u + 2048, y0, u + 2048 + w.w, y1});
      wLattice(w, y0, y1, 3, nr);
    }
    padPoly(p, CURB + y1, S(0x565c5e, M_ROOF, .8f), Finish(), 0);
    if (nr) solidPoly(p, CURB + y0, CURB + y1, SF_CONCRETE);
  };
  shell(hall, L1, H1, gl, CV_Z0, CV_Z1);
  shell(up, H1, H2, gl, CV_Z0 + 12, CV_Z1 - 12);
  m.st = S(0x6a6e70, M_PLAIN, .8f, .012f);
  m.quad({CV_X0, CURB + L1, z0}, {CV_X1, CURB + L1, z0}, {CV_X1, CURB + L1, z1}, {CV_X0, CURB + L1, z1});
  if (nr)
    for (float x = CV_X0 + 20; x < CV_X1 - 10; x += 24)
      for (int i = 0; i < 3; i++) {
        vec2 q{x + i * 7, lerp(z0 + 14, z1 - 14, (i + .5f) / 3)};
        if (!wHas(up, q) || (b.n >= 35 && b.n <= 36 && q.x > -350)) continue;
        m.st = S(0x9aa0a2, M_METAL, .5f, 0, .4f);
        m.bbox({q.x - 2, CURB + H2, q.y - 1.4f}, {q.x + 2, CURB + H2 + 1.8f, q.y + 1.4f}, 4);
      }
  for (int n = b.n; n <= b.n + 1; n++) {
    if (n < 35 || n > 37) continue;
    float z = stZ(n), s = n == b.n ? -1.f : 1.f;
    for (float x = CV_X0 + 8; x < CV_X1; x += 14) {
      m.st = S(0xf4fff4, M_GLOW, .5f, .3f);
      m.bbox({x, CURB + L1 - .16f, z + s * 2.6f - .16f}, {x + 5, CURB + L1 - .06f, z + s * 2.6f + .16f});
      if (nr && ((int)x / 14) % 2 == 0) wLamp({x + 2, L1 - 1, z + s * 3}, {1.1f, 1.2f, 1.1f}, 16);
      if (!nr) continue;
      vec3 c{x + 2, CURB, z + s * 7.6f};
      m.st = S(0x9a9a94, M_STONE, .8f, 0, 1);
      m.cyl(c, c + vec3{0, L1, 0}, .42f, .42f, 12, false);
      solid(SOL_CYL, c, {.45f, 0, .45f}, 0, 0, CURB + L1, CURB + L1, SF_CONCRETE);
    }
  }
  if (b.n == 36) {  // the crystal: a cube of glass with cut corners over the lobby
    Poly c = wRect(-347, -286, 806, 867);
    shell(c, H2, 40, gl2, 806, 867);
    if (nr) solidPoly(c, CURB + H1, CURB + 44, SF_CONCRETE);
    auto ws = wWalls(c, CURB + 40);
    auto wt = wWalls(wIn(c, 8), CURB + 48);
    for (size_t i = 0; i < 4; i++) {
      vec3 a = ws[i].o, d = a + ws[i].r * ws[i].w, e = wt[i].o, f = e + wt[i].r * wt[i].w;
      m.st = gl2;
      m.quad(a, d, f, e);
      m.st = S(0xc4ccd0, M_METAL, .4f, 0, .7f);
      vec3 n = norm(cross(d - a, e - a)) * .12f;
      int N = nr ? 20 : 7;
      auto tube = [&](vec3 p, vec3 q) {
        vec3 t = norm(q - p), s = cross(n, t) * (nr ? .6f : 1.2f);
        m.quad(p + n - s, p + n + s, q + n + s, q + n - s);
        m.quad(q + n - s, q + n + s, p + n + s, p + n - s);
      };
      for (int k = 0; k < N; k++) {
        float u = (float)k / N, v = (k + 1.f) / N;
        tube(lerp(a, d, u), lerp(e, f, v));
        tube(lerp(a, d, v), lerp(e, f, u));
      }
      tube(a, d);
      tube(e, f);
      tube(a, e);
      if (nr) tube(lerp(a, e, .5f), lerp(d, f, .5f));
    }
    padPoly(wIn(c, 8), CURB + 48, gl2, Finish(), 0);
    m.st = S(0xffe8c0, M_GLOW, .5f, .035f);
    for (auto &w : wWalls(wIn(c, .4f))) {
      MB q = wAt(w);
      q.quad({3, H2 + .2f, .52f}, {w.w - 3, H2 + .2f, .52f}, {w.w - 3, H2 + 1, .52f}, {3, H2 + 1, .52f});
    }
  }
  if (nr)
    for (float z = b.z0 + 8; z < std::min(b.z1, CV_Z1) - 6; z += 16) {
      wFlag({CV_X1 + 1, CURB, z}, 9, (int)z);
      if (z + 10 < std::min(b.z1, CV_Z1) - 5)
        ledge({CV_X1 + .3f, CURB, z + 3}, {CV_X1 + 1.2f, CURB + .45f, z + 11}, S(0x55504c, M_STONE, .5f, 0, 1), SF_CONCRETE, "Center Ledge",
              S(0x6a6560, M_STONE, .35f, 0, 1));
    }
  if (b.n != 34 || !nr) {
    if (b.n == 34) {
      wSlope({-287, CURB, 961}, {-350, CURB + 6.2f, 961}, 4.6f, S(0x7c6c5c, M_GRIP, .95f), S(0x64584c, M_GRIP, .95f), SF_DIRT, false);
      wSlope({-406, CURB, 961}, {-364.5f, CURB + 3.1f, 961}, 6, S(0x7c6c5c, M_GRIP, .95f), S(0x64584c, M_GRIP, .95f), SF_DIRT, false);
    }
    return;
  }
  // the lot on 34th Street: they are digging the annex. A truck ramp of packed dirt, a hole's worth of equipment, a second ramp down
  padPoly(wRect(-424, -276, 943, 973), CURB + .01f, S(0x86786a, M_GRIP, .95f), Finish(), 0);
  Finish dirt = S(0x7c6c5c, M_GRIP, .95f), side = S(0x665a4e, M_GRIP, .95f), ply = S(0xb8905c, M_PLY, .55f), steel = S(0x5a5e60, M_METAL, .5f, 0, .5f);
  wSlope({-287, CURB, 961}, {-344, CURB + 5.4f, 961}, 4.6f, dirt, side, SF_DIRT, true);
  wSlope({-344, CURB + 5.4f, 961}, {-350, CURB + 6.4f, 961}, 4.6f, ply, S(0x7c5c38, M_WOOD, .8f), SF_WOOD, true);
  wSlope({-406, CURB, 961}, {-364.5f, CURB + 3.1f, 961}, 6, dirt, side, SF_DIRT, true);
  m.st = steel;
  for (float s : {-1.f, 1.f})
    for (float x = -300; x > -350; x -= 7) {
      float y = CURB + 5.4f * (-287 - x) / 57;
      m.bbox({x - .08f, 0, 961 + s * 4.75f - .08f}, {x + .08f, y + .5f, 961 + s * 4.75f + .08f});
    }
  m.st = S(0x5a4c40, M_GRIP, 1);
  for (int i = 0; i < 14; i++) {
    float x0 = -424 + (i * 37) % 118, z = 946.5f + (i * 29) % 25, dz = (i * 13) % 7 - 3.f;
    if (z + dz < 945 || z + dz > 971.5f) dz = 0;
    for (float s : {-.8f, .8f})
      patch(m, 8, 1, [&](float u, float v) { return vec3{x0 + u * 30, CURB + .02f + .001f * i, z + s + smooth(0, 1, u) * dz + (.5f - v) * .34f}; });
  }
  static const unsigned cc[] = {0x8a3a24, 0x2a5a8a, 0x3a6a4a};
  for (int i = 0; i < 3; i++) {
    float z = 953.5f + i * 5;
    m.st = S(cc[i], M_CORRUGATE, .6f);
    m.bbox({-363.5f, CURB, z}, {-351.5f, CURB + 2.6f, z + 2.44f}, 4);
    solidBox({-363.5f, 0, z}, {-351.5f, CURB + 2.6f, z + 2.44f}, SF_METAL);
    m.st = S(cc[(i + 1) % 3], M_METAL, .6f);
    for (float x : {-363.5f, -351.5f}) m.bbox({x - .06f, CURB, z - .05f}, {x + .06f, CURB + 2.65f, z + 2.5f});
  }
  for (int i = 0; i < 6; i++) {
    m.st = S(0x9a9a92, M_STONE, .85f, 0, 1);
    float z = 946 + (i % 3) * 1.3f, y = CURB + .62f + (i / 3) * 1.1f;
    m.cyl({-318, y, z + (i / 3) * .65f}, {-310, y, z + (i / 3) * .65f}, .62f, .62f, 14);
  }
  solidBox({-318, 0, 945.4f}, {-310, CURB + 2.3f, 949.4f}, SF_CONCRETE, true);
  for (int i = 0; i < 4; i++) {
    m.st = S(0x7a4a30, M_METAL, .7f, 0, .3f);
    float y = CURB + .3f + (i / 2) * .42f;
    m.bbox({-338, y - .18f, 946 + (i % 2) * .7f}, {-324, y - .14f, 946.4f + (i % 2) * .7f});
    m.bbox({-338, y + .14f, 946 + (i % 2) * .7f}, {-324, y + .18f, 946.4f + (i % 2) * .7f});
    m.bbox({-338, y - .14f, 946.17f + (i % 2) * .7f}, {-324, y + .14f, 946.23f + (i % 2) * .7f});
  }
  solidBox({-338, 0, 945.9f}, {-324, CURB + .92f, 947.2f}, SF_METAL, true);
  rail({{-338, CURB + .93f, 947.2f}, {-324, CURB + .93f, 947.2f}}, SF_METAL, "Girder Stack");
  for (float x : {-420.f, -408.f, -396.f, -384.f, -372.f, -360.f, -348.f, -336.f, -324.f, -312.f, -300.f}) jersey(x, 974.2f, 0, 5, 0xc8c2b4, ((int)x / 12) & 3);
  for (float s : {-1.f, 1.f}) {
    sign({-283.5f, CURB + 1.4f, 961 + s * 7 + 1.2f}, {0, 0, -2.4f}, {0, 1.17f, 0}, twWork[s > 0 ? 0 : 1], .03f, {1, 1, 1}, true);
    m.st = steel;
    for (float z : {-1.f, 1.f}) m.cyl({-283.4f, CURB, 961 + s * 7 + z}, {-283.4f, CURB + 2.6f, 961 + s * 7 + z}, .04f, .04f, 6);
    for (int i = 0; i < 4; i++) prop(PR_CONE, {-284.f - i * 3, CURB, 961 + s * 5.6f}, 0);
  }
  dumpster(-292, 948, 0, 0x2a5a3a, 1);
  wLamp({-306, 9, 967}, {3, 2.6f, 1.8f}, 30);
  wLamp({-366, 9.5f, 967}, {3, 2.6f, 1.8f}, 30);
  for (float x : {-306.f, -366.f}) {
    m.st = S(0xf2c21a, M_METAL, .5f);
    m.cyl({x, CURB, 971}, {x, CURB + 8, 971}, .09f, .07f, 8);
    m.st = S(0xfff4d0, M_GLOW, .5f, .5f);
    m.box({x, CURB + 8, 970.7f}, {.9f, .32f, .1f});
    solid(SOL_CYL, {x, 0, 971}, {.15f, 0, .15f}, 0, 0, 8, 8, SF_METAL, true);
  }
}

bool Kit::west(const Block &b, bool nr) {
  switch (b.special) {
    case BK_TIMES:
      timesBlock(b, nr);
      return true;
    case BK_EMPIRE:
      empire(b, nr);
      return true;
    case BK_HERALD:
      herald(b, nr);
      return true;
    case BK_GARDEN:
      arena(b, nr);
      return true;
    case BK_POST:
      postOffice(b, nr);
      return true;
    case BK_PORTAUTH:
      busTerminal(b, nr);
      return true;
    case BK_BRYANT:
      bryant(b, nr);
      return true;
    case BK_JAVITS:
      convention(b, nr);
      return true;
    default:
      return false;
  }
}
