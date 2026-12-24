// Kit: New Jersey: the low bank, the horizon beyond, the East River.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/math.h"
#include "map/map.h"
#include "paint/atlas.h"
#include "paint/canvas.h"
#include "render/mesh.h"
#include "world/kit.h"
#include "world/world_types.h"

// ---- the low bank of the Jersey side: piers, marina, works, export terminal; and what can be seen beyond ----
void Kit::sailBoat(vec3 p, float yaw, float L, int seed, bool fine) {
  Rng r(seed);
  MB m = mb();
  m.X = mAt(p, yaw);
  static const unsigned hc[] = {0xf2f0ea, 0x1f3a5c, 0xf2f0ea, 0x7a1f1c, 0xe4ddc8};
  const float B = L * .3f;
  unsigned hc_ = hc[r.i(5)];
  if (!fine) {
    m.st = S(hc_, M_CARPAINT, .35f);
    m.quad({0, -1, B * .4f}, {L * .6f, -1, B * .5f}, {L, -.6f, 0}, {L, -.6f, 0});
    m.quad({L * .6f, -1, -B * .5f}, {0, -1, -B * .4f}, {L, -.6f, 0}, {L, -.6f, 0});
    m.quad({0, -2.3f, B * .4f}, {L * .6f, -2.3f, B * .45f}, {L * .6f, -1, B * .5f}, {0, -1, B * .4f});
    m.quad({L * .6f, -2.3f, -B * .45f}, {0, -2.3f, -B * .4f}, {0, -1, -B * .4f}, {L * .6f, -1, -B * .5f});
    m.st = S(0xf0eee6, M_PLAIN, .45f);
    if (r.chance(.6f)) {
      m.st = S(0xd8dcdc, M_METAL, .3f, 0, .8f);
      strip(m, {L * .55f, -1, 0}, {L * .55f, L * 1.15f, 0}, {0, 0, 1}, .1f);
    } else
      m.box({L * .5f, -.2f, 0}, {L * .2f, .8f, B * .3f}, 4);
    return;
  }
  hull(m, L, B, -1.1f, 1.2f, S(hc_, M_CARPAINT, .35f), 0x3a1a18, 10, .45f, .5f, .75f);
  m.st = S(0xc8b48c, M_WOOD, .7f);
  deckTop(m, L, B, -1.12f, .45f, .75f, .5f, 8);
  m.st = S(0xf0eee6, M_PLAIN, .45f);
  if (r.chance(.6f)) {
    m.roundBox({L * .45f, -.85f, 0}, {L * .2f, .35f, B * .3f}, .15f);
    m.st = S(0xd8dcdc, M_METAL, .3f, 0, .8f);
    m.cyl({L * .55f, -1, 0}, {L * .55f, L * 1.15f, 0}, .06f, .04f, 7, false);
    m.cyl({L * .55f, .3f, 0}, {L * .12f, .4f, 0}, .05f, .05f, 5, false);
    m.st = S(0x2a4a7a, M_CLOTH, .8f);
    m.cyl({L * .53f, .42f, 0}, {L * .14f, .5f, 0}, .14f, .11f, 7);
    wire({xform(m.X, {L * .55f, L * 1.15f, 0}), xform(m.X, {L * .98f, -.6f, 0})}, .012f, 0x9aa0a2);
  } else {
    m.roundBox({L * .5f, -.5f, 0}, {L * .24f, .65f, B * .34f}, .2f);
    m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
    m.bbox({L * .3f, -.35f, -B * .35f}, {L * .72f, .0f, B * .35f}, 12);
    m.st = S(0xf0eee6, M_PLAIN, .45f);
    m.bbox({L * .3f, .9f, -B * .28f}, {L * .55f, 1.0f, B * .28f});
    for (float s : {-1.f, 1.f})
      for (float x : {.32f, .53f}) m.cyl({L * x, .1f, s * B * .26f}, {L * x, .9f, s * B * .26f}, .03f, .03f, 5, false);
  }
  hullSolid(p, yaw, L, B, -1.0f, SF_METAL);
}

void Kit::crane(vec3 p, float H, float reach, bool fine) {
  MB m = mb();
  m.st = S(0xd8641c, M_METAL, .55f);
  for (float x : {-9.f, 9.f})
    for (float z : {-7.f, 7.f}) {
      m.bbox({p.x + x - .6f, p.y, p.z + z - .6f}, {p.x + x + .6f, p.y + H, p.z + z + .6f}, 4);
      if (fine) solidBox({p.x + x - .8f, p.y, p.z + z - .8f}, {p.x + x + .8f, p.y + H, p.z + z + .8f}, SF_METAL);
    }
  for (float x : {-9.f, 9.f}) {
    strut(m, {p.x + x, p.y + 5, p.z - 7}, {p.x + x, p.y + 5, p.z + 7}, .8f, 1);
    strut(m, {p.x + x, p.y + H, p.z - 7}, {p.x + x, p.y + H, p.z + 7}, .9f, 1.2f);
    strut(m, {p.x + x, p.y + 5, p.z - 7}, {p.x + x, p.y + H, p.z + 7}, .4f, .4f);
  }
  for (float z : {-7.f, 7.f}) {
    strut(m, {p.x - 9, p.y + H * .55f, p.z + z}, {p.x + 9, p.y + H * .55f, p.z + z}, .8f, 1);
    strut(m, {p.x - 9, p.y + H * .55f, p.z + z}, {p.x + 9, p.y + H, p.z + z}, .4f, .4f);
  }
  for (float z : {-2.4f, 2.4f}) {
    strut(m, {p.x - 22, p.y + H + .8f, p.z + z}, {p.x + reach, p.y + H + .8f, p.z + z}, .6f, 1.6f, true);
    strut(m, {p.x + 4, p.y + H + 14, p.z + z * .4f}, {p.x + reach * .92f, p.y + H + 1.6f, p.z + z}, .14f, .14f);
    strut(m, {p.x + 4, p.y + H + 14, p.z + z * .4f}, {p.x - 20, p.y + H + 1.6f, p.z + z}, .14f, .14f);
    strut(m, {p.x + 9, p.y + H, p.z + z}, {p.x + 4, p.y + H + 14, p.z + z * .4f}, .6f, .6f);
    strut(m, {p.x - 9, p.y + H, p.z + z}, {p.x + 4, p.y + H + 14, p.z + z * .4f}, .5f, .5f);
  }
  if (fine)
    for (float x = -20; x < reach; x += 5) strut(m, {p.x + x, p.y + H + .8f, p.z - 2.4f}, {p.x + x, p.y + H + .8f, p.z + 2.4f}, .3f, .5f);
  m.st = S(0xf0ece2, M_PLAIN, .5f);
  m.bbox({p.x - 20, p.y + H + 1.6f, p.z - 2.6f}, {p.x - 12, p.y + H + 5, p.z + 2.6f}, 4);
  m.st = S(0x24343a, M_METAL, .15f, 0, .8f);
  m.box({p.x + 14, p.y + H - 1.6f, p.z}, {1.2f, 1.1f, 1.2f});
  m.st = S(0x1c1e20, M_METAL);
  for (float z : {-1.f, 1.f}) m.cyl({p.x + 18, p.y + 9, p.z + z}, {p.x + 18, p.y + H, p.z + z}, .04f, .04f, 4, false);
  m.st = S(0xd8b01c, M_METAL, .5f);
  m.box({p.x + 18, p.y + 8.8f, p.z}, {1.2f, .2f, 5.6f});
}

