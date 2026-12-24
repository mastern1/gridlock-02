// Kit::East: Meridian Center, the cathedral and the museum.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

#include "core/math.h"
#include "map/map.h"
#include "render/mesh.h"
#include "world/kit.h"
#include "world/world_types.h"

// ---- Meridian Center: three blocks of limestone slabs round a sunken rink ----
void Kit::East::rock(const Block &b) {
  street(b);
  if (b.n == 49)
    rink();
  else if (b.n == 50)
    musicHall();
  else
    studios();
}

void Kit::East::rink() {
  const float T = C + 12 * .17f, Z0 = -216.5f, Z1 = -163.5f, zc = -190;
  Finish f = face(0xc2b69e, 3), st = lime(), pav = S(0xa8a296, M_STONE, .6f, 0, .9f), red = S(0x6a3a34, M_STONE, .35f, 0, 1);
  // the slab: 259 m of ribbed limestone stepping back at its east end
  Poly base = rc(632, 716, -213, -167);
  const float g = C + 6.8f;
  lobby(base[3], base[0], C, 6.8f, bronze(), 1);
  for (float z : {-166.97f, -213.03f}) {
    vec2 a{632, z}, b{637.7f, z};
    if (z > -190)
      wall(a, b, C, g, st);
    else
      wall(b, a, C, g, st);
  }
  shopRow({637.7f, -167}, {700, -167}, C, 6.8f, 0xb8ac94, 41);
  shopRow({700, -213}, {637.7f, -213}, C, 6.8f, 0xb8ac94, 57);
  wall({700, -167}, base[1], C, g, st);
  wall(base[2], {700, -213}, C, g, st);
  solidP(base, 0, g);
  wall(base[1], base[2], C, g, st);
  tower({{base, 42}, {rc(636, 713, -208, -172), 118}, {rc(640, 709, -205, -175), 190}, {rc(640, 703, -204.6f, -175.4f), 225}, {rc(640, 696, -204, -176), 259}},
        g, f, st, 11, 6.4f, .9f, .45f, 6.8f);
  plant(645, 690, -200, -180, 259, 5);
  for (float s : {-1.f, 1.f}) {
    MB w = s > 0 ? fr({652, -176}, {684, -176}, 249) : fr({684, -204}, {652, -204}, 249);
    decal(w, {0, 0, .9f}, {32, 0, 0}, {0, 8.5f, 0}, tMerid, .35f);
  }
  {  // east front over the plaza: three tall bays, a gilded relief, bronze doors
    MB w = fr({716, -167}, {716, -213}, T);
    w.st = st;
    for (int i = 0; i < 4; i++) w.bbox({14.6f + i * 5.6f - .8f, 0, 0}, {14.6f + i * 5.6f + .8f, 13, 1.1f}, 16);
    w.bbox({12, 11.4f, 0}, {34, 13.4f, 1.4f}, 16);
    for (int i = 0; i < 3; i++) {
      float x = 15.4f + i * 5.6f;
      decal(w, {x, 0, .05f}, {4, 0, 0}, {0, 5, 0}, tEntry);
      decal(w, {x, 5.4f, .12f}, {4, 0, 0}, {0, 5.4f, 0}, tRelief, .02f);
    }
    if (nr) {
      w.st = bronze();
      for (int i = 0; i < 3; i++) w.bbox({15.4f + i * 5.6f, 5, 0}, {19.4f + i * 5.6f, 5.4f, .3f}, 16);
    }
    decal(w, {15, 11.75f, 1.42f}, {16, 0, 0}, {0, 1.2f, 0}, tPlaque, .02f);
  }
  // the upper terrace, a ring of stone round the court
  for (auto &q : {vec4{716, 726, -212.6f, -167.4f}, vec4{746, 753, -212.6f, -167.4f}, vec4{726, 746, -212.6f, -208}, vec4{726, 746, -172, -167.4f}}) {
    paving(q.x, q.y, q.z, q.w, T, pav);
    if (nr) k.solidBox({q.x, 0, q.z}, {q.y, T, q.w}, SF_CONCRETE);
  }
  walls({{726, -208}, {746, -208}, {746, -172}, {726, -172}}, C, T, red);
  for (float z : {-212.6f, -167.4f})
    for (auto &q : {vec2{716, 718}, vec2{752, 753}}) box({q.x, C, z - .1f}, {q.y, T, z + .1f}, st, -1, false, 4);
  stairs({735, C, Z1}, -PI / 2, 34, 12, .17f, .325f, S(0xb4ac9c, M_STONE, .7f, 0, 1), 1, 3);
  stairs({735, C, Z0}, PI / 2, 34, 12, .17f, .325f, S(0xb4ac9c, M_STONE, .7f, 0, 1), 1, 3);
  stairs({742.4f, C, -181}, 0, 5, 12, .17f, .30f, granite(0x8a5a50), 1, 1);
  slope({739.5f, C, -199}, 0, 6.5f, 5, T - C, S(0x9a948a, M_STONE, .7f, 0, 1));
  if (nr) {
    for (float z : {-201.6f, -196.4f}) k.pipeRail({746.2f, T + .62f, z}, {739.6f, C + .62f, z}, .032f, steel(), "Rink Rail", 1.6f);
  }
  // low walls along the edge: seats for tourists, ledges for everyone else
  for (float z : {-207.9f, -172.1f}) ledge({727, T, z - .28f}, {745, T + .42f, z + .28f}, "Rink Ledge", 0x7a4a42);
  ledge({725.4f, T, -206}, {726, T + .42f, -199}, "Rink Ledge", 0x7a4a42);
  ledge({725.4f, T, -181}, {726, T + .42f, -174}, "Rink Ledge", 0x7a4a42);
  ledge({746, T, -195.8f}, {746.6f, T + .42f, -192}, "Rink Ledge", 0x7a4a42);
  {
    MB q = k.mb();
    decal(q, {741.6f, C + .02f, -174}, {0, 0, -32}, {-13.2f, 0, 0}, tRink);
    m.st = S(0xe8e8e4, M_PLAIN, .4f);
    m.quad({726.1f, C + .008f, -172.1f}, {742.2f, C + .008f, -172.1f}, {742.2f, C + .008f, -207.9f}, {726.1f, C + .008f, -207.9f});
  }
  // the golden fire-bringer on his rock over the water
  pool({726.4f, C, -197.5f}, {730, C + .42f, -182.5f}, "Fountain Ledge", 0x6a3a34);
  box({724.6f, C, -198}, {726.2f, T + 1.5f, -182}, red, SF_CONCRETE);
  {
    MB w = fr({726.2f, -182.4f}, {726.2f, -197.6f}, T - .3f);
    decal(w, {.8f, 0, .02f}, {13.6f, 0, 0}, {0, 1.3f, 0}, tPlaque);
  }
  for (int i = 0; i < 4; i++)
    box({726.6f + i * .15f, C, -192.6f + i * .55f}, {729.4f - i * .2f, C + .7f + i * .38f, -187.4f - i * .55f}, granite(0x7a746c), i == 3 ? SF_CONCRETE : -1);
  {
    vec3 p{728, C + .55f, -190};
    const float s = 2.5f;
    figure(p, PI / 2, s, gold(),
           {{-.05f, .98f, 0},
            {.36f, 1.20f, .02f},
            {.62f, 1.44f, .02f},
            {.92f, 1.02f, -.42f},
            {.62f, 1.05f, -.38f},
            {.70f, 1.98f, .30f},
            {.45f, 1.62f, .40f},
            {-.20f, .66f, -.18f},
            {-.62f, .70f, -.20f},
            {.18f, .62f, .16f},
            {-.16f, .42f, .16f}});
    m.st = gold();
    hoop(p + vec3{0, 1.25f * s, 0}, {0, 0, 1}, {0, 1, 0}, 1.28f * s, .06f * s, 40);
    m.ball(p + vec3{-.30f * s, 2.06f * s, .70f * s}, {.12f * s, .2f * s, .12f * s}, 8, 6);
    if (nr) k.emit.push_back({4, {728, C + .5f, -195.4f}}), k.emit.push_back({4, {728, C + .5f, -184.6f}});
  }
  for (int i = 0; i < 7; i++)
    for (float z : {-208.9f, -171.1f}) flag({727.6f + i * 2.8f, T, z}, 7.4f, tFlags[(i * 2 + (z > -190)) % 12], .5f);
  for (int i = 0; i < 6; i++) flag({747.4f, T, -205.5f + i * 6.2f + (i > 2 ? 3.4f : 0)}, 7.4f, tFlags[(i + 5) % 12], .5f);
  for (int i = 0; i < 3; i++) umbrella({744.6f, C, -193 + i * 3.2f}, i & 1 ? 0xf2c21a : 0xd8301f, 1.25f);
  for (int i = 0; i < 5; i++) umbrella({720.5f, T, -207 + i * 2.7f + (i > 1 ? 24 : 0)}, 0x2f6a4a, 1.25f);
  // the garden walk climbs from Fifth Avenue between two low houses, with stepped beds and pools down the middle
  slope({779, C, zc}, PI, 26, 14, T - C, pav, SF_CONCRETE, false);
  for (int i = 0; i < 6; i++) {
    float x1 = 777.2f - i * 4.1f, x0 = x1 - 3.5f, y = C + (779 - x0) / 26 * (T - C) + .38f;
    vec3 lo{x0, C, zc - 1.7f}, hi{x1, y, zc + 1.7f};
    if (i % 2)
      pool(lo, hi, "Garden Ledge", 0x8a857c);
    else
      bed(lo, hi, "Garden Ledge", 70 + i, .8f, .4f);
  }
  if (nr) {
    k.wire({{753.2f, T + 7, zc - 7}, {753.2f, T + 6.4f, zc}, {753.2f, T + 7, zc + 7}}, .01f);
    k.kicker(749.6f, -186, PI, 2.6f, 1.8f, 1.0f, T);
  }
  for (float s : {-1.f, 1.f}) {
    float z0 = s < 0 ? Z0 : zc + 7, z1 = s < 0 ? zc - 7 : Z1;
    Poly p = rc(753, 779, z0, z1);
    Finish w1 = face(0xc6baa2, 1);
    shopRow(p[1], p[2], C, 5.1f, 0xb8ac94, 23 + (int)s, s < 0 ? 2 : 1);
    if (s < 0)
      shopRow(p[2], p[3], C, 5.1f, 0xb8ac94, 61, 1);
    else
      shopRow(p[0], p[1], C, 5.1f, 0xb8ac94, 67, 2);
    wall(s < 0 ? p[0] : p[2], s < 0 ? p[1] : p[3], C, C + 5.1f, st);
    wall(p[3], p[0], C, C + 5.1f, st);
    solidP(p, 0, C + 5.1f);
    tower({{p, C + 5.1f + 17}, {rc(757, 775, z0 + 3, z1 - 3), C + 5.1f + 23.8f}}, C + 5.1f, w1, st, 31 + (int)s * 3, 0, 0, 0, 6.8f);
    cornice(p, C + 21, 1.3f, .5f, st);
    for (float z : {z0 + 1.2f, z1 - 1.8f}) box({754, C + 22.1f, z}, {778, C + 23.4f, z + .7f}, S(0x4a6a2c, M_LEAF, .9f, 0, 1), -1, false, 4);
    if (nr)
      for (int i = 0; i < 4; i++) shrub({755.4f + i * 7, C + 22.1f, (z0 + z1) * .5f + s * 7.6f}, 3.2f, 0x5a7a30, i);
    MB w = fr(p[1], p[2], C);
    float rc_ = len(p[2] - p[1]) * .5f;
    w.st = st;
    w.bbox({rc_ - 2.8f, 5.2f, 0}, {rc_ + 2.8f, 12, .28f}, 16);
    decal(w, {rc_ - 2.2f, 6, .3f}, {4.4f, 0, 0}, {0, 5.4f, 0}, tRelief);
    if (nr) {
      MB q = s < 0 ? fr(p[0], p[1], C) : fr(p[2], p[3], C);
      for (int i = 0; i < 4; i++) {
        float x = 1.6f + i * 6.2f, wx = s < 0 ? 753 + x + 2 : 779 - x - 2, y = (779 - wx) / 26 * (T - C) + 1.0f;
        q.st = S(0xffffff, M_SHOPWIN, .1f);
        q.quadUV({x, y, .06f}, {x + 4, y, .06f}, {x + 4, y + 2.1f, .06f}, {x, y + 2.1f, .06f},
                 {25.2f * (9 + i % 2 * 4) + 2, .5f, 25.2f * (9 + i % 2 * 4) + 6, 2.6f});
        q.st = bronze();
        q.bbox({x - .1f, y - .12f, 0}, {x + 4.1f, y, .22f}, 16);
        q.bbox({x - .1f, y + 2.1f, 0}, {x + 4.1f, y + 2.25f, .22f}, 16);
        for (float e : {x - .1f, x + 4}) q.bbox({e, y, 0}, {e + .1f, y + 2.1f, .18f}, 16);
      }
    }
  }
}