void Kit::yard(const Rect &t, bool fine) {
  const float Y = NJ_LOW;
  auto in = [&](float x, float z) { return t.has(std::min(x, -1261.f), z); };
  const Rect f{NJ_SHORE, YARD_X, YARD_Z0, YARD_Z1};
  float z0 = std::max(t.z0, f.z0), z1 = std::min(t.z1, f.z1);
  if (z1 <= z0) return;
  MB m = mb();
  m.st = S(0x5c5c5e, M_ASPHALT, .95f);
  m.quad({f.x0, Y, z1}, {f.x1, Y, z1}, {f.x1, Y, z0}, {f.x0, Y, z0});
  m.st = S(0x6b6154, M_STONE, .95f, 0, .6f);
  m.quad({f.x1, RIVERBED, z1}, {f.x1, RIVERBED, z0}, {f.x1, Y, z0}, {f.x1, Y, z1});
  if (z0 == f.z0) m.quad({f.x1, RIVERBED, z0}, {f.x0, RIVERBED, z0}, {f.x0, Y, z0}, {f.x1, Y, z0});
  if (z1 == f.z1) m.quad({f.x0, RIVERBED, z1}, {f.x1, RIVERBED, z1}, {f.x1, Y, z1}, {f.x0, Y, z1});
  if (fine) {
    solidBox({f.x1 - 1.2f, RIVERBED, z0}, {f.x1, Y, z1}, SF_CONCRETE);
    if (z0 == f.z0) {
      solidBox({f.x0, RIVERBED, z0}, {f.x1, Y, z0 + 1.2f}, SF_CONCRETE);
      ladder({f.x0 + 30, WATER_Y, z0}, -PI / 2, Y - WATER_Y);
    }
    if (z1 == f.z1) {
      solidBox({f.x0, RIVERBED, z1 - 1.2f}, {f.x1, Y, z1}, SF_CONCRETE);
      ladder({f.x0 + 30, WATER_Y, z1}, PI / 2, Y - WATER_Y);
    }
    for (float z = f.z0 + 10; z < f.z1; z += 26)
      if (z >= z0 && z < z1) {
        m.st = S(0x2c2e30, M_METAL, .6f);
        m.cyl({f.x1 - .8f, Y, z}, {f.x1 - .8f, Y + .5f, z}, .2f, .16f, 10);
        m.st = S(0x161718, M_RUBBER, .9f);
        m.cyl({f.x1 + .35f, WATER_Y + .4f, z + 6}, {f.x1 + .35f, WATER_Y + 3.4f, z + 6}, .45f, .45f, 12);
      }
    street_(t, {RIVER_RD + NJ_HW, Y + .006f, 560}, {-1160, Y + .006f, 560}, NJ_HW, {RIVER_RD}, true);
  }
  // stacks of boxes: rows along x, blocks separated by lanes for the trucks
  static const unsigned cc[] = {0x8a2c22, 0x1f4a7a, 0x2a6a4a, 0xc8761c, 0x6a6e72, 0x7a2a4a, 0xd0b03a, 0x2a7a8a, 0xb8b4a8};
  for (int b = 0; b < 4; b++) {
    float bz = b < 2 ? 482 + b * 29.f : 640 + (b - 2) * 27.f;
    for (int i = 0; i < 5; i++)
      for (int j = 0; j < 7; j++) {
        Rng r(b * 1000 + i * 50 + j);
        float x = -1262 + i * 13.1f + (b & 1) * 4, z = bz + j * 2.62f;
        int h = r.i(5);
        if (b == 3 && i > 2) h = std::max(0, 3 - j / 2);
        if (!in(-1230, z) || !h) continue;
        for (int k = 0; k < h; k++) {
          unsigned c = cc[r.i(9)];
          int tag = r.i(12);
          if (fine)
            container(m, {x, Y + k * 2.61f, z}, true, c, tag);
          else if (k == h - 1) {
            m.st = S(c, M_CORRUGATE, .7f);
            m.bbox({x, Y, z}, {x + 12.2f, Y + h * 2.61f, z + 2.44f}, 4);
          }
        }
        if (fine) solidBox({x, Y, z}, {x + 12.2f, Y + h * 2.61f, z + 2.44f}, SF_METAL);
        if (fine && h < 3) rail({{x, Y + h * 2.61f + .01f, z + 2.44f}, {x + 12.2f, Y + h * 2.61f + .01f, z + 2.44f}}, SF_METAL, "Container");
      }
  }
  // the ship and its cranes
  if (in(-1240, 600)) {
    vec3 p{-1134, 0, 716};
    {
      MB q = mb();
      q.X = mAt(p, -PI / 2);
      hull(q, 246, 27, 6, 12, S(0x7a1f1c, M_CARPAINT, .5f), 0x3a4a3a, fine ? 26 : 12, .74f, 1.4f, .92f);
      q.st = S(0x6a4a3c, M_PLAIN, .8f);
      deckTop(q, 246, 27, 6, .74f, .92f, 1.4f, fine ? 16 : 8);
      q.st = S(0xf0ece2, M_PLAIN, .5f);
      q.bbox({12, 6, -12}, {28, 27, 12}, 4);
      q.bbox({14, 27, -14.5f}, {24, 30, 14.5f}, 4);
      q.st = S(0x24343a, M_METAL, .12f, 0, .85f);
      q.bbox({13.9f, 28.2f, -14.6f}, {24.1f, 29.4f, 14.6f}, 12);
      q.st = S(0x7a1f1c, M_CARPAINT, .5f);
      q.bbox({6, 6, -4}, {12, 31, 4}, 4);
      decal(q, {70, 1.6f, -13.6f}, {-1, 0, 0}, {0, .1f, 0}, tSay[32]);
      for (int s = 0; s < 2; s++) decal(q, {s ? 150.f : 70, .4f, s ? -13.62f : 13.62f}, {s ? -80.f : 80, 0, 0}, {0, 4.6f, 0}, tSay[32]);
      Rng r(77);
      for (int i = 0; i < 13; i++)
        for (int j = 0; j < 9; j++) {
          int h = 1 + r.i(5);
          for (int k = 0; k < h; k++) {
            unsigned c = cc[r.i(9)];
            vec3 lo{36 + i * 13.f, 6.6f + k * 2.61f, -11.4f + j * 2.54f};
            if (fine)
              container(q, lo, true, c, -1);
            else if (k == h - 1 || ((j == 0 || j == 8) && i % 3 == 0)) {
              q.st = S(c, M_CORRUGATE, .7f);
              q.bbox({lo.x, k == h - 1 && j > 0 && j < 8 ? 6.f : lo.y, lo.z}, lo + vec3{12.2f, 2.6f, 2.44f}, k == h - 1 ? 4 : 12);
            }
          }
        }
    }
    if (fine) {
      hullSolid(p, -PI / 2, 246, 27, 6.6f);
      solidBox({-1146, 6, 516}, {-1122, 11.5f, 680}, SF_METAL);
      solidBox({-1146, 6, 686}, {-1122, 30, 706}, SF_METAL);
    }
  }
  for (float z : {516.f, 640.f})
    if (in(-1240, z)) crane({YARD_X - 12, Y, z}, 34, 44, fine);
  vec3 q = NJ_YARD;
  if (!in(q.x, q.z)) return;
  m.st = S(0xf2c21a, M_PAINT, .7f);
  for (float s : {-1.f, 1.f}) {
    m.quad({q.x - 5, Y + .02f, q.z + s * 3.6f + .12f}, {q.x + 5, Y + .02f, q.z + s * 3.6f + .12f}, {q.x + 5, Y + .02f, q.z + s * 3.6f - .12f},
           {q.x - 5, Y + .02f, q.z + s * 3.6f - .12f});
    m.quad({q.x + s * 5 - .12f, Y + .02f, q.z + 3.6f}, {q.x + s * 5 + .12f, Y + .02f, q.z + 3.6f}, {q.x + s * 5 + .12f, Y + .02f, q.z - 3.6f},
           {q.x + s * 5 - .12f, Y + .02f, q.z - 3.6f});
  }
  container(m, {q.x + 7, Y, q.z - 9}, false, 0x24303a, -1);
  for (float s : {-1.f, 1.f}) {
    m.st = S(0x24303a, M_CORRUGATE, .7f);
    plate(m, {q.x + 7 + (s > 0 ? 2.44f : 0), Y + 2.6f, q.z + 3.2f}, {q.x + 7 + (s > 0 ? 2.44f : 0), Y + .1f, q.z + 3.2f},
          {q.x + 7 + (s > 0 ? 3.4f : -1), Y + .1f, q.z + 4.1f}, {q.x + 7 + (s > 0 ? 3.4f : -1), Y + 2.6f, q.z + 4.1f}, .06f);
  }
  blk({q.x - 22, Y, q.z - 14}, {q.x - 12, Y + 3, q.z - 10.5f}, S(0xd8d0b8, M_CORRUGATE, .7f), fine);
  panes({q.x - 22, Y, q.z - 10.5f}, {1, 0, 0}, {0, 0, 1}, 10, 3, 1, 1.8f, 1.2f, 1, 3, 811);
  sign({q.x - 21, Y + 3.05f, q.z - 10.45f}, {8, 0, 0}, {0, 1.3f, 0}, tTown[23], .3f);
  if (!fine) return;
  solidBox({q.x + 7, Y, q.z - 9}, {q.x + 9.44f, Y + 2.6f, q.z + 3.2f}, SF_METAL);
  Rng r(4);
  for (int i = 0; i < 16; i++) tinCar({-1258 + (i % 8) * 3.1f, Y, 590.f + (i / 8) * 16}, i & 1 ? PI / 2 : -PI / 2, r.chance(.75f) ? 1 : 3, carTint(r), true);
  for (float x : {-1255.f, -1215.f, -1172.f}) prop(PR_LAMP, {x, Y, 572}, -PI / 2);
  {
    vec3 a{-1254, Y, 628}, b{-1242, Y + 3.2f, 628};
    m.st = S(0xb8a030, M_METAL, .6f);
    Way w({a, b});
    ribbon(w, 0, 1, -2.4f, 2.4f, .02f, S(0x8a8478, M_METAL, .7f));
    m.st = S(0xb8a030, M_METAL, .6f);
    for (float s : {-2.4f, 2.4f}) strut(m, a + vec3{0, -.1f, s}, b + vec3{0, -.25f, s}, .2f, .5f, true);
    strut(m, {b.x - .3f, Y, b.z - 2}, {b.x - .3f, b.y, b.z - 2}, .3f, .3f);
    strut(m, {b.x - .3f, Y, b.z + 2}, {b.x - .3f, b.y, b.z + 2}, .3f, .3f);
    slope(a, b, 2.4f, .1f, .02f, SF_METAL);
  }  // loading ramp left pointing at the river
}