void Kit::East::shrub(vec3 p, float h, unsigned c, int seed, int n) {
  if (!nr) {
    m.crown(p + vec3{0, h * .62f, 0}, {h * .38f, h * .40f, h * .38f}, rgb(c), seed);
    return;
  }
  Rng r(seed + 700);
  m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
  m.cyl(p, p + vec3{0, h * .5f, 0}, .07f, .05f, 6, false);
  leaves(p + vec3{0, h * .62f, 0}, {h * .36f, h * .38f, h * .36f}, n, h * .11f, c, r);
}

void Kit::East::leaves(vec3 c, vec3 h, int n, float s0, unsigned col, Rng &r) {
  vec3 lc = rgb(col);
  for (int i = 0; i < n; i++) {
    vec3 d = r.dir(), t = c + d * h * r.r(.72f, 1), nn = norm(d + r.dir() * .7f), u = norm(cross(nn, r.dir())), w = cross(nn, u),
         ln = norm(d * 1.3f + nn * .4f);
    float s = s0 * r.r(.75f, 1.25f), q = r.r(.70f, 1.14f) * (.86f + .16f * d.y);
    m.st = S(vec3{lc.x * q, lc.y * q * r.r(.9f, 1.1f), lc.z * q}, M_LEAF, .8f);
    vec2 o{(float)r.i(9), (float)r.i(9)};
    uint32_t a = 0;
    for (int k = 0; k < 5; k++) {
      float x = cosf(TAU * k / 5) * 1.2f, y = sinf(TAU * k / 5) * 1.2f;
      uint32_t v = m.vert(t + u * (s * x) + w * (s * y), ln, {o.x + .5f + x * .41f, o.y + .5f + y * .41f});
      if (!k) a = v;
    }
    for (uint32_t k = 1; k < 4; k++) m.tri(a, a + k, a + k + 1);
  }
}