void Kit::lowBank(const Rect &t, bool fine) {
  if (t.x1 < -1300) return;
  const float Y = NJ_LOW;
  MB m = mb();
  yard(t, fine);
  auto on = [&](float z) { return z >= t.z0 && z < t.z1; };
  const Finish wd = S(0x7a6a56, M_WOOD, .9f, 0, .5f);
  auto jetty = [&](float x0, float x1, float a, float b, Finish top, float y) {
    m.st = top;
    m.quad({x0, y, b}, {x1, y, b}, {x1, y, a}, {x0, y, a});
    m.st = S(0x4a3c30, M_WOOD, .9f, 0, .6f);
    m.bbox({x0, y - .5f, a}, {x1, y - .001f, b}, 12);
    if (fine) {
      solidBox({x0, RIVERBED, a}, {x1, y, b}, SF_WOOD);
      for (float x = x0 + 2; x < x1; x += 5)
        for (float z : {a + .2f, b - .2f}) m.cyl({x, RIVERBED + 4, z}, {x, y - .4f, z}, .18f, .18f, 6, false);
      ladder({x1 - 4, WATER_Y, b}, PI / 2, y - WATER_Y);
    }
  };
  if (on(-930)) {
    stumps(-1266, -1196, -952, -910, 301, fine);
    m.st = S(0x5a3a2c, M_METAL, .8f);
    for (float z : {-944.f, -918.f})
      for (float x : {-1258.f, -1246.f}) {
        m.bbox({x - .3f, RIVERBED, z - .3f}, {x + .3f, 15, z + .3f});
        if (fine) solidBox({x - .3f, RIVERBED, z - .3f}, {x + .3f, 15, z + .3f}, SF_METAL);
      }
    for (float x : {-1258.f, -1246.f}) {
      strut(m, {x, 14.5f, -944}, {x, 14.5f, -918}, .5f, 1.2f);
      strut(m, {x, 7, -944}, {x, 14, -918}, .25f, .25f);
      strut(m, {x, 14, -944}, {x, 7, -918}, .25f, .25f);
    }
    jetty(NJ_SHORE, -1210, -884, -872, wd, Y);
  }
  if (on(-880) && fine) {
    m.st = S(0x5a4030, M_METAL, .8f);
    for (float x = -1286; x < -1274; x += 6) {
      m.box({x, Y + .08f, -905}, {.06f, .07f, 50});
      m.box({x + 1.44f, Y + .08f, -905}, {.06f, .07f, 50});
    }
    m.st = S(0x4a3a2c, M_WOOD, .95f);
    for (float z = -954; z < -856; z += 1.2f)
      for (float x : {-1285.3f, -1279.3f}) m.box({x, Y + .02f, z}, {1.3f, .05f, .12f});
    boxcar({-1285.3f, Y, -930}, 0x7a3a24, 34);
    boxcar({-1285.3f, Y, -912}, 0x2a4a6a, 36);
    boxcar({-1279.3f, Y, -890}, 0x6a5a34, 32);
  }
  if (on(-640)) {
    shed(-1289, -1273, -694, -590, Y, 12, 0x8a5a44, 0x4a4540, fine, true);
    docks({-1289, Y, -692}, {0, 0, 1}, {-1, 0, 0}, 100, 9, 5, 4.4f, fine ? 4 : -1);
    sign({-1272.9f, Y + 7.6f, -600}, {0, 0, -84}, {0, 3.6f, 0}, tTown[24], .15f);
    jetty(NJ_SHORE, -1222, -650, -636, wd, Y);
  }
  if (on(-400)) {  // marina
    jetty(NJ_SHORE, -1186, -452, -446, wd, -.5f);
    jetty(NJ_SHORE, -1186, -402, -396, wd, -.5f);
    jetty(NJ_SHORE, -1186, -352, -346, wd, -.5f);
    if (fine)
      for (float z : {-449.f, -399.f, -349.f}) {
        slope({NJ_SHORE - 7, Y, z}, {NJ_SHORE + .2f, -.5f, z}, 2.4f, .5f, .02f, SF_WOOD);
        slope({NJ_SHORE + 6, -.5f, z}, {NJ_SHORE - 1, Y, z}, 2, .3f, .02f, SF_WOOD);
        m.st = wd;
        m.quad({NJ_SHORE + 6, -.48f, z + 2}, {NJ_SHORE + 6, -.48f, z - 2}, {NJ_SHORE - 1, Y + .02f, z - 2}, {NJ_SHORE - 1, Y + .02f, z + 2});
      }
    for (int k = 0; k < 3; k++)
      for (int i = 0; i < 11; i++)
        for (int s = 0; s < 2; s++) {
          Rng r(k * 100 + i * 2 + s);
          if (r.chance(.2f)) continue;
          float x = -1258 + i * 6.4f, z = -449 + k * 50.f + (s ? 3.8f : -3.8f);
          sailBoat({x, 0, z}, s ? PI / 2 : -PI / 2, r.r(8, 13), k * 100 + i * 2 + s, fine);
        }
    blk({-1290, Y, -372}, {-1276, Y + 6, -330}, S(0x8fa4b0, M_PLAIN, .8f), fine, SF_WOOD);
    {
      MB q = mb();
      roof2(q, -1290, -1276, -372, -330, Y + 6, 3.2f, false, .8f, S(0x4a4644, M_ROOF, .95f));
    }
    panes({-1276, Y, -330}, {0, 0, -1}, {1, 0, 0}, 42, 10, 2, 2.4f, 1.5f, .9f, 2.8f, 820, fine ? 0xf4f2ea : 0);
    panes({-1290, Y, -372}, {0, 0, 1}, {-1, 0, 0}, 42, 10, 2, 2.0f, 1.5f, .9f, 2.8f, 822, fine ? 0xf4f2ea : 0);
    sign({-1290.1f, Y + 4.6f, -362}, {0, 0, 22}, {0, 1.3f, 0}, tTown[25], .3f);
  }
  if (on(-165)) {  // the coffee works, with a cup that steams in neon toward Manhattan
    blk({-1290, Y, -232}, {-1273, Y + 24, -98}, S(0xb8a078, M_FACADE, .9f, 0, 6 / 8.f), fine);
    m.st = S(0xb8a078, M_BRICK, .9f, 0, .6f);
    m.bbox({-1290.3f, Y + 23.4f, -232.3f}, {-1272.7f, Y + 24.6f, -97.7f});
    panes({-1273, Y, -98}, {0, 0, -1}, {1, 0, 0}, 134, 26, 6, 3.6f, 2.4f, 1.2f, 3.8f, 830);
    panes({-1290, Y, -232}, {0, 0, 1}, {-1, 0, 0}, 134, 26, 6, 3.6f, 2.4f, 1.2f, 3.8f, 834);
    m.st = S(0x9a8462, M_BRICK, .9f, 0, .6f);
    m.cyl({-1282, Y + 24, -112}, {-1282, Y + 52, -112}, 2.4f, 1.8f, fine ? 20 : 8);
    if (fine) solid(SOL_CYL, {-1282, 0, -112}, {2.4f, 0, 2.4f}, 0, Y + 20, Y + 52, Y + 52, SF_BRICK);
    m.st = S(0x2a2c30, M_METAL, .5f);
    for (float z = -224; z < -128; z += 8) {
      m.cyl({-1275, Y + 24.6f, z}, {-1275, Y + 40, z}, .14f, .14f, 5, false);
      m.cyl({-1284, Y + 24.6f, z}, {-1275, Y + 36, z}, .09f, .09f, 4, false);
    }
    for (float h : {27.f, 33.f, 40.f}) m.cyl({-1275, Y + h, -224}, {-1275, Y + h, -128}, .1f, .1f, 5, false);
    sign({-1274.7f, Y + 27, -150}, {0, 0, -74}, {0, 10.5f, 0}, tTown[26], .9f);
    sign({-1274.7f, Y + 26, -128}, {0, 0, -19}, {0, 19, 0}, tTown[27], .9f);
    jetty(NJ_SHORE, -1236, -190, -170, S(0x8c867a, M_SIDEWALK, .9f), Y);
    if (fine) {
      docks({-1290, Y, -228}, {0, 0, 1}, {-1, 0, 0}, 60, 6, 5, 4.4f, 1);
      m.st = S(0x5a4632, M_CLOTH, .9f);
      for (int i = 0; i < 9; i++) m.roundBox({-1250 + (i % 3) * 1.3f, Y + .4f + (i / 6) * .7f, -186.f + (i % 2) * 1.1f}, {.6f, .36f, .5f}, .2f);
    }
  }
  if (on(110)) {
    m.st = S(0xc8b48c, M_ROOF, .95f);
    m.quad({RIVER_RD + NJ_HW + 2.6f, Y + .01f, 190}, {NJ_SHORE, Y + .01f, 190}, {NJ_SHORE, Y + .01f, 30}, {RIVER_RD + NJ_HW + 2.6f, Y + .01f, 30});
    m.st = S(0x6a4438, M_METAL, .8f);
    m.bbox({-1258, WATER_Y - 1, 70}, {-1212, .8f, 142}, 4);
    m.st = S(0x9a7448, M_ROOF, .95f);
    m.quad({-1257.5f, .82f, 122}, {-1212.4f, .82f, 122}, {-1212.4f, .82f, 90}, {-1257.5f, .82f, 90});
    m.quad({-1224, .82f, 118}, {-1212.4f, 3.4f, 116}, {-1212.4f, 3.4f, 96}, {-1224, .82f, 94});
    m.quad({-1212.4f, .8f, 118}, {-1212.4f, .8f, 94}, {-1212.4f, 3.4f, 96}, {-1212.4f, 3.4f, 116});
    m.quad({-1224, .82f, 118}, {-1212.4f, .8f, 118}, {-1212.4f, 3.4f, 116}, {-1212.4f, 3.4f, 116});
    m.quad({-1212.4f, .8f, 94}, {-1224, .82f, 94}, {-1212.4f, 3.4f, 96}, {-1212.4f, 3.4f, 96});
    if (fine) {
      solidBox({-1258, RIVERBED, 70}, {-1212, .8f, 142}, SF_METAL);
      solidBox({-1257.5f, .5f, 90}, {-1212.4f, .82f, 122}, SF_DIRT);
      solid(SOL_WEDGE, {-1218.2f, 0, 106}, {5.8f, 0, 11}, 0, .5f, .82f, 3.4f, SF_DIRT);
      ladder({-1212, WATER_Y, 84}, 0, .8f - WATER_Y);
      ladder({-1230, WATER_Y, 142}, PI / 2, .8f - WATER_Y);
      ladder({-1230, WATER_Y, 70}, -PI / 2, .8f - WATER_Y);
    }
    m.st = S(0x8a7058, M_ROOF, .95f);
    for (float z : {82.f, 129.f}) {
      m.cyl({-1247, .8f, z}, {-1247, 6.2f, z}, 7.5f, .4f, fine ? 22 : 8);
      if (fine)
        for (int k = 0; k < 6; k++) {
          float q = k * PI / 3;
          solid(SOL_WEDGE, vec3{-1247, 0, z} - yawDir(q) * 3.6f, {3.6f, 0, 2.2f}, q, .5f, .8f, 6.0f, SF_DIRT);
        }
    }
    vec3 a{-1283.6f, Y, 106}, b{-1270.6f, Y + 3.0f, 106};
    Way w({a, b});
    ribbon(w, 0, 1, -3.4f, 3.4f, .02f, S(0x9a7448, M_ROOF, .95f));
    m.st = S(0x9a7448, M_ROOF, .95f);
    for (float s : {-1.f, 1.f}) m.quad({a.x, Y, a.z + s * 3.4f}, {b.x, Y, b.z + s * 5.4f}, {b.x, b.y, b.z + s * 3.4f}, {a.x, a.y, a.z + s * 3.4f});
    m.quad({b.x, Y, b.z + 5.4f}, {b.x, Y, b.z - 5.4f}, {b.x, b.y, b.z - 3.4f}, {b.x, b.y, b.z + 3.4f});
    if (fine) {
      slope(a, b, 3.4f, .4f, .02f, SF_DIRT);
      Rng r(9);
      for (int i = 0; i < 7; i++) tinCar({-1286, Y + .01f, 40.f + i * 6}, r.chance(.5f) ? 0 : PI, 1, carTint(r), true);
    }
  }  // dirt barge and a jump onto it
  if (on(330)) {
    shed(-1290, -1274, 270, 400, Y, 9, 0x7a7466, 0x504a44, fine, true);
    stumps(-1266, -1206, 300, 344, 330, fine);
    if (fine) docks({-1290, Y, 274}, {0, 0, 1}, {-1, 0, 0}, 120, 10, 5, 4.6f, 0);
    say(35, {-1273.9f, Y + 5.4f, 360}, {0, 0, -26}, 3);
  }
  if (on(830))
    for (int i = 0; i < 6; i++) {
      float z = 745 + i * 34.f, x = -1291;
      if (z > 990) break;
      m.st = S(i % 3 == 1 ? 0xc8d0ce : 0xe0dccc, M_PLAIN, .6f);
      m.cyl({x, Y, z}, {x, Y + 11, z}, 13, 13, fine ? 36 : 14);
      m.st = S(0x9a9f9c, M_METAL, .6f);
      m.cyl({x, Y + 11, z}, {x, Y + 11.4f, z}, 13.2f, 13.2f, fine ? 36 : 14);
      if (i % 2 == 0) sign({x + 13.06f, Y + 5.5f, z + 5}, {0, 0, -10}, {0, 2.6f, 0}, tTown[28]);
      if (fine) {
        solid(SOL_CYL, {x, 0, z}, {13, 0, 13}, 0, Y - 1, Y + 11.4f, Y + 11.4f, SF_METAL);
        m.st = S(0xb8a030, M_METAL, .5f);
        const int N = 26;
        for (int k = 0; k < N; k++) {
          float a = -.6f + 2.6f * k / N;
          vec3 q{x + cosf(a) * 13.7f, Y + 11.f * (k + 1) / N, z + sinf(a) * 13.7f};
          m.box(q, {.7f, .04f, .7f});
          solid(SOL_BOX, q, {.8f, 0, .8f}, a, q.y - .1f, q.y, q.y, SF_METAL, true);
        }
      }
    }
}