void Kit::East::musicHall() {
  const float Z0 = -292.5f, Z1 = -239.5f;
  Finish st = S(0xb6ac98, M_STONE, .8f, 0, .9f), f = face(0xc2b69e, 3), t = lime();
  Poly h = rc(629, 690, Z0, Z1);
  solidP(h, 0, 36);
  walls(h, C + 5.1f, 36, st);
  wall({690, Z1}, {690, Z0}, C, C + 5.1f, st);
  lid(h, 36, roofing());
  cornice(h, 34.4f, 1.8f, .6f, t);
  shopRow({690, Z0}, {629, Z0}, C, 5.1f, 0xb0a690, 87, 2);
  lobby({629, -264}, {629, Z1}, C, 5.1f, S(0xc8a050, M_METAL, .3f, 0, .8f), 2, false);
  shopRow({629, Z0}, {629, -264}, C, 5.1f, 0xb0a690, 81, 1);
  {
    MB w = fr({629, Z1}, {690, Z1}, C);
    w.st = S(0x2a2624, M_STONE, .4f, 0, 1);
    w.quad({0, 0, 0}, {61, 0, 0}, {61, 5.1f, 0}, {0, 5.1f, 0});
    for (int i = 0; i < 8; i++) {
      float x = 2 + i * 7.4f;
      if (i % 2) {
        decal(w, {x, 0, .06f}, {3.2f, 0, 0}, {0, 4.4f, 0}, tEntry);
      } else {
        decal(w, {x, 1.2f, .06f}, {5.6f, 0, 0}, {0, 1.6f, 0}, tBill, .05f);
        decal(w, {x, 3, .06f}, {5.6f, 0, 0}, {0, .6f, 0}, tMarq, .1f);
      }
    }
    w = fr({629, Z1}, {690, Z1}, 0);
    for (int i = 0; i < 3; i++) {
      float x = 21 + i * 13.f;
      for (int j = 0; j < (nr ? 3 : 1); j++) {
        static const unsigned c[] = {0x8a6a3a, 0x4a6a78, 0xc89a48};
        w.st = S(c[(i + j) % 3], M_METAL, .4f, 0, .5f);
        w.cyl({x, 21, .05f}, {x, 21, .4f + j * .2f}, 4.4f - j * 1.3f, 4.4f - j * 1.3f, nr ? 32 : 10);
      }
    }
    for (int i = 1; i < 5 && nr; i++) {
      w.st = t;
      w.bbox({1 + i * 13.f, 8, 0}, {2 + i * 13.f, 34, .5f}, 16);
    }
  }
  {
    MB w = fr({629, Z0}, {629, Z1}, 0);
    w.st = S(0xffffff, M_WINDOW, .1f);
    for (int i = 0; i < 5; i++) {
      float x = 14 + i * 5.2f;
      w.quadUV({x, 12, .05f}, {x + 3, 12, .05f}, {x + 3, 30, .05f}, {x, 30, .05f}, {x, 0, x + 3, 18});
    }
    if (nr)
      for (int i = 0; i < 6; i++) {
        w.st = t;
        w.bbox({12.0f + i * 5.2f, 9, 0}, {13.0f + i * 5.2f, 34, .6f}, 16);
      }
  }
  // the wrap-round marquee: bill boards, neon bands and a ceiling of bulbs
  struct Bx {
    vec3 a, b;
  };
  for (auto &q : {Bx{{625, 4.4f, -264}, {629.2f, 7.3f, Z1 + 3.6f}}, Bx{{629.2f, 4.4f, Z1 - .2f}, {657, 7.3f, Z1 + 3.6f}}}) {
    box(q.a, q.b, S(0x1a1a20, M_METAL, .4f, 0, .3f), SF_METAL, true);
    for (int j = 0; j < 3; j++) {
      m.st = lit(j == 1 ? 0x40b0ff : 0xff3a2a, .35f);
      float y = 7.35f + j * .3f, e = .1f + j * .45f;
      m.bbox({q.a.x + e, y, q.a.z + e}, {q.b.x - e, y + .14f, q.b.z - e}, 4);
    }
    m.st = lit(0xffd890, .25f);
    if (nr)
      for (float x = q.a.x + .5f; x < q.b.x; x += .75f)
        for (float z = q.a.z + .5f; z < q.b.z; z += .75f) m.box({x, 4.38f, z}, {.05f, .03f, .05f}, 8);
    else
      m.quad({q.a.x, 4.36f, q.a.z}, {q.b.x, 4.36f, q.a.z}, {q.b.x, 4.36f, q.b.z}, {q.a.x, 4.36f, q.b.z});
  }
  {
    MB w = fr({625, -264}, {625, Z1 + 3.6f}, 0);
    decal(w, {1, 4.7f, .05f}, {8.6f, 0, 0}, {0, 2.3f, 0}, tBill, .14f);
    decal(w, {10.4f, 4.7f, .05f}, {17, 0, 0}, {0, 2.2f, 0}, tMarq, .22f);
    w = fr({625, Z1 + 3.6f}, {657, Z1 + 3.6f}, 0);
    decal(w, {.8f, 4.7f, .05f}, {17, 0, 0}, {0, 2.2f, 0}, tMarq, .22f);
    decal(w, {19, 4.7f, .05f}, {8.6f, 0, 0}, {0, 2.3f, 0}, tBill, .14f);
    w = fr({629, -264}, {625, -264}, 0);
    decal(w, {.2f, 4.7f, .05f}, {3.6f, 0, 0}, {0, 2.3f, 0}, tBill, .14f);
  }
  for (int q = 0; q < 2; q++) {
    vec3 a = q ? vec3{633, 0, Z1} : vec3{629, 0, -243.4f}, d = q ? vec3{0, 0, 1} : vec3{-1, 0, 0}, s = q ? vec3{1, 0, 0} : vec3{0, 0, 1};
    const float y0 = 9.4f, H = 19.6f, W = 4;
    vec3 u{0, H, 0};
    m.st = S(0x7a1420, M_METAL, .5f);
    vec3 lo = a + d * .4f - s * .35f, hi = a + d * (.4f + W) + s * .35f;
    m.bbox({std::min(lo.x, hi.x), y0, std::min(lo.z, hi.z)}, {std::max(lo.x, hi.x), y0 + H, std::max(lo.z, hi.z)});
    for (float e : {-1.f, 1.f}) {
      vec3 r = d * (e > 0 ? -W : W), o = a + d * (e > 0 ? .4f + W : .4f) + s * (e * .37f) + vec3{0, y0, 0};
      decal(m, o, r, u, tHall, .3f);
      m.st = lit(0x40b0ff, .4f);
      for (float g : {.45f, .35f + W}) m.box(a + d * g + s * (e * .42f) + vec3{0, y0 + H * .5f, 0}, {.05f, H * .5f, .05f}, 12);
    }
  }
  tower({{rc(650, 690, -291, -262), 120}}, 36, f, t, 21, 6.4f, .8f, .4f, 35.8f);
  plant(654, 686, -288, -265, 120, 8);
  if (nr) {
    bench_(694, -262, 0);
    bench_(694, -252, 0);
    lantern({694, C, -257});
    lantern({694, C, -280});
  }
  // the office slab on Fifth with its forecourt and the giant holding up the heavens
  Poly s = rc(702, 754, -287, -245);
  solidP(s, 0, C + 6.8f);
  shopRow(s[0], s[1], C, 6.8f, 0xb8ac94, 33);
  shopRow(s[2], s[3], C, 6.8f, 0xb8ac94, 37);
  wall(s[3], s[0], C, C + 6.8f, t);
  lobby({754, -256}, {754, -276}, C, 11.9f, bronze(), 3, false);
  tower({{s, 62}, {rc(706, 750, -284, -248), 130}, {rc(712, 744, -281, -251), 156}}, C + 6.8f, f, t, 27, 6.4f, .8f, .4f, 6.8f);
  plant(716, 740, -278, -254, 156, 9);
  for (float e : {-1.f, 1.f}) {
    float z0 = e < 0 ? Z0 : -256, z1 = e < 0 ? -276 : Z1;
    plain(754, 779, z0, z1, 26, 0xc6baa2, 1, 0xb8ac94, 45 + (int)e, e < 0 ? 6 : 3);
  }
  for (int i = 0; i < 4; i++) box({757, C, -274.5f + i * 5.4f}, {758.4f, 13, -273.1f + i * 5.4f}, granite(0x6a6a64), SF_CONCRETE);
  box({754, 13, -276}, {759, 14.4f, -256}, t);
  {
    vec3 p{769, C, -266};
    box(p + vec3{-3, 0, -3}, p + vec3{3, .42f, 3}, granite(0x55524e), -1, false, 4);
    if (nr) {
      ledge(p + vec3{-3, 0, -3}, p + vec3{3, .42f, 3}, "Giant's Plinth", 0x55524e);
    }
    box(p + vec3{-1.3f, .42f, -1.3f}, p + vec3{1.3f, 3, 1.3f}, granite(0x55524e), SF_CONCRETE);
    const float s2 = 2.9f;
    p.y += 3;
    figure(p, 0, s2, bronze(),
           {{0, .82f, 0},
            {.06f, 1.24f, 0},
            {.20f, 1.48f, 0},
            {.02f, 1.62f, -.62f},
            {-.06f, 1.40f, -.44f},
            {.02f, 1.62f, .62f},
            {-.06f, 1.40f, .44f},
            {.36f, .62f, -.18f},
            {.10f, .05f, -.22f},
            {.42f, .74f, .2f},
            {.40f, .05f, .24f}});
    vec3 c = p + vec3{-.1f, 1.62f * s2 + 1.5f, 0};
    m.st = bronze();
    hoop(c, {1, 0, 0}, {0, 1, 0}, 2.9f, .10f);
    hoop(c, {0, 0, 1}, {0, 1, 0}, 2.9f, .10f);
    hoop(c, norm(vec3{1, .4f, 0}), {0, 0, 1}, 2.95f, .16f);
    hoop(c, norm(vec3{1, -.4f, 0}), {0, 0, 1}, 2.6f, .08f);
    m.cyl(c - vec3{1.4f, 2.7f, 0}, c + vec3{1.4f, 2.7f, 0}, .06f, .06f, 6);
  }
}

void Kit::East::bench_(float x, float z, float yaw) {
  if (nr) {
    float y = k.ground(x, z, 30).y;
    k.prop(PR_BENCH, {x, y, z}, yaw);
  }
}

void Kit::East::studios() {
  const float Z0 = -140.5f, Z1 = -87.5f;
  plain(629, 667, Z0, Z1, 78, 0xb8aa8c, 1, 0xc8bca2, 51, 13, 58, 4);
  plain(741, 779, Z0, Z1, 102, 0xc2b69e, 3, 0xc6bba2, 57, 7, 62, 5);
  Finish f = face(0xc2b69e, 3), t = lime();
  Poly p = rc(692, 735, -117, Z1);
  solidP(p, 0, C + 6.8f);
  shopRow(p[0], p[1], C, 6.8f, 0xb8ac94, 95);
  for (int i = 1; i < 4; i++) wall(p[i], p[(i + 1) & 3], C, C + 6.8f, t);
  tower({{p, 74}, {rc(696, 731, -114, -90.5f), 139}}, C + 6.8f, f, t, 63, 6.4f, .8f, .4f, 6.8f);
  plant(700, 728, -111, -93, 139, 4);
  // breakfast television behind plate glass, facing the plaza
  Poly q = rc(694, 734, Z0, -117);
  walls(q, C, 9.4f, curtain(0x30363a, 2));
  solidP(q, 0, 10);
  box({693.6f, 9.2f, Z0 - .4f}, {734.4f, 10.4f, -117}, S(0x2a3038, M_METAL, .4f, 0, .4f));
  {
    MB w = fr({734, Z0}, {694, Z0}, 0);
    decal(w, {11, 9.3f, .45f}, {18, 0, 0}, {0, 2.9f, 0}, tStudio, .2f);
    w.st = S({1, 1, 1}, M_SCREEN, .3f, .25f, 3 / 16.f);
    w.quadUV({26, 2.4f, .2f}, {38, 2.4f, .2f}, {38, 8.6f, .2f}, {26, 8.6f, .2f}, {0, 0, 1, 1});
    w.st = iron();
    if (nr) w.bbox({25.8f, 2.2f, 0}, {38.2f, 8.8f, .16f}, 16);
  }
  // the pocket plaza beside it: granite blocks to grind, a dry fountain wall, planters
  paving(667, 692, Z0, Z1, C + .012f, S(0x9a968e, M_PAVER, .8f));
  ledge({671, C, -132}, {672, C + .45f, -118}, "Studio Ledge");
  ledge({676, C, -108}, {688, C + .38f, -107}, "Studio Ledge");
  ledge({676, C, -101}, {688, C + .55f, -100.2f}, "Studio Ledge", 0x7a4a42);
  if (nr) {
    k.slab({677, C, -128}, {686, C + .2f, -124}, S(0xa39c92, M_STONE, .7f, 0, 1), SF_CONCRETE);
    for (float z : {-128.f, -124.f}) k.rail({{677, C + .2f, z}, {686, C + .2f, z}}, SF_CONCRETE, "Manual Pad");
    k.pipeRail({681, C + .42f, -118}, {681, C + .42f, -112}, .034f, steel(), "Flat Bar", 3);
  }
  bed({669, C, -99}, {673, C + .5f, -91}, "Planter Ledge", 5);
  bed({669, C, -112}, {673, C + .5f, -104}, "Planter Ledge", 6);
  for (float z : {-95.f, -108.f, -136.f}) {
    if (nr) k.prop(PR_TREE_B, {z < -130 ? 688.f : 671.f, z < -130 ? C : C + .5f, z}, z);
  }
  for (int i = 0; i < 5; i++) flag({690.4f, C, -139 + i * 4.4f}, 7.4f, tFlags[i * 2 + 1], .5f);
  bench_(690, -98, -PI / 2);
}