void Kit::boxcar(vec3 p, unsigned c, int name) {
  MB m = mb();
  m.st = S(c, M_CORRUGATE, .75f);
  m.bbox({p.x - 1.5f, p.y + 1.1f, p.z - 7}, {p.x + 1.5f, p.y + 4.2f, p.z + 7});
  m.st = S(0x2a2624, M_METAL, .7f);
  m.bbox({p.x - 1.3f, p.y + .8f, p.z - 7.4f}, {p.x + 1.3f, p.y + 1.1f, p.z + 7.4f});
  for (float z : {-5.2f, -3.6f, 3.6f, 5.2f})
    for (float s : {-.78f, .78f}) m.cyl({p.x + s - .06f, p.y + .55f, p.z + z}, {p.x + s + .06f, p.y + .55f, p.z + z}, .42f, .42f, 14);
  decal(m, {p.x + 1.52f, p.y + 2.2f, p.z + 5}, {0, 0, -7}, {0, 1.4f, 0}, tSay[name]);
  decal(m, {p.x - 1.52f, p.y + 2.2f, p.z - 5}, {0, 0, 7}, {0, 1.4f, 0}, tSay[name]);
  solidBox({p.x - 1.5f, p.y, p.z - 7}, {p.x + 1.5f, p.y + 4.2f, p.z + 7}, SF_METAL);
  rail({{p.x + 1.5f, p.y + 4.21f, p.z - 7}, {p.x + 1.5f, p.y + 4.21f, p.z + 7}}, SF_METAL, "Boxcar");
}

void Kit::gabled(MB &m, Rng &r, vec3 p) {
  static const unsigned side[] = {0xe0dac8, 0xc0cacc, 0xcfc49f, 0xb0bca8, 0x8a4a38, 0xa06a4c}, rf[] = {0x4a4644, 0x5a4a40, 0x3c4246};
  const float w = r.r(3.8f, 5.2f), d = r.r(5, 6.5f), h = r.chance(.3f) ? 3.4f : 6.f, g = w * .75f;
  vec3 a = p + vec3{-d, 0, -w}, b = p + vec3{d, h, w};
  const Finish wall = S(rgb(side[r.i(6)]) * r.r(.8f, 1.05f), M_FACADE, .9f, 0, 1 / 8.f);
  m.st = wall;
  m.bbox(a, b, 12);
  vec3 r0{a.x, b.y + g, p.z}, r1{b.x, b.y + g, p.z};
  m.st = S(rf[r.i(3)], M_ROOF, .95f);
  m.quad({a.x - .4f, b.y - .2f, b.z + .4f}, {b.x + .4f, b.y - .2f, b.z + .4f}, r1, r0);
  m.quad({b.x + .4f, b.y - .2f, a.z - .4f}, {a.x - .4f, b.y - .2f, a.z - .4f}, r0, r1);
  m.st = S(rgb(side[r.i(6)]) * .9f, M_PLAIN, .9f);
  m.quad({a.x, b.y, a.z}, {a.x, b.y, b.z}, r0, r0);
  m.quad({b.x, b.y, b.z}, {b.x, b.y, a.z}, r1, r1);
}

void Kit::noiseWall(const Rect &t, bool fine) {
  const float X = MAP_X0 - 6, Z0 = MAP_Z0 - 4, Z1 = MAP_Z1 + 4;
  struct Run {
    vec2 a, b;
  };
  for (Run q : {Run{{X, Z1}, {X, Z0}}, Run{{X, Z0}, {NJ_SHORE, Z0}}, Run{{NJ_SHORE, Z1}, {X, Z1}}}) {
    vec2 d = norm(q.b - q.a);
    float L = len(q.b - q.a);
    int n = (int)roundf(L / 5);
    for (int i = 0; i < n; i++) {
      vec2 u = q.a + d * (L * i / n), v = q.a + d * (L * (i + 1) / n), c = (u + v) * .5f;
      if (!t.has(c.x, c.y)) continue;
      float ya = terrainY(u.x, u.y), yb = terrainY(v.x, v.y), w = L / n;
      if (fabsf(ya - yb) > 5) continue;
      const float lo = std::min(ya, yb) - .8f, hi = std::max(ya, yb) + 4.6f;
      Rng r((int)(c.x * 3 + c.y * 7));
      MB m = facade({u.x, 0, u.y}, {d.x, 0, d.y}, {-d.y, 0, d.x});
      m.st = S(rgb(0xa39780) * r.r(.88f, 1.06f), M_STONE, .92f, 0, .6f);
      m.bbox({0, lo, -.12f}, {w, hi, .12f}, 4);
      if (!fine) continue;
      m.st = S(0x8f8674, M_STONE, .9f, 0, 1);
      m.bbox({-.22f, lo, -.24f}, {.22f, hi + .25f, .24f}, 4);
      m.bbox({.22f, hi - .14f, -.18f}, {w - .22f, hi + .1f, .18f});
      m.bbox({.22f, hi - 1.5f, .12f}, {w - .22f, hi - 1.36f, .17f}, 32);
      solidBox({std::min(u.x, v.x) - .15f, lo, std::min(u.y, v.y) - .15f}, {std::max(u.x, v.x) + .15f, hi, std::max(u.y, v.y) + .15f}, SF_CONCRETE);
      if (r.chance(.22f)) {
        const float h = r.r(.9f, 2.1f);
        foliage(m, {w * .5f, std::max(ya, yb) + h, .22f}, {w * .52f, h, .13f}, (int)(130 * h), r, .15f);
      } else if (r.chance(.10f))
        decal(m, {.8f, std::max(ya, yb) + .7f, .13f}, {3.4f, 0, 0}, {0, 1.4f, 0}, tTags[r.i(8)]);
    }
  }
  for (float z = Z0; z < Z1; z += 8)
    if (t.has(X - 6, z) && fabsf(z - BR_Z) > 10) {
      Rng r((int)(z * 5));
      grove(X - r.r(5, 14), NJ_Y, z + r.r(0, 6), r.r(9, 15), fall(r), (int)(z * 3) & 1023, fine);
    }
  auto shut = [&](vec3 p, float yaw) {
    if (!fine || !t.has(p.x, p.z)) return;
    MB m = mb();
    m.X = mAt(p, yaw);
    for (float s : {-1.f, 0.f, 1.f}) prop(PR_SAWHORSE, xform(m.X, {0, 0, s * 2.7f}), yaw);
    m.st = S(0x6a7072, M_METAL, .5f);
    for (float s : {-1.35f, 1.35f}) m.bbox({-1.5f, 0, s - .04f}, {-1.42f, 2.6f, s + .04f});
    board(xform(m.X, {-1.4f, 1.6f, 1.6f}), xdir(m.X, {0, 0, -3.2f}), {0, .97f, 0}, East::tClosed, .05f);
  };
  shut({X + 5, NJ_Y, BR_Z}, 0);
}