void Kit::East::pinnacle(vec3 p, float w, float h, float tip) {
  m.st = marble();
  m.bbox(p - vec3{w, 0, w}, p + vec3{w, h, w}, 4);
  cone(rc(p.x - w, p.x + w, p.z - w, p.z + w), p.y + h, p + vec3{0, h + tip, 0}, marble(.95f));
  if (nr) {
    m.bbox(p + vec3{-w * 1.25f, h - .15f, -w * 1.25f}, p + vec3{w * 1.25f, h + .08f, w * 1.25f});
    m.box(p + vec3{0, h + tip, 0}, {w * .22f, w * .3f, w * .22f});
  }
}

void Kit::East::gothicWindow(MB &w, float cx, float y0, float hw, float spring, float rise) {
  Arch a{cx, hw, y0, spring, rise, true};
  pane(w, a, .06f, S({.40f, .40f, .44f}, M_SIGN, .25f, .02f, 1), &tLancet);
  if (nr) {
    archTrim(w, a, hw * .22f + .1f, .32f, marble(1.05f));
    w.st = marble();
    w.bbox({cx - hw * 1.3f, y0 - .3f, 0}, {cx + hw * 1.3f, y0, .42f}, 16);
    w.bbox({cx - .07f, y0, .06f}, {cx + .07f, spring + rise * .72f, .2f}, 16);
  }
}

void Kit::East::gable(MB &w, float x0, float x1, float y0, float h, float z, Finish f, bool cope) {
  w.st = f;
  uint32_t a = w.vert({x0, y0, z}, {0, 0, 1}, {x0, y0});
  w.vert({x1, y0, z}, {0, 0, 1}, {x1, y0});
  w.vert({(x0 + x1) * .5f, y0 + h, z}, {0, 0, 1}, {(x0 + x1) * .5f, y0 + h});
  w.tri(a, a + 1, a + 2);
  if (nr && cope)
    for (float s : {-1.f, 1.f}) {
      vec3 p{s < 0 ? x0 : x1, y0, z}, q{(x0 + x1) * .5f, y0 + h, z}, u = norm(vec3{-(q.y - p.y) * s * -1, fabsf(q.x - p.x), 0}) * .35f;
      w.st = marble(1.06f);
      w.quad(p + vec3{0, 0, .3f}, q + vec3{0, 0, .3f}, q + u + vec3{0, 0, .3f}, p + u + vec3{0, 0, .3f});
      w.quad(p + u + vec3{0, 0, .3f}, q + u + vec3{0, 0, .3f}, q + u - vec3{0, 0, .3f}, p + u - vec3{0, 0, .3f});
      w.quad(p + vec3{0, 0, .3f}, q + vec3{0, 0, .3f}, q, p);
    }
}