void Kit::horizon() {
  MB m = mb();
  m.st = S(0x62723e, M_GRASS, .95f);
  auto q = [&](float a, float b, float c, float d, float y) {
    for (float x = a; x < b - 1; x += 400)
      for (float z = c; z < d - 1; z += 400) {
        float e = std::min(b, x + 400), f = std::min(d, z + 400);
        m.quad({x, y, f}, {e, y, f}, {e, y, z}, {x, y, z});
      }
  };
  q(-3400, -1960, -3000, 3000, NJ_Y);
  q(-1960, -1378, -3000, -1500, NJ_Y);
  q(-1960, -1378, 1200, 3000, NJ_Y);
  m.st = S(0x687a40, M_GRASS, .95f);
  q(-1378, NJ_SHORE, -3000, -1500, NJ_LOW);
  q(-1378, NJ_SHORE, 1200, 3000, NJ_LOW);
  Rng r(2002);
  for (int s = 0; s < 2; s++)
    for (float z = s ? 1200.f : -3000; z < (s ? 3000.f : -1500); z += 26) {
      float x = -1374 + r.r(-4, 4), h = r.r(-4, 1);
      m.st = S(rgb(0x6f665e) * r.r(.7f, 1.1f), M_ROCK, .95f);
      m.bbox({x - 6, 2, z}, {x + r.r(2, 8), NJ_Y + h, z + 26.2f}, 4);
      m.st = S(rgb(0x5a6a34) * r.r(.8f, 1.2f), M_GRASS, .95f);
      m.quad({x, 18, z + 26}, {x + 40, 2, z + 26}, {x + 40, 2, z}, {x, 18, z});
    }
  for (int i = 0; i < 150; i++) {
    float x = r.r(-2700, -1990), z = r.r(-2400, 2400), h = r.r(8, 13), w = r.r(14, 30), d = r.r(12, 24);
    if (r.chance(.12f)) h = r.r(24, 62);
    m.st = S(rgb(r.chance(.5f) ? 0x8a7a68 : 0x9a5a48) * r.r(.7f, 1.2f), M_FACADE, .9f, 0, r.i(8) / 8.f);
    m.bbox({x, NJ_Y, z}, {x + w, NJ_Y + h, z + d}, 4);
  }
  // the next towns: streets of gabled houses that thin out to the west, trees between them, and a wooded ridge behind
  for (int k = 0; k < 8; k++) {
    float x = -1996 - k * 92.f;
    m.st = S(0x4c4c4e, M_ASPHALT, .95f);
    m.bbox({x - 4.5f, NJ_Y - 1, -2200}, {x + 4.5f, NJ_Y + .35f, 2200}, 4);
    for (float z = -2190; z < 2190; z += 14.5f)
      for (float s : {-1.f, 1.f}) {
        if (!r.chance(.80f - k * .07f)) {
          if (r.chance(.4f)) {
            float h = r.r(7, 13);
            m.crown({x + s * r.r(12, 40), NJ_Y + h * .55f, z}, {h * .5f, h * .5f, h * .5f}, rgb(fall(r)) * .8f, z);
          }
          continue;
        }
        gabled(m, r, {x + s * r.r(14, 17), NJ_Y, z});
      }
  }
  const int RN = 60, RM = 5;
  auto hill = [](int i, int j) {
    float z = -3000 + 6000.f * i / RN, u = (float)j / RM;
    return vec3{-2700 - 680 * u, NJ_Y - 1 + sinf(u * 2.5f) * (46 + 62 * landNoise(z * .0021f, 5.5f) + 16 * landNoise(z * .013f, 1.7f)), z};
  };
  const uint32_t v0 = (uint32_t)m.out->v.size();
  for (int i = 0; i <= RN; i++)
    for (int j = 0; j <= RM; j++) {
      m.st = S(rgb(0x5c5a34) * r.r(.7f, 1.2f), M_GRASS, .95f);
      vec3 q = hill(i, j);
      m.vert(q, {.35f, .94f, 0}, {q.x, q.z});
    }
  for (int i = 0; i < RN; i++)
    for (int j = 0; j < RM; j++) {
      uint32_t a = v0 + i * (RM + 1) + j, b = a + RM + 1;
      m.tri(a, a + 1, b + 1);
      m.tri(a, b + 1, b);
    }
  for (int i = 0; i < 1200; i++) {
    int a = r.i(RN), b = i < 300 ? 0 : r.i(RM - 1);
    vec3 q = lerp(lerp(hill(a, b), hill(a + 1, b), r.f()), lerp(hill(a, b + 1), hill(a + 1, b + 1), r.f()), r.f());
    float h = r.r(12, 24);
    m.crown(q + vec3{0, h * .3f, 0}, {h, h * .6f, h * 1.2f}, rgb(fall(r)) * .62f, q.z);
  }
  for (int i = 0; i < 520; i++) {
    float x = r.r(-1950, -1330), z = (i & 1 ? 1 : -1) * r.r(1210, 2300) - (i & 1 ? 0 : 300), h = r.r(9, 16);
    m.crown({x, (x > -1375 ? 12 : NJ_Y) + h * .5f, z}, {h * .55f, h * .55f, h * .55f}, rgb(fall(r)) * .8f, x);
  }
  // refinery to the south-west: tanks, columns, striped stacks
  for (int i = 0; i < 26; i++) {
    float x = r.r(-2300, -2020), z = r.r(850, 1500), k = r.r(12, 26);
    m.st = S(rgb(0xd8d4c4) * r.r(.8f, 1.05f), M_PLAIN, .6f);
    m.cyl({x, NJ_Y, z}, {x, NJ_Y + r.r(9, 15), z}, k, k, 14);
  }
  for (int i = 0; i < 16; i++) {
    float x = r.r(-2200, -2020), z = r.r(900, 1300), h = r.r(26, 70);
    m.st = S(0x8a9294, M_METAL, .5f);
    m.cyl({x, NJ_Y, z}, {x, NJ_Y + h, z}, 2.6f, 2.0f, 8);
    if (i % 4 == 0)
      for (int k = 0; k < 6; k++) {
        m.st = S(k & 1 ? 0xf0ece2 : 0xc8301f, M_PLAIN, .6f);
        m.cyl({x + 14, NJ_Y + k * 14.f, z}, {x + 14, NJ_Y + k * 14.f + 14, z}, 3.2f - k * .2f, 3.0f - k * .2f, 10);
      }
    if (i % 5 == 0) {
      m.st = S(0xffa040, M_GLOW, .5f, 1);
      m.ball({x + 14, NJ_Y + (i % 4 ? h : 86.f) + 3, z}, {1.6f, 3.6f, 1.6f}, 7, 6);
    }
  }
  // across the East River: low works, four striped chimneys, a soft-drink sign in lights, and a cantilever bridge going over
  m.st = S(0x6a6e66, M_STONE, .9f);
  m.bbox({2160, -9, -3000}, {3400, .4f, 3000}, 4);
  for (int i = 0; i < 360; i++) {
    float x = 2172 + r.f() * r.f() * 900, z = r.r(-2700, 2700), h = r.r(8, 26) + (r.chance(.05f) ? r.r(20, 60) : 0), w = r.r(20, 60), d = r.r(16, 50);
    m.st = S(rgb(r.chance(.5f) ? 0x8a5a48 : 0x8a8478) * r.r(.75f, 1.15f), M_FACADE, .9f, 0, r.chance(.6f) ? 6 / 8.f : r.i(8) / 8.f);
    m.bbox({x, 0, z}, {x + w, h, z + d}, 4);
  }
  for (int k = 0; k < 4; k++)
    for (int j = 0; j < 5; j++) {
      m.st = S(j == 4 ? 0xc8301f : j == 3 ? 0xf0ece2 : 0xa8a298, M_STONE, .8f);
      m.cyl({2205, j * 22.f, -360.f + k * 34}, {2205, j * 22.f + 22, -360.f + k * 34}, 5.4f - j * .4f, 5.0f - j * .4f, 14);
    }
  m.st = S(0x8a8478, M_STONE, .9f);
  m.bbox({2180, 0, -400}, {2250, 34, -230}, 4);
  m.st = S(0x24282a, M_METAL, .6f);
  for (float z = 64; z < 130; z += 11) {
    m.bbox({2164, 0, z}, {2164.6f, 21, z + .6f}, 4);
  }
  sign({2163.6f, 6, 60}, {0, 0, 72}, {0, 15, 0}, tTown[29], 1);
  const float BZ = -1040;
  m.st = S(0x7a7464, M_METAL, .6f);
  auto top = [](float x) {
    float d = std::min(fabsf(x - 1990), fabsf(x - 2150));
    return 54 + 40 * expf(-d * .035f);
  };
  for (float x = 1800; x < 2420; x += 10)
    for (float z : {BZ - 12, BZ + 12}) {
      strut(m, {x, 42, z}, {x + 10, 42, z}, 1, 1.6f);
      strut(m, {x, top(x), z}, {x + 10, top(x + 10), z}, 1, 1.4f);
      strut(m, {x, 42, z}, {x + 10, top(x + 10), z}, .5f, .6f);
      strut(m, {x, top(x), z}, {x, 42, z}, .5f, .6f);
    }
  m.st = S(0x55555a, M_ASPHALT, .9f);
  m.bbox({1800, 41, BZ - 12}, {2420, 42, BZ + 12});
  for (float x : {1990.f, 2150.f}) {
    m.st = S(0x9a927e, M_STONE, .9f, 0, .7f);
    m.bbox({x - 5, -9, BZ - 15}, {x + 5, 40, BZ - 7}, 4);
    m.bbox({x - 5, -9, BZ + 7}, {x + 5, 40, BZ + 15}, 4);
    m.st = S(0x7a7464, M_METAL, .6f);
    for (float z : {BZ - 12, BZ + 12}) lathe(m, {x, 94, z}, {0, 1, 0}, {{1.4f, 0}, {.9f, 5}, {.05f, 14}}, 6);
  }
  for (int s = 0; s < 2; s++)
    for (int i = 0; i < 240; i++) {
      float x = r.r(-440, 1860), z = s ? r.r(1250, 2900) : r.r(-2900, -1640), u = 1 - std::min(1.f, fabsf(x - 700) / 1300),
            h = r.r(16, 44) + (r.chance(.18f) ? u * r.r(20, s ? 150 : 60) : 0), w = r.r(26, 60), d = r.r(26, 60);
      m.st = S(rgb(r.chance(.5f) ? 0x8a6a58 : 0xa09684) * r.r(.75f, 1.1f), M_FACADE, .9f, 0, r.i(8) / 8.f);
      m.bbox({x, 0, z}, {x + w, h, z + d}, 4);
    }
  m.st = S(0x55555a, M_ASPHALT, .9f);
  m.bbox({SHORE_W, -9, 1174}, {SHORE_E, -.05f, 3000}, 4);
  m.bbox({SHORE_W, -9, -3000}, {SHORE_E, -.05f, -1420}, 4);
  // north of 60th Street the blocks go on either side of the park
  for (int e = 0; e < 2; e++) m.bbox({e ? 792.f : SHORE_W, -9, -1420}, {e ? SHORE_E : 264.f, -.05f, -1098}, 4);
  static const unsigned hue[] = {0x8a6a58, 0xa09684, 0x7a4a3c, 0xb8a888, 0x94816c, 0x9a5f48};
  for (int i = 0; i + 1 < AV_N; i++)
    for (int k = 0; k < 6; k++) {
      const float x0 = avX(i) + 13, x1 = avX(i + 1) - 13, z1 = -1106.f - k * 76;
      if (x1 > 120 && x0 < 930 && (k < 5 || (x0 > 264 && x1 < 792))) continue;
      m.st = S(0xa8a094, M_SIDEWALK, .95f);
      m.bbox({x0 - 5, -.2f, z1 - 65}, {x1 + 5, .2f, z1 + 5}, 4);
      for (int row = 0; row < 2; row++)
        for (float x = x0; x < x1 - 1;) {
          float w = r.r(15, 38), h = r.r(15, 36) + (r.chance(.16f) ? r.r(16, 60) : 0), za = z1 - row * 32 - 28;
          if (x1 - x - w < 12) w = x1 - x;
          m.st = S(rgb(hue[r.i(6)]) * r.r(.8f, 1.12f), M_FACADE, .9f, 0, r.i(8) / 8.f);
          m.bbox({x, 0, za}, {x + w - .3f, h, za + 28}, 4);
          x += w;
        }
    }
}