void Kit::East::patrick(const Block &b) {
  street(b);
  const float T = C + 8 * .17f, zc = -266;
  Finish st = marble(), slate = S(0x5c6866, M_ROOF, .8f);
  // platform and the broad flight up from Fifth
  paving(808.4f, 934, -287, -245, T, S(0xa8a49a, M_STONE, .7f, 0, 1));
  if (nr) k.solidBox({808.4f, 0, -287}, {934, T, -245}, SF_CONCRETE);
  walls(rc(808.4f, 934, -287, -245), C, T, marble(.85f));
  stairs({805, C, zc}, 0, 42, 8, .17f, .425f, S(0xaaa69c, M_STONE, .7f, 0, 1), 1, 4);
  if (nr)
    for (float z : {-287.f, -245.f}) k.rail({{809, T, z}, {934, T, z}}, SF_CONCRETE, "Church Ledge");
  // west front
  MB w = fr({816, -286}, {816, -246}, T);
  Arch door{20, 2.7f, 0, 5.2f, 4.6f, true};
  arched(w, 10.5f, 29.5f, 0, 14, door, 1.8f, st, marble(.8f));
  pane(w, door, -1.8f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
  if (nr)
    for (int i = 0; i < 3; i++) archTrim(w, {20, 2.7f + i * .42f, 0, 5.2f, 4.6f + i * .42f, true}, .40f, .55f - i * .16f, marble(1 - i * .05f));
  gable(w, 15.4f, 24.6f, 11.3f, 6.4f, .6f, marble(1.04f));
  w.st = st;
  w.quad({10.5f, 14, 0}, {29.5f, 14, 0}, {29.5f, 30, 0}, {10.5f, 30, 0});
  gable(w, 10.5f, 29.5f, 30, 11, 0, st);
  decal(w, {15.2f, 17.6f, .12f}, {9.6f, 0, 0}, {0, 9.6f, 0}, tRose, .02f, {.42f, .42f, .46f});
  {
    m.st = marble(1.05f);
    hoop({815.9f, T + 22.4f, zc}, {0, 0, 1}, {0, 1, 0}, 4.9f, .32f, 30);
  }
  if (nr)
    for (int i = 0; i < 9; i++) gothicWindow(w, 12.4f + i * 1.9f, 28.4f, .5f, 30.2f, .9f);
  for (float s : {-1.f, 1.f}) {
    float z0 = s < 0 ? -286 : -256.5f, z1 = z0 + 10.5f, c = (z0 + z1) * .5f, x1 = 826.5f, cx = 821.25f;
    Poly p = rc(816, x1, z0, z1);
    solidP(p, T - .1f, 50);
    MB f = fr({816, z0}, {816, z1}, T);
    Arch d{5.25f, 1.9f, 0, 4.2f, 3.4f, true};
    arched(f, 0, 10.5f, 0, 13, d, 1.4f, st, marble(.8f));
    pane(f, d, -1.4f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
    if (nr)
      for (int i = 0; i < 2; i++) archTrim(f, {5.25f, 1.9f + i * .38f, 0, 4.2f, 3.4f + i * .38f, true}, .36f, .45f - i * .15f, marble());
    gable(f, 1.8f, 8.7f, 8.2f, 5, .5f, marble(1.04f));
    for (int i = 0; i < 4; i++) wall(p[i], p[(i + 1) & 3], i == 3 ? T + 13 : T, 50, st);
    for (int i = 0; i < 4; i++) {
      if (i == 1) continue;
      MB g = fr(p[i], p[(i + 1) & 3], T);
      if (i == 3 || (i == 0) == (s > 0)) gothicWindow(g, 5.25f, 17, 2.1f, 25, 4);
      gothicWindow(g, 3.2f, 33.5f, 1.15f, 40, 2.4f);
      gothicWindow(g, 7.3f, 33.5f, 1.15f, 40, 2.4f);
      if (nr) {
        gable(g, 2.2f, 8.3f, 28.6f, 3.8f, .4f, marble());
        gable(g, .8f, 9.7f, 42, 5.6f, .3f, marble());
      }
    }
    for (float y : {14.f, 31.f, 49.2f}) cornice(p, T + y - 1.5f, .9f, .45f, marble(1.05f), y > 40);
    if (nr)
      for (float a : {816.f, x1})
        for (float e : {z0, z1}) {
          m.st = st;
          m.bbox({a - .85f, T, e - .85f}, {a + .85f, T + 30, e + .85f});
          m.bbox({a - .6f, T + 30, e - .6f}, {a + .6f, 50, e + .6f});
        }
    for (float a : {816.8f, x1 - .8f})
      for (float e : {z0 + .8f, z1 - .8f}) pinnacle({a, 50, e}, .8f, 3.4f, 6.5f);
    Poly o = ngon(cx, c, 4.5f, 8, PI / 8);
    walls(o, 50, 59, st);
    if (nr)
      for (int i = 0; i < 8; i++) {
        MB g = fr(o[i], o[(i + 1) & 7], 50);
        gothicWindow(g, 1.72f, 1.6f, .75f, 5.4f, 1.6f);
        gable(g, .3f, 3.1f, 7, 4, .25f, marble());
      }
    course(o, 58.6f, .8f, .35f, marble(1.05f));
    Poly q = ngon(cx, c, 4.1f, 8, PI / 8);
    vec3 top{cx, 100, c};
    cone(q, 59.4f, top, marble(.98f));
    if (nr) {
      m.st = marble(1.05f);
      for (int i = 0; i < 8; i++)
        for (int j = 1; j < 17; j++) {
          vec3 e = lerp(vec3{q[i].x, 59.4f, q[i].y}, top, j / 17.5f);
          m.box(e, {.18f, .24f, .18f});
        }
    } else
      m.st = marble();
    m.box({cx, 100.6f, c}, {.14f, 1.5f, .14f});
    m.box({cx, 101.2f, c}, {.14f, .14f, .7f});
  }
  // nave, aisles, buttresses
  const float xa = 826.5f, xb = 928;
  walls(rc(xa, xb, -275, -257), T + 12, 27, st);
  m.st = slate;
  m.quad({xa, 27, -256.4f}, {xb, 27, -256.4f}, {xb, 37, zc}, {xa, 37, zc});
  m.quad({xb, 27, -275.6f}, {xa, 27, -275.6f}, {xa, 37, zc}, {xb, 37, zc});
  if (nr) {
    m.st = S(0x8fa89a, M_METAL, .5f, 0, .2f);
    for (float x = xa + 2; x < xb; x += 1.6f) m.bbox({x, 37, zc - .06f}, {x + .5f, 37.9f, zc + .06f});
  }
  for (float s : {-1.f, 1.f}) {
    float zo = zc + s * 17, zi = zc + s * 9;
    vec2 a{xa, zo}, e{xb, zo};
    if (s < 0) std::swap(a, e);
    wall(a, e, T, 14, st);
    m.st = slate;
    vec3 v[4] = {{xa, 14, zo + s * .5f}, {xb, 14, zo + s * .5f}, {xb, 18.5f, zi}, {xa, 18.5f, zi}};
    m.quad(v[0], v[1], v[2], v[3]);
    if (nr) k.solidBox({xa, 0, std::min(zo, zi)}, {xb, 15, std::max(zo, zi)}, SF_CONCRETE);
    MB g = fr(a, e, T), h = fr({a.x, zi}, {e.x, zi}, 0);
    for (int i = 0; i < 14; i++) {
      float x = 3.6f + i * 7.25f, X = s < 0 ? xb - x : xa + x;
      if (X > 878 && X < 898) continue;
      gothicWindow(g, x, 3.6f, 1.6f, 8.4f, 2.7f);
      gothicWindow(h, x, 19.6f, 1.5f, 23, 2.4f);
      if (nr) {
        float bx = x + 3.62f;
        if (s < 0 ? xb - bx > 898 || xb - bx < 878 : xa + bx < 878 || xa + bx > 898) {
          g.st = st;
          g.bbox({bx - .6f, 0, 0}, {bx + .6f, 7.5f, 1.7f}, 16);
          g.bbox({bx - .55f, 7.5f, 0}, {bx + .55f, 13.4f, 1.1f}, 16);
          vec3 pp = xform(g.X, {bx, 13.4f, .55f});
          pinnacle(pp, .5f, 1.6f, 3.4f);
          h.st = st;
          h.bbox({bx - .45f, 17, 0}, {bx + .45f, 27.6f, .55f}, 16);
          vec3 q2 = xform(h.X, {bx, 27.6f, .1f});
          pinnacle(q2, .4f, 1.2f, 2.6f);
          if (nr) k.solidBox({pp.x - .6f, 0, s < 0 ? zo - 1.7f : zo}, {pp.x + .6f, T + 7, s < 0 ? zo : zo + 1.7f}, SF_CONCRETE, true);
        }
      }
    }
  }
  if (nr) k.solidBox({xa, 0, -275}, {xb, 30, -257}, SF_CONCRETE);
  // transept
  Poly tr = rc(880, 896, -291, -241);
  walls(tr, C, 27, st);
  solidP(tr, 0, 28);
  m.st = slate;
  m.quad({896.4f, 27, -241}, {896.4f, 27, -291}, {888, 37, -291}, {888, 37, -241});
  m.quad({879.6f, 27, -291}, {879.6f, 27, -241}, {888, 37, -241}, {888, 37, -291});
  for (int i : {0, 2}) {
    MB g = fr(tr[i], tr[i + 1], T);
    gable(g, 0, 16, 27 - T, 10, .02f, st);
    gothicWindow(g, 8, 9, 2.6f, 18, 4.6f);
    gothicWindow(g, 3, 9, 1.1f, 15, 2.2f);
    gothicWindow(g, 13, 9, 1.1f, 15, 2.2f);
    Arch d{8, 1.6f, 0, 3.6f, 2.6f, true};
    pane(g, d, .08f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
    archTrim(g, d, .6f, .6f, marble());
    for (float x : {.6f, 15.4f}) {
      vec3 q = xform(g.X, {x, 0, 0});
      pinnacle(q, .9f, 29, 7);
    }
  }
  pinnacle({888, 35, zc}, 1.1f, 7, 12);
  // apse and lady chapel
  Poly ap = {{928, -257}, {934.5f, -259.6f}, {937, -266}, {934.5f, -272.4f}, {928, -275}};
  Poly ao = {{926, -249}, {936, -253}, {941, -266}, {936, -279}, {926, -283}};
  walls(ao, C, 14, st);
  solidP(ao, 0, 16);
  walls(ap, 14, 27, st);
  cone(ap, 27, {928, 37, zc}, slate);
  m.st = slate;
  for (int i = 0; i < 4; i++) m.quad({ao[i].x, 14, ao[i].y}, {ao[i + 1].x, 14, ao[i + 1].y}, {ap[i + 1].x, 18.5f, ap[i + 1].y}, {ap[i].x, 18.5f, ap[i].y});
  for (int i = 0; i < 4; i++) {
    MB g = fr(ao[i], ao[i + 1], C), h = fr(ap[i], ap[i + 1], 14);
    gothicWindow(g, len(ao[i + 1] - ao[i]) * .5f, 5, 1.7f, 9, 2.6f);
    gothicWindow(h, len(ap[i + 1] - ap[i]) * .5f, 6, 1.3f, 9.4f, 2.4f);
  }
  Poly lc = rc(938, 950, -271, -261);
  walls(lc, C, 13, st);
  solidP(lc, 0, 14);
  m.st = slate;
  m.quad({938, 13, -260.6f}, {950, 13, -260.6f}, {950, 19, zc}, {938, 19, zc});
  m.quad({950, 13, -271.4f}, {938, 13, -271.4f}, {938, 19, zc}, {950, 19, zc});
  {
    MB g = fr({950, -261}, {950, -271}, C);
    gable(g, 0, 10, 12.86f, 6, .02f, st);
    gothicWindow(g, 5, 4, 1.9f, 9, 3.2f);
    for (float x : {.4f, 9.6f}) pinnacle(xform(g.X, {x, 0, 0}), .55f, 14, 4);
  }
  // rectories at the Madison corners, lawns and iron railings
  for (float s : {-1.f, 1.f}) {
    float z0 = s < 0 ? -292.5f : -253, z1 = s < 0 ? -279.5f : -239.5f;
    Poly p = rc(941, 955, z0, z1);
    solidP(p, 0, 14);
    walls(p, C, 14, face(0xb8b2a4, 1), 3 + (int)s, 0);
    cornice(p, 13.2f, .9f, .5f, marble());
    hip(941, 955, z0, z1, 14, 18.5f, 2.6f, slate);
    if (nr) {
      MB g = fr(p[1], p[2], C);
      decal(g, {5.6f, .5f, .06f}, {1.6f, 0, 0}, {0, 2.6f, 0}, tEntry);
      g.st = st;
      g.bbox({5.1f, 0, 0}, {7.7f, .34f, 1.2f}, 16);
      g.bbox({5.0f, 3.2f, 0}, {7.8f, 3.5f, .9f}, 16);
    }
    float zl = zc + s * 21, zr = zc + s * 26.3f;
    m.st = S(0x5a6a34, M_GRASS, .95f);
    paving(812, 878, std::min(zl, zr), std::max(zl, zr), C + .03f, m.st);
    paving(899, 938, std::min(zl, zr), std::max(zl, zr), C + .03f, m.st);
    railings({808, C, zr}, {879, C, zr}, 1.25f, iron());
    railings({898, C, zr}, {940, C, zr}, 1.25f, iron());
    for (int i = 0; i < 7; i++) shrub({816 + i * 9.f, C, zc + s * 23.6f}, 3.4f, i & 1 ? 0x7a6a2c : 0x4a6a2c, i + 40, 70);
  }
  if (nr) {
    flag({809.6f, T, -283}, 9, tFlags[3], .3f);
    flag({809.6f, T, -249}, 9, tFlags[0], .3f);
    for (float z : {-280.f, -252.f}) lantern({811, T, z});
  }
}

// ---- the museum: white marble and glass on 53rd, a sculpture garden behind, a sliver of a tower ----
void Kit::East::moma(const Block &b) {
  street(b);
  const float Z0 = -520.5f, Z1 = -467.5f;
  plain(629, 664, Z0, Z1, 124, 0x35353a, 5, 0x24242a, 71, 9);
  if (nr) ribs(rc(629, 664, Z0, Z1), C + 5.1f, 124, 1.6f, .5f, .4f, S(0x2a2a30, M_STONE, .4f, 0, 1));
  Poly p = rc(670, 742, -491, Z1);
  solidP(p, 0, 30);
  Finish wh = S(0xd8d6d0, M_STONE, .5f, 0, 1);
  lobby(p[0], p[1], C, 5.4f, S(0xb8bcc0, M_METAL, .3f, 0, .8f), 4, false);
  wall(p[1], p[2], C, 30, wh);
  wall(p[3], p[0], C, 30, wh);
  wall({706, Z1}, {742, Z1}, C + 5.4f, 30, wh);
  wall({670, Z1}, {706, Z1}, C + 5.4f, 30, curtain(0x4a5254, 2), 3, 7.8f);
  lid(p, 30, roofing());
  wall({742, -491}, {670, -491}, C, 30, curtain(0x4a5254, 0), 5, 0);
  {
    MB w = fr({670, Z1}, {742, Z1}, 0);
    decal(w, {30, 5.6f, .35f}, {16, 0, 0}, {0, 1.86f, 0}, tMuseum, .1f);
    w.st = S(0xffffff, M_WINDOW, .1f);
    for (int i = 0; i < 4; i++)
      w.quadUV({39, 10.4f + i * 4.6f, .04f}, {70, 10.4f + i * 4.6f, .04f}, {70, 12.4f + i * 4.6f, .04f}, {39, 12.4f + i * 4.6f, .04f},
               {i * 40.f, .8f, i * 40.f + 31, 2.8f});
    for (int i = 0; i < 3; i++) {
      decal(w, {41 + i * 4.8f, 8.6f, .62f}, {4, 0, 0}, {0, 12.6f, 0}, tBan[i], .03f);
      if (nr) {
        w.st = steel();
        w.bbox({40.8f + i * 4.8f, 21.2f, 0}, {45.2f + i * 4.8f, 21.35f, .7f});
        w.bbox({40.8f + i * 4.8f, 8.4f, 0}, {45.2f + i * 4.8f, 8.55f, .7f});
      }
    }
    // the kidney-shaped canopy
    if (nr) {
      m.st = S(0xe8e6e0, M_PLAIN, .4f);
      Poly c;
      for (int i = 0; i < 22; i++) {
        float a = -TAU * i / 22, r = 1 + .16f * cosf(3 * a);
        c.push_back({688 + cosf(a) * 6 * r, Z1 + 2.2f + sinf(a) * 2.7f * r});
      }
      for (int i = 0; i < 22; i++) {
        vec2 a = c[i], e = c[(i + 1) % 22];
        m.quad({a.x, 3.5f, a.y}, {e.x, 3.5f, e.y}, {e.x, 3.75f, e.y}, {a.x, 3.75f, a.y});
      }
      k.padPoly(c, 3.75f, m.st, Finish(), 0);
      k.padPoly(c, 3.5f, S(0xf4f0e4, M_PLAIN, .5f, .02f), Finish(), 0);
      for (float x : {684.f, 692.f}) cyl({x, C, Z1 + 3.4f}, 3.4f, .1f, .1f, 10, steel(), SF_METAL);
    }
  }
  tower({{rc(672, 700, -510, -491), 176}}, C, curtain(0x5a5f64, 5), S(0x4a4e54, M_METAL, .4f, 0, .4f), 7, 0);
  if (nr)
    for (int i = 1; i < 11; i++) course(rc(672, 700, -510, -491), i * 15.6f, .5f, .12f, S(0x8a5a5a, M_METAL, .4f, 0, .4f));
  plant(674, 698, -508, -493, 176, 3);
  // the garden: marble floor, long pools, a raised terrace, big quiet objects
  Finish fl = S(0xc4c2bc, M_STONE, .5f, 0, 1);
  paving(700, 744, Z0, -491, C + .015f, fl);
  box({700, C, Z0}, {715, 4.2f, Z0 + .5f}, S(0x8a8a88, M_STONE, .8f, 0, 1), SF_CONCRETE);
  box({724, C, Z0}, {744, 4.2f, Z0 + .5f}, S(0x8a8a88, M_STONE, .8f, 0, 1), SF_CONCRETE);
  railings({715, C, Z0 + .2f}, {717.2f, C, Z0 + .2f}, 3, iron());
  railings({721.8f, C, Z0 + .2f}, {724, C, Z0 + .2f}, 3, iron());
  box({743.5f, C, Z0}, {744, 4.2f, -491}, S(0x8a8a88, M_STONE, .8f, 0, 1), SF_CONCRETE);
  pool({704, C, -506}, {719, C + .34f, -502}, "Garden Pool", 0x9a9890, .4f);
  pool({722, C, -514}, {732, C + .34f, -510}, "Garden Pool", 0x9a9890, .4f);
  paving(734, 743.5f, -518, -493, C + .68f, fl);
  if (nr) k.solidBox({734, 0, -518}, {743.5f, C + .68f, -493}, SF_CONCRETE);
  box({734, C, -518}, {734.2f, C + .68f, -493}, granite(0x9a9890), -1, false, 4);
  stairs({732.7f, C, -500}, 0, 8, 4, .17f, .325f, S(0xb8b6b0, M_STONE, .6f, 0, 1), 1, 1);
  if (nr) {
    k.rail({{734, C + .68f, -518}, {734, C + .68f, -504.6f}}, SF_CONCRETE, "Museum Ledge");
  }
  ledge({706, C, -497.4f}, {716, C + .45f, -496.6f}, "Museum Ledge", 0x9a9890);
  ledge({722, C, -497.4f}, {730, C + .36f, -496.4f}, "Museum Ledge", 0x9a9890);
  stabile({711, C, -513}, 4.6f, 0xd8301f);
  {
    m.st = S(0x5a3424, M_METAL, .7f);
    vec3 q{727, C + .24f, -512};
    box({725.4f, C, -513.6f}, {728.6f, C + .5f, -510.4f}, granite(0x55524e));
    m.st = S(0x6a3a26, M_METAL, .75f);
    m.cyl(q + vec3{0, .3f, 0}, q + vec3{0, 2, 0}, 1.7f, .02f, 4);
    m.cyl(q + vec3{0, 1.9f, 0}, q + vec3{0, 6.8f, 0}, .06f, .72f, 4);
  }
  {
    m.st = bronze();
    box({738.2f, C + .68f, -512.8f}, {739.8f, C + 1.0f, -511.2f}, granite());
    m.st = bronze();
    hoop({739, C + 2.8f, -512}, {.7f, 0, .7f}, {0, 1, 0}, 1.5f, .36f, 32);
    figure({739.4f, C + 1.1f, -497}, PI, 1.5f, bronze(), seated());
    box({738.4f, C + .68f, -498}, {739.9f, C + 1.7f, -496}, granite());
  }
  for (vec2 q : {vec2{703, -494}, vec2{720, -494}, vec2{729, -505}, vec2{707, -517}, vec2{741.8f, -504}})
    shrub({q.x, C, q.y}, 5.2f, q.x > 725 ? 0xd8a02a : 0xc8b43a, (int)q.x, 120);
  for (int i = 0; i < 4; i++) bench_(709 + i * 6.f, -492.2f, 0);
  // the little gothic church on the corner of Fifth and its tower
  Finish st = S(0xb0a68e, M_STONE, .85f, 0, .4f);
  Poly n = rc(748, 779, -489, -479);
  walls(n, C, 19, st);
  solidP(n, 0, 20);
  m.st = S(0x4a4e4c, M_ROOF, .8f);
  m.quad({748, 19, -478.6f}, {779, 19, -478.6f}, {779, 27, -484}, {748, 27, -484});
  m.quad({779, 19, -489.4f}, {748, 19, -489.4f}, {748, 27, -484}, {779, 27, -484});
  {
    MB w = fr({779, -479}, {779, -489}, C);
    gable(w, 0, 10, 18.86f, 8, .02f, st);
    gothicWindow(w, 5, 7.5f, 2.6f, 13.5f, 4);
    Arch d{5, 1.5f, 0, 3.4f, 2.2f, true};
    pane(w, d, .08f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
    archTrim(w, d, .5f, .5f, st);
  }
  Poly t = rc(767.5f, 779, -479, Z1);
  walls(t, C, 42, st);
  solidP(t, 0, 42);
  lid(t, 42, roofing());
  for (int i : {0, 1, 3}) {
    MB w = fr(t[i], t[(i + 1) & 3], C);
    gothicWindow(w, 5.75f, 9, 1.5f, 15, 2.6f);
    gothicWindow(w, 3.4f, 28, 1.1f, 35, 2.2f);
    gothicWindow(w, 8.1f, 28, 1.1f, 35, 2.2f);
  }
  cornice(t, 25, .8f, .4f, st);
  cornice(t, 40.6f, 1, .5f, st);
  for (int i = 0; i < 4; i++) {
    m.st = st;
    m.bbox({t[i].x - .9f, C, t[i].y - .9f}, {t[i].x + .9f, 45, t[i].y + .9f}, 4);
    cone(rc(t[i].x - .9f, t[i].x + .9f, t[i].y - .9f, t[i].y + .9f), 45, {t[i].x, 48.5f, t[i].y}, st);
  }
  Poly ai = rc(748, 767.5f, -479, Z1);
  walls(ai, C, 11, st);
  solidP(ai, 0, 11);
  lid(ai, 11, roofing());
  {
    MB w = fr({748, Z1}, {767.5f, Z1}, C);
    for (int i = 0; i < 4; i++) gothicWindow(w, 2.6f + i * 4.8f, 3, 1.2f, 6.4f, 2);
  }
  plain(746, 779, Z0, -492, 68, 0xb8a88a, 1, 0xc8bca2, 73, 6);
}

void Kit::East::stabile(vec3 p, float h, unsigned c) {
  m.st = S(c, M_CARPAINT, .5f);
  auto plate = [&](vec3 a, vec3 b, vec3 d) {
    vec3 n = norm(cross(b - a, d - a)) * .05f;
    uint32_t i = m.vert(p + a * h + n, n, {0, 0});
    m.vert(p + b * h + n, n, {1, 0});
    m.vert(p + d * h + n, n, {0, 1});
    m.tri(i, i + 1, i + 2);
  };
  plate({-.55f, 0, .1f}, {-.35f, 0, .12f}, {.05f, 1, 0});
  plate({.5f, 0, -.35f}, {.66f, 0, -.3f}, {0, .95f, .02f});
  plate({.4f, 0, .5f}, {.6f, 0, .42f}, {0, .92f, 0});
  plate({-.35f, 0, -.5f}, {-.15f, 0, -.55f}, {.03f, .9f, 0});
  plate({-.42f, .3f, .11f}, {.5f, .3f, .3f}, {.03f, .98f, .02f});
  plate({-.2f, .35f, -.42f}, {.5f, .32f, -.25f}, {0, .9f, 0});
  if (nr)
    for (vec2 q : {vec2{-.45f, .1f}, vec2{.58f, -.32f}, vec2{.5f, .46f}, vec2{-.25f, -.52f}})
      k.solid(SOL_CYL, p + vec3{q.x * h, 0, q.y * h}, {.3f, 0, .3f}, 0, p.y, p.y + 2.2f, p.y + 2.2f, SF_METAL, true);
}