// ---- the East River front ----
void Kit::east(int n, bool fine) {
  const float za = stZ(n + 1), zb = stZ(n), xw = avX(A1), xk = xw + 8, xd = EDR_X - EDR_HW, xe = EDR_X + EDR_HW;
  MB m = mb();
  Rng r(n * 53 + 9);
  m.st = S(0x434345, M_ASPHALT, .9f);
  m.quad({xw, 0, zb}, {xk, 0, zb}, {xk, 0, za}, {xw, 0, za});
  m.quad({xd, 0, zb}, {xe, 0, zb}, {xe, 0, za}, {xd, 0, za});
  auto cross_ = [](int s) { return s == 59 || s == 42 || s == 34; };
  float a = za + (cross_(n + 1) ? stHW(n + 1) : 0), b = zb - (cross_(n) ? stHW(n) : 0);
  if (cross_(n + 1)) m.quad({xk, 0, a}, {xd, 0, a}, {xd, 0, za}, {xk, 0, za});
  if (cross_(n)) m.quad({xk, 0, zb}, {xd, 0, zb}, {xd, 0, b}, {xk, 0, b});
  padPoly({{xk, a}, {xd - .02f, a}, {xd - .02f, b}, {xk, b}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
  padPoly({{xe, za}, {SHORE_E, za}, {SHORE_E, zb}, {xe, zb}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
  m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
  m.quad({SHORE_E, RIVERBED, zb}, {SHORE_E, RIVERBED, za}, {SHORE_E, CURB, za}, {SHORE_E, CURB, zb});
  const Finish conc = S(0xb8b0a0, M_STONE, .85f, 0, 1);
  m.st = conc;
  float g0 = za + (cross_(n + 1) ? 16.f : n == 59 ? 24.f : 0), g1 = zb - (cross_(n) ? 16.f : n == 33 ? 24.f : 0);
  m.bbox({EDR_X - .22f, 0, g0}, {EDR_X + .22f, .82f, g1}, 4);
  if (n >= 43 && n <= 47)
    council(n, fine);
  else if (n == 48 || n == 42 || n == 50 || n == 53) {
    lawn(xk + 4, xd - 1, a + 2, b - 2, CURB + .02f);
    for (int i = 0; i < 9; i++) grove(r.r(xk + 6, xd - 3), CURB, r.r(a + 4, b - 4), r.r(6, 10), fall(r), n * 10 + i, fine);
  } else {
    float x0 = xk + 4.6f, x1 = xd - 2, z0 = a + 1, z1 = b - 1, h = 26 + r.f() * r.f() * 90, sp = r.i(8);
    unsigned c = (const unsigned[]){0x8a5a48, 0xc8bca4, 0x9a8c7c, 0x7a4a3c, 0xb8b0a4}[r.i(5)];
    float mid = z0 + (z1 - z0) * r.r(.35f, .65f), h2 = r.r(18, 40);
    for (int k = 0; k < 2; k++) {
      float u = k ? mid + .3f : z0, v = k ? z1 : mid - .3f, H = k ? h2 : h;
      Finish f = S(k ? 0x94705c : c, M_FACADE, .9f, 0, (int)(sp + k * 3) % 8 / 8.f);
      vec3 cr[4] = {{x1, CURB, v}, {x1, CURB, u}, {x0, CURB, u}, {x0, CURB, v}};
      for (int s = 0; s < 4; s++) {
        vec3 p = cr[s], q = cr[(s + 1) % 4], d = norm(q - p);
        float w = len(q - p);
        MB g = facade(p, d, cross(d, vec3{0, 1, 0}));
        g.st = f;
        float U = (n * 4 + k * 2 + s) * 64.f;
        g.quadUV({0, 0, 0}, {w, 0, 0}, {w, H, 0}, {0, H, 0}, {U, 0, U + w, H});
      }
      m.st = S(0x5e5850, M_ROOF, .95f);
      m.quad({x0, CURB + H, v}, {x1, CURB + H, v}, {x1, CURB + H, u}, {x0, CURB + H, u});
      m.st = S(0xc8bfa8, M_STONE, .8f, 0, 1);
      m.bbox({x0 - .15f, CURB + H - .8f, u - .1f}, {x1 + .15f, CURB + H + .9f, v + .1f}, 12);
      m.bbox({x0 - .1f, CURB, u}, {x1 + .1f, CURB + 4.6f, v}, 12);
      if (fine) {
        solidBox({x0, 0, u}, {x1, CURB + H, v}, SF_BRICK);
        for (float z = u + 2; z < v - 3; z += 4.4f) {
          m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
          m.bbox({x0 - .13f, CURB + .6f, z}, {x0 - .1f, CURB + 3.4f, z + 2.8f}, 60);
          m.bbox({x1 + .1f, CURB + .6f, z}, {x1 + .13f, CURB + 3.4f, z + 2.8f}, 60);
        }
        m.st = S(0x2a5a3a, M_CLOTH, .8f);
        m.box({x0 - 1.4f, CURB + 3.1f, (u + v) * .5f}, {1.3f, .1f, 1.5f});
      }
    }
  }
  if (!fine) return;
  solidBox({xk, -.5f, a}, {xd, CURB, b}, SF_CONCRETE);
  solidBox({xe, RIVERBED, za}, {SHORE_E, CURB, zb}, SF_CONCRETE);
  solidBox({EDR_X - .2f, 0, g0}, {EDR_X + .2f, .82f, g1}, SF_CONCRETE, true);
  rail({{EDR_X, .84f, g0}, {EDR_X, .84f, g1}}, SF_CONCRETE, "Drive Divider");
  for (float s : {-1.f, 1.f}) {
    line(EDR_X + s * .55f, g0, EDR_X + s * .55f, g1, .1f, 0xd8a81c);
    line(EDR_X + s * (EDR_HW - .4f), za, EDR_X + s * (EDR_HW - .4f), zb, .1f, 0xe8e4d8);
    for (float z = za + 3; z < zb - 3; z += 12) line(EDR_X + s * 3.7f, z, EDR_X + s * 3.7f, z + 3, .1f, 0xe8e4d8);
  }
  if (cross_(n)) {
    line(xk + 2, zb - .15f, xd - 5, zb - .15f, .1f, 0xd8a81c);
    for (float x = xk + 1.2f; x < xk + 1.3f; x += 1)
      for (float z = zb - 8; z < zb; z += 1.1f) line(x - 1, z, x + 1.4f, z, .5f, 0xe8e4d8);
    prop(PR_SIGNAL, {xd - .8f, 0, zb - stHW(n) - .8f}, PI / 2);
    prop(PR_SIGNAL, {xe + .6f, 0, zb + .1f - stHW(n)}, PI);
  }
  const float x = SHORE_E - .4f, ra = n == 41 ? za + 3.3f : za, rb = n == 42 ? zb - 3.3f : zb;
  {
    MB q = mb();  // the railing leaves a gap at the end of 42nd Street, where somebody built a ramp
    q.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
    for (float y : {.4f, .72f, 1.03f}) strut(q, {x, CURB + y, ra}, {x, CURB + y, rb}, y > 1 ? .1f : .04f, .06f);
    for (float z = ra; z < rb; z += 2.53f) q.box({x, CURB + .5f, z}, {.04f, .5f, .04f}, 12);
  }
  solidBox({x - .05f, 0, ra}, {x + .05f, CURB + 1.06f, rb}, SF_METAL, true);
  rail({{x, CURB + 1.08f, ra}, {x, CURB + 1.08f, rb}}, SF_METAL, "East River Railing");
  ladder({SHORE_E, WATER_Y, za + 38}, 0, CURB - WATER_Y);
  for (float z = za + 8; z < zb - 4; z += 24) {
    prop(PR_LAMP, {xe + .7f, 0, z}, PI);
    prop(PR_BENCH, {SHORE_E - 1.6f, CURB, z + 9}, PI / 2);
    if (fabsf(z - a) > 6) prop(PR_LAMP, {xk + .6f, 0, z + 6}, PI);
    if (r.chance(.6f) && z + 15 > a + 1 && z + 15 < b - 1) prop(PR_TREE_A + r.i(3), {xk + 1.5f, CURB, z + 15});
  }
}

void Kit::council(int n, bool fine) {
  MB m = mb();
  const float X0 = 1862, X1 = 1878;
  if (n == 46 || n == 45) {
    float z0 = n == 46 ? 18.f : 76, z1 = n == 46 ? 76.f : 112, H = 150;
    for (int s = 0; s < 2; s++) {
      MB q = facade({s ? X1 : X0, CURB, s ? z1 : z0}, {0, 0, s ? -1.f : 1.f}, {s ? 1.f : -1.f, 0, 0});
      float w = z1 - z0;
      q.st = S(0x6a9a94, M_CURTAIN, .15f, 0, 0);
      q.quadUV({0, 0, 0}, {w, 0, 0}, {w, H, 0}, {0, H, 0}, {z0 + 300, 0, z0 + 300 + w, H});
      q.st = S(0x8a928e, M_METAL, .5f);
      for (float y : {38.f, 78.f, 118.f}) q.bbox({0, y, 0}, {w, y + 3.4f, .12f}, 16);
    }
    m.st = S(0xe0dccf, M_STONE, .7f, 0, 1);
    if (n == 46)
      m.bbox({X0 - .3f, CURB, z0 - 1}, {X1 + .3f, H + 2, z0});
    else
      m.bbox({X0 - .3f, CURB, z1}, {X1 + .3f, H + 2, z1 + 1});
    m.bbox({X0 - .3f, H, z0}, {X1 + .3f, H + 2, z1});
    if (fine) solidBox({X0 - .3f, 0, z0 - (n == 46 ? 1 : 0)}, {X1 + .3f, H + 2, z1 + (n == 45 ? 1 : 0)}, SF_CONCRETE);
  }
  if (n == 47) {
    m.st = S(0xd8d4c6, M_STONE, .75f, 0, .4f);
    const int N = fine ? 20 : 8;
    patch(m, N, 1, [](float u, float v) {
      float z = lerp(-66, -4, u), h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
      return vec3{1885 - 0 * v, v * h, lerp(-4, -66, u) + 0 * z};
    });
    patch(m, N, 1, [](float u, float v) {
      float h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
      return vec3{1861.5f, v * h, lerp(-66, -4, u)};
    });
    patch(m, N, 1, [](float u, float v) {
      float h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
      return vec3{lerp(1885, 1861.5f, v), h, lerp(-4, -66, u)};
    });
    for (float z : {-66.f, -4.f}) m.quad({1861.5f, CURB, z}, {1885, CURB, z}, {1885, 16, z}, {1861.5f, 16, z});
    m.st = S(0x8fb0a0, M_METAL, .4f, 0, .5f);
    lathe(m, {1873, 11.0f, -38}, {0, 1, 0}, {{9, 0}, {9, 1.2f}, {8, 2.6f}, {5, 4.2f}, {.1f, 5}}, fine ? 28 : 12);
    m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
    m.bbox({1861.4f, CURB + .3f, -58}, {1861.5f, 6, -12}, 60);
    if (fine) solidBox({1861.5f, 0, -66}, {1885, 11, -4}, SF_CONCRETE);
  }
  if (n == 44 || n == 43) lawn(1861, 1886, stZ(n + 1) + 6, stZ(n) - 6, CURB + .02f);
  static const unsigned fc[] = {0xb0202c, 0x1f4a8a, 0xf2c21a, 0x2a7a4a, 0xf0ece2, 0xe8641c, 0x141414, 0x5a9ad0};
  Rng r(n * 3);
  for (float z = stZ(n + 1) + 3; z < stZ(n); z += 5.2f) {
    vec3 p{1858.6f, CURB, z};
    m.st = S(0xd8d8d2, M_METAL, .4f);
    m.cyl(p, p + vec3{0, 9, 0}, .07f, .05f, fine ? 7 : 3, false);
    int a = r.i(8), b = r.i(8), k = r.i(3);
    for (int i = 0; i < 3; i++) {
      m.st = S(fc[i == 1 ? b : k ? a : r.i(8)], M_CLOTH, .8f);
      float u0 = i / 3.f, u1 = (i + 1) / 3.f;
      m.quad(p + vec3{-u0 * 1.9f, 7.6f - u0 * .5f, .12f * sinf(u0 * 6)}, p + vec3{-u1 * 1.9f, 7.6f - u1 * .5f, .12f * sinf(u1 * 6)},
             p + vec3{-u1 * 1.9f, 8.8f - u1 * .3f, .12f * sinf(u1 * 6)}, p + vec3{-u0 * 1.9f, 8.8f - u0 * .3f, .12f * sinf(u0 * 6)});
    }
  }
  if (n == 45 && fine) {
    fountainAt({1868, CURB, 132});
    say(22, {1859.4f, CURB + .5f, 124}, {0, 0, -9}, .8f);
    m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
    m.bbox({1859.4f, CURB, 114.6f}, {1859.9f, CURB + 1.5f, 124.4f}, 4);
    solidBox({1859.4f, 0, 114.6f}, {1859.9f, CURB + 1.5f, 124.4f}, SF_CONCRETE, true);
  }
}

void Kit::fountainAt(vec3 c) {
  MB m = mb();
  m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
  lathe(m, c, {0, 1, 0}, {{5, 0}, {5, .5f}, {5, .5f}, {4.6f, .5f}, {4.6f, .5f}, {4.6f, .1f}}, 32);
  m.st = S(0x3a7a8a, M_WATER, .06f);
  m.cyl(c, c + vec3{0, .34f, 0}, 4.6f, 4.6f, 32);
  m.st = S(0x5a7a6a, M_METAL, .4f, 0, .6f);
  lathe(m, c, {0, 1, 0}, {{.9f, .3f}, {.3f, 1.2f}, {1.4f, 2.2f}, {1.3f, 2.3f}, {.1f, 2.1f}}, 18);
  solid(SOL_CYL, c, {5, 0, 5}, 0, c.y - .2f, c.y + .5f, c.y + .5f, SF_CONCRETE);
  std::vector<vec3> p;
  for (int i = 0; i < 28; i++) {
    float a = TAU * i / 28;
    p.push_back({c.x + cosf(a) * 5, c.y + .52f, c.z + sinf(a) * 5});
  }
  rail(p, SF_CONCRETE, "Council Fountain", true);
}

// ---- printed matter: two atlas pages ----
void Kit::highway(Paint &p, unsigned bg, std::vector<std::pair<const char *, float>> lines, const char *foot) {
  p.all(bg);
  p.frame(0xf4f4ee, 9, 5);
  float sum = 0;
  for (auto &l : lines) sum += l.second * 1.18f;
  float y0 = foot ? 52 : 8, y = y0 + (p.h - y0 - 8 + sum) * .5f;
  for (auto &l : lines) {
    y -= l.second * 1.18f;
    p.text(l.first, F_HELV, l.second, p.w * .5f, y + l.second * .56f, 0xf4f4ee, p.w - 50);
  }
  if (foot) {
    p.fill(0xf2c21a, 14, 14, p.w - 28, 44);
    p.text(foot, F_HELV, 34, p.w * .5f, 36, 0x141414, p.w - 60);
  }
}

void Kit::arrow(Paint &p, unsigned c, float x, float y, float s, float a) {
  auto R_ = [&](float u, float v) { return vec2{x + (u * cosf(a) - v * sinf(a)) * s, y + (u * sinf(a) + v * cosf(a)) * s}; };
  p.poly(c, {R_(-1, -.16f), R_(.25f, -.16f), R_(.25f, .16f), R_(-1, .16f)});
  p.poly(c, {R_(.1f, -.55f), R_(1, 0), R_(.1f, .55f)});
}

void Kit::paintJersey() {
  tStop = gAtlas.add(200, 200, [](Paint &p) {
    std::vector<vec2> o;
    for (int i = 0; i < 8; i++) {
      float a = TAU * (i + .5f) / 8;
      o.push_back({100 + cosf(a) * 98, 100 + sinf(a) * 98});
    }
    p.poly(0xffffff, o);
    for (auto &q : o) q = {100 + (q.x - 100) * .93f, 100 + (q.y - 100) * .93f};
    p.poly(0xb3141b, o);
    p.text("STOP", F_COND, 76, 100, 100, 0xffffff, 160);
  });
  Atlas &A = gAtlas;
  auto G = [&](int i, std::vector<std::pair<const char *, float>> l, const char *foot = nullptr, unsigned bg = 0x0c5a3a) {
    tGreen[i] = A.add(500, 180, [&](Paint &p) { highway(p, bg, l, foot); });
  };
  G(0, {{"HUDSON BRIDGE", 56}, {"New Jersey", 48}}, "ALL LANES");
  G(1, {{"10 Avenue", 56}, {"W 57 St  Midtown", 48}}, "SIGNAL AHEAD");
  G(2, {{"Palisade Heights", 54}, {"Jersey Turnpike", 50}}, "TOLL AHEAD");
  tGreen[3] = A.add(500, 180, [](Paint &p) {
    highway(p, 0x0c5a3a, {{"West Side Hwy", 54}, {"12 Avenue", 48}}, "EXIT 1    RIGHT LANE");
    arrow(p, 0xf4f4ee, 448, 100, 30, -PI / 4);
  });
  G(4, {{"TOLL PLAZA  1/2 MILE", 44}, {"Cars $6   Trucks $6 per axle", 34}}, "QUIKTAG  ALL LANES");
  G(5, {{"Manhattan", 60}, {"W 57 St   West Side Hwy", 38}});
  G(6, {{"Boulevard East", 52}, {"Palisade Av   Bergenline Av", 38}}, "TOLLS");
  G(7, {{"HUDSON BRIDGE", 52}, {"New York City", 48}}, "SPEED LIMIT 45");
  tGreen[8] = A.add(500, 214, [](Paint &p) { highway(p, 0x0c5a3a, {{"HUDSON BRIDGE", 54}, {"New Jersey", 50}}, "TOLL BRIDGE"); });
  tLine[0] = A.add(300, 102, [](Paint &p) {
    p.all(0x1f3f7a);
    p.frame(0xf4f4ee, 5, 3);
    p.text("WELCOME TO", F_HELV, 24, 150, 78, 0xf4f4ee);
    p.text("NEW JERSEY", F_ROCK, 42, 150, 38, 0xf7d95a, 280);
  });
  tLine[1] = A.add(300, 102, [](Paint &p) {
    p.all(0x1f3f7a);
    p.frame(0xf4f4ee, 5, 3);
    p.text("WELCOME TO", F_HELV, 24, 150, 78, 0xf4f4ee);
    p.text("NEW YORK", F_ROCK, 42, 150, 38, 0xf7d95a, 280);
  });
  tLine[2] = A.add(900, 156, [](Paint &p) {
    p.text("HUDSON RIVER BRIDGE", F_COPPER, 74, 450, 108, 0x6e6452, 860);
    p.text("A.D.  MCMXXXI", F_COPPER, 44, 450, 34, 0x6e6452);
  });
  // plain lettering: text, face, ground, letters, and a second line
  struct T {
    int k;
    const char *s;
    const char *font;
    unsigned bg, fg;
    int w, h;
    const char *sub;
  };
  static const T say[] = {{1, "USS VIGILANCE", F_ROCK, 0x1f2f55, 0xf4f0e4, 500, 104, "SEA AIR AND SPACE MUSEUM"},
                          {2, "11", F_HELV, 0, 0xf0ece2, 200, 200, nullptr},
                          {3, "NO STEP", F_HELV, 0xb01c1c, 0xffffff, 120, 30, nullptr},
                          {4, "577", F_HELV, 0, 0xe8e4d8, 220, 76, nullptr},
                          {5, "AEROLINEA ATLANTICA", F_FUTURA, 0, 0x1f3f7a, 620, 44, nullptr},
                          {6, "MERIDIAN STAR", F_COPPER, 0, 0xf4f0e4, 520, 56, nullptr},
                          {7, "PASSENGER SHIP TERMINAL", F_HELV, 0x2f5f86, 0xf4f4ee, 800, 54, nullptr},
                          {8, "HUDSON TEES", F_IMPACT, 0x16402c, 0xf7e27a, 800, 62, nullptr},
                          {9, "MIDTOWN HELIPORT", F_HELV, 0x1f3f7a, 0xffffff, 540, 46, nullptr},
                          {10, "W 60 ST YARDS", F_ROCK, 0, 0xc8b8a0, 420, 64, nullptr},
                          {11, "MARINE TRANSFER STATION", F_COND, 0x3c5a4a, 0xe8e4d8, 560, 54, nullptr},
                          {12, "PIER 94  EXPO HALL", F_FUTURA, 0x2a2a30, 0xffffff, 700, 44, nullptr},
                          {13, "MARINE COMPANY 4", F_ROCK, 0x8a1c1c, 0xf7d95a, 440, 44, nullptr},
                          {14, "FIRE BOAT", F_HELV, 0, 0xffffff, 400, 46, nullptr},
                          {15, "USS VIGILANCE", F_HELV, 0x1f2f55, 0xf4f0e4, 420, 92, "ADULTS $14  KIDS $7  VETS FREE"},
                          {16, "HARBOR RING CRUISES", F_FUTURA, 0x2a7a4a, 0xffffff, 560, 64, nullptr},
                          {17, "THE RUSTY ANCHOR", F_BRUSH, 0x20303a, 0xffd060, 480, 46, nullptr},
                          {18, "TRANS-HUDSON FERRY", F_HELV, 0x1f3f8a, 0xffffff, 640, 46, nullptr},
                          {19, "TRANS-HUDSON", F_HELV, 0, 0x1f3f8a, 480, 54, nullptr},
                          {20, "TOW POUND  CASH ONLY", F_COND, 0xf2c21a, 0x141414, 560, 36, nullptr},
                          {22, "WORLD COUNCIL", F_COPPER, 0, 0x5a5444, 480, 48, nullptr},
                          {21, "ELEVENTH AV COLD STORAGE", F_ROCK, 0, 0xe8dcc0, 700, 42, nullptr},
                          {32, "KESTREL LINE", F_HELV, 0, 0xf4f4ee, 300, 60, nullptr},
                          {33, "OROSUN", F_IMPACT, 0, 0xf7e27a, 300, 60, nullptr},
                          {34, "NORDHAV", F_HELV, 0, 0xffffff, 300, 60, nullptr},
                          {35, "BLUE CAPE", F_FUTURA, 0, 0xd8ecff, 300, 60, nullptr},
                          {36, "TRANSPAC 7", F_COND, 0, 0xf4f4ee, 300, 60, nullptr},
                          {37, "MARISOL", F_BRUSH, 0, 0xffffff, 300, 60, nullptr}};
  for (auto &t : say)
    tSay[t.k] = A.add(t.w, t.h, [&](Paint &p) {
      if (t.bg) p.all(t.bg);
      float y = t.sub ? t.h * .62f : t.h * .5f, z = t.sub ? t.h * .5f : t.h * .78f;
      p.text(t.s, t.font, z, t.w * .5f, y, t.fg, t.w * .92f);
      if (t.sub) p.text(t.sub, F_HELV, t.h * .2f, t.w * .5f, t.h * .2f, t.fg, t.w * .9f);
    });
  G(9, {{"JERSEY TURNPIKE", 48}, {"Pay Toll Ahead   West  South", 34}}, "TRUCKS KEEP RIGHT");
  // the town's shop fronts and signs: name, second line, face, ground, letters, trim, script size
  struct B {
    int k;
    const char *s, *sub, *font;
    unsigned bg, fg, trim;
    int w, h;
  };
  static const B town[] = {{0, "PALCO", nullptr, F_IMPACT, 0xf0ece2, 0xd8301f, 0x1f4a8a, 300, 30},
                           {1, "PALCO MART", nullptr, F_HELV, 0xd8301f, 0xffffff, 0xffffff, 440, 30},
                           {4, "THE CHROMIUM DINER", "OPEN 24 HOURS", F_BRUSH, 0, 0xff4060, 0, 640, 80},
                           {5, "SUDZ  CAR WASH", nullptr, F_IMPACT, 0x1f5fb0, 0xffffff, 0xf2c21a, 480, 86},
                           {8, "FOODARAMA", nullptr, F_ROCK, 0xb01c1c, 0xffffff, 0xf2c21a, 380, 60},
                           {9, "HUDSON CARPETS", nullptr, F_COND, 0xf2c21a, 0x141414, 0x141414, 380, 60},
                           {10, "TV BARN", nullptr, F_IMPACT, 0x141414, 0xf2c21a, 0xd8301f, 380, 60},
                           {11, "SOL Y MAR BAKERY", nullptr, F_BRUSH, 0x2a7a8a, 0xffffff, 0xf7e27a, 380, 60},
                           {12, "DISCOUNT LIQUORS", nullptr, F_HELV, 0x1f5a34, 0xffffff, 0xffffff, 380, 60},
                           {13, "NAIL PALACE", nullptr, F_COPPER, 0xd86a9a, 0xffffff, 0xffffff, 380, 60},
                           {14, "MARINO'S PIZZA", nullptr, F_ROCK, 0xf0ece2, 0xb01c1c, 0x1f5a34, 380, 60},
                           {16, "ST. BRENDAN", "SUNDAY  8  10  NOON", F_COPPER, 0x2a2a30, 0xf0ece2, 0xc8b070, 260, 130},
                           {18, "PALISADE HEIGHTS ENGINE CO. 3", nullptr, F_ROCK, 0, 0x5a1c14, 0, 700, 40},
                           {19, "TRI-COUNTY COLLISION", "FREE ESTIMATES  24 HR TOWING", F_COND, 0x2a4a86, 0xffffff, 0xf2c21a, 760, 40},
                           {20, "HONEST GUS", "NO CREDIT?  NO PROBLEM!", F_IMPACT, 0xf2c21a, 0xb01c1c, 0x1f3f9a, 560, 82},
                           {21, "MIDTOWN VIEW", "PALISADE HEIGHTS PARKS DEPT", F_FUTURA, 0x3a4a3a, 0xf0ece2, 0xc8b070, 280, 140},
                           {23, "GARDEN STATE EXPORT", "CARS BOUGHT  NO QUESTIONS", F_COND, 0x24303a, 0xf2c21a, 0xf2c21a, 340, 56},
                           {24, "WEEHAWK TERMINAL WAREHOUSE", nullptr, F_ROCK, 0, 0xf0e4c8, 0, 1000, 46},
                           {25, "CLIFFSIDE MARINA", "BAIT  FUEL  SLIPS", F_BRUSH, 0x1f3f5a, 0xffffff, 0xf2c21a, 380, 40},
                           {30, "EAT", "BREAKFAST ALL DAY   PIE ALL NIGHT", F_IMPACT, 0x1f6a72, 0xfff2d8, 0xffd060, 420, 120},
                           {28, "HARGROVE OIL", nullptr, F_HELV, 0, 0x1f4a8a, 0, 400, 100}};
  for (auto &t : town)
    tTown[t.k] = A.add(t.w, t.h, [&](Paint &p) {
      if (t.bg) {
        p.all(t.bg);
        if (t.h > 50) p.frame(t.trim, 5, 3);
      }
      p.text(t.s, t.font, t.sub ? t.h * .50f : t.h * .70f, t.w * .5f, t.sub ? t.h * .62f : t.h * .5f, t.fg, t.w * .9f);
      if (t.sub) p.text(t.sub, F_HELV, t.h * .20f, t.w * .5f, t.h * .21f, t.bg ? t.trim : t.fg, t.w * .88f);
    });
  tTown[2] = A.add(180, 135, [](Paint &p) {
    p.all(0xf0ece2);
    p.fill(0xd8301f, 0, 88, 180, 47);
    p.text("PALCO", F_IMPACT, 40, 90, 111, 0xffffff);
    p.text("REG  1.39", F_HELV, 28, 90, 64, 0x141414, 164);
    p.text("SUP  1.57", F_HELV, 28, 90, 26, 0x141414, 164);
  });
  tTown[3] = A.add(320, 240, [](Paint &p) {
    p.all(0x2f7a86);
    p.frame(0xf7e27a, 8, 6);
    star(p, 0xf7e27a, 262, 190, 34, 5);
    p.text("SKYVIEW", F_BRUSH, 78, 150, 170, 0xffffff, 280);
    p.text("MOTOR LODGE", F_HELV, 30, 160, 108, 0xffffff, 280);
    p.fill(0xd8301f, 24, 26, 272, 48);
    p.text("POOL  CABLE  VACANCY", F_COND, 32, 160, 50, 0xffffff, 256);
  });
  tTown[17] = A.add(1000, 230, [](Paint &p) {
    p.text("PALISADE", F_ROCK, 108, 500, 166, 0x1f3f6a, 960);
    p.text("HEIGHTS", F_ROCK, 108, 500, 56, 0x1f3f6a, 960);
  });
  tTown[22] = A.add(280, 326, [](Paint &p) {
    p.all(0xf0ece2);
    p.fill(0x8a4a38, 0, 250, 280, 76);
    p.text("HEIGHTS PLAZA", F_ROCK, 36, 140, 288, 0xffffff, 260);
    static const char *s[] = {"FOODARAMA", "HUDSON CARPETS", "TV BARN", "SOL Y MAR", "LIQUORS"};
    static const unsigned c[] = {0xb01c1c, 0x141414, 0x1f3f9a, 0x2a7a8a, 0x1f5a34};
    for (int i = 0; i < 5; i++) {
      p.fill(c[i], 12, 204 - i * 48.f, 256, 40);
      p.text(s[i], F_HELV, 26, 140, 224 - i * 48.f, 0xffffff, 240);
    }
  });
  tTown[26] = A.add(1000, 142, [](Paint &p) { p.text("MONTALVO COFFEE", F_ROCK, 112, 500, 74, 0xff3a28, 980); });
  tTown[27] = A.add(260, 260, [](Paint &p) {
    p.poly(0xff3a28, {{40, 130}, {60, 34}, {160, 34}, {180, 130}});
    p.fill(0xff3a28, 20, 16, 180, 12);
    for (int i = 0; i < 20; i++) {
      float a = -1.4f + 2.8f * i / 19;
      p.disc(0xff3a28, 180 + cosf(a) * 32, 88 + sinf(a) * 30, 8);
    }
    for (int k = 0; k < 3; k++)
      for (int i = 0; i < 40; i++) {
        float v = i / 39.f;
        p.disc(0xffe0b0, 70 + k * 40 + sinf(v * 7 + k) * 10, 148 + v * 92, 5.5f - v * 2);
      }
  });
  tTown[29] = A.add(1000, 208, [](Paint &p) { p.text("Sparkle Cola", F_BRUSH, 190, 500, 108, 0xff2a2a, 980); });
  tRoad[0] = A.add(140, 140, [](Paint &p) {
    p.poly(0x141414, {{70, 2}, {138, 70}, {70, 138}, {2, 70}});
    p.poly(0xf2c21a, {{70, 8}, {132, 70}, {70, 132}, {8, 70}});
    for (int i = 0; i < 24; i++) {
      float t = i / 23.f;
      p.disc(0x141414, 70 + sinf(t * TAU) * 16, 34 + t * 66, 5);
    }
    arrow(p, 0x141414, 70, 104, 14, PI / 2);
  });
  tRoad[1] = A.add(700, 88, [](Paint &p) {
    p.all(0xf2c21a);
    p.frame(0x141414, 6, 4);
    p.text("PALISADE MX  QUARRY RACEWAY", F_IMPACT, 50, 350, 44, 0x141414, 650);
  });
  tRoad[2] = A.add(900, 56, [](Paint &p) {
    p.all(0x14402c);
    p.text("HUDSON BRIDGE    TOLL PLAZA", F_HELV, 40, 450, 28, 0xf4f4ee, 860);
  });
  tRoad[3] = A.add(260, 80, [](Paint &p) {
    p.all(0x0c0c0e);
    p.text("CASH  $6.00", F_COND, 50, 130, 40, 0xffb030, 240);
  });
  tRoad[4] = A.add(260, 80, [](Paint &p) {
    p.all(0x5a2a8a);
    p.text("QUIKTAG", F_HELV, 46, 130, 40, 0xffffff, 230);
  });
  tStars = A.add(270, 500, [](Paint &p) {
    for (int i = 0; i < 13; i++) p.fill(i & 1 ? 0xf0ece2 : 0xb0202c, i * 270.f / 13, 0, 270 / 13.f + .5f, 500);
    float cw = 270 * 7 / 13.f, ch = 200;
    p.fill(0x26356a, 0, 500 - ch, cw, ch);
    for (int r = 0; r < 11; r++)
      for (int c = 0; c < 9; c++)
        if (!((r + c) & 1)) star(p, 0xf0ece2, (c + 1) * cw / 10, 500 - ch + (r + 1) * ch / 12, 6.4f, 5, .42f, 0);
  });
}

void Kit::waterFar() {
  MB m = mb();
  m.st = S(0x2a4a50, M_RIVER, .05f, 0, .3f);
  for (float x = -3400; x < 3400; x += 200)
    if (x < SHORE_W || x + 200 > SHORE_E)
      for (float z = -3000; z < 3000; z += 200) m.quad({x, WATER_Y, z + 200}, {x + 200, WATER_Y, z + 200}, {x + 200, WATER_Y, z}, {x, WATER_Y, z});
  horizon();
}
