// Kit::East: Central Park.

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

std::vector<Kit::East::Way> Kit::East::plan() {
  std::vector<Way> o = {
      {7.4f, true, {{440, -946},  {530, -948},  {600, -945},  {680, -944},  {722, -954},  {744, -984},  {738, -1020}, {718, -1060}, {711, -1110}, {712, -1160},
                    {715, -1225}, {713, -1290}, {702, -1345}, {670, -1380}, {610, -1393}, {540, -1391}, {470, -1392}, {400, -1386}, {346, -1364}, {318, -1318},
                    {309, -1260}, {313, -1190}, {311, -1120}, {315, -1060}, {318, -1010}, {332, -972},  {370, -951},  {440, -946}}},
      {6.4f, true, {{440, -922}, {440, -946}}},
      {6.4f, true, {{616, -922}, {613, -936}, {606, -945}}},
      {6.4f, true, {{275, -975}, {296, -978}, {322, -992}}},
      {6.4f, true, {{781, -975}, {762, -977}, {744, -984}}},
      {6.2f,
       true,
       {{275, -1190},
        {313, -1187},
        {380, -1180},
        {450, -1172},
        {502, -1161},
        {544, -1161},
        {584, -1161},
        {640, -1165},
        {712, -1160},
        {742, -1160},
        {781, -1160}}},
      {10.5f, false, {{544, -1062}, {544, -1100}, {544, -1134}}},  // the mall
      {3.4f, false, {{616, -945}, {606, -962}, {598, -990}, {600, -1022}, {612, -1050}, {634, -1066}, {649, -1059}}},
      {3.4f, false, {{704, -1004}, {708, -985}, {702, -962}, {726, -946}, {760, -938}}},
      {3.2f, false, {{612, -1050}, {585, -1052}, {544, -1062}}},
      {3.2f, false, {{318, -968}, {345, -1002}, {398, -1026}, {470, -1044}, {520, -1056}, {544, -1062}}},
      {3.0f, false, {{345, -1002}, {338, -1050}, {338, -1108}, {378, -1138}, {440, -1138}, {478, -1112}, {480, -1072}, {470, -1044}}},
      {3.0f, false, {{440, -946}, {432, -985}, {398, -1026}}},
      {3.0f, false, {{532, -1246}, {532, -1274}, {516, -1318}, {470, -1348}, {420, -1360}, {400, -1386}}},
      {3.0f, false, {{556, -1246}, {596, -1256}, {626, -1286}, {640, -1316}, {666, -1332}, {704, -1343}}},
      {3.0f, false, {{275, -1232}, {309, -1230}, {334, -1223.6f}, {390, -1226}, {440, -1240}, {500, -1250}, {532, -1254}, {556, -1250}}},
      {3.0f, false, {{550, -1086}, {600, -1088}, {624, -1102}}},
      {3.0f, false, {{656, -1112}, {690, -1114}, {742, -1115}}},
      {3.0f, false, {{540, -948}, {528, -968}, {530, -986}}},
      {3.0f, false, {{598, -990}, {576, -1000}, {552, -1005}}},
      {2.8f, false, {{458, -1172}, {458, -1203}}},
      {3.2f, false, {{640, -1122}, {640, -1165}}}};
  for (auto &w : o) {
    std::vector<vec2> c = w.p, q;
    int n = (int)c.size();
    for (int i = 0; i + 1 < n; i++) {
      vec2 a = c[std::max(0, i - 1)], b = c[i], d = c[i + 1], e = c[std::min(n - 1, i + 2)];
      if (w.road && n > 20 && !i) a = c[n - 2];
      if (w.road && n > 20 && i == n - 2) e = c[1];
      int m = std::max(1, (int)(len(d - b) / 2.8f));
      for (int j = 0; j < m; j++) {
        float t = (float)j / m, t2 = t * t, t3 = t2 * t;
        q.push_back((b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * t2 + (b * 3 - a - d * 3 + e) * t3) * .5f);
      }
    }
    q.push_back(c.back());
    w.p = q;
  }
  return o;
}

const std::vector<Kit::East::Way> &Kit::East::ways() {
  static const std::vector<Way> w = plan();
  return w;
}

Kit::East::Raster::Raster() : c(NX * NZ, 0) {
  auto disc = [&](vec2 p, float r, int f) {
    for (int j = (int)(p.y - r - PARK_Z0) - 1; j <= p.y + r - PARK_Z0; j++)
      for (int i = (int)(p.x - r - PARK_X0) - 1; i <= p.x + r - PARK_X0; i++)
        if (i >= 0 && j >= 0 && i < NX && j < NZ && len(vec2{PARK_X0 + i + .5f, PARK_Z0 + j + .5f} - p) <= r) c[j * NX + i] |= f;
  };
  for (auto &w : ways())
    for (size_t i = 0; i + 1 < w.p.size(); i++)
      for (float t : {0.f, .33f, .67f}) {
        vec2 p = mid(w.p[i], w.p[i + 1], t);
        disc(p, w.w * .5f, w.road ? ROAD : PATH);
        disc(p, w.w * .5f + (w.road ? 2.6f : 1.9f), KEEP);
      }
  for (vec3 q :
       {vec3{532, -1005, 23}, {640, -1110, 14}, {650, -1302, 9},  {510, -1082, 13}, {458, -1213, 13}, {768, -937, 14},  {287, -936, 13},  {334, -1216, 7},
        {594, -1005, 9},      {676, -1032, 30}, {535, -1185, 12}, {544, -1160, 28}, {544, -1186, 24}, {544, -1212, 24}, {544, -1232, 18}, {759, -1115, 28},
        {506, -958, 9},       {470, -958, 5},   {479, -958, 5},   {488, -958, 5},   {522, -958, 6},   {531, -957, 6},   {540, -956, 6},   {430, -1288, 26}})
    disc({q.x, q.y}, q.z, KEEP);
}

int Kit::East::Raster::at(float x, float z) const {
  int i = (int)floorf(x - PARK_X0), j = (int)floorf(z - PARK_Z0);
  return i < 0 || j < 0 || i >= NX || j >= NZ ? 0 : c[j * NX + i];
}

const Kit::East::Raster &Kit::East::raster() {
  static const Raster r;
  return r;
}

float Kit::East::lawn(float x, float z) {
  auto e = [&](float cx, float cz, float rx, float rz) {
    float a = (x - cx) / rx, b = (z - cz) / rz;
    return a * a + b * b;
  };
  return std::min({e(408, -1086, 58, 40), e(430, -1288, 42, 34), e(650, -1230, 30, 24)});
}

const std::vector<vec4> &Kit::East::rocks() {
  static const std::vector<vec4> r = {{478, -1012, 9, 2.4f}, {588, -1066, 7, 1.9f}, {700, -1052, 7.5f, 2.2f}, {604, -1352, 11, 3},
                                      {340, -1336, 8, 2},    {738, -1236, 9, 2.6f}, {404, -988, 7, 1.7f},     {506, -1128, 6.5f, 1.8f},
                                      {462, -976, 5, 1.2f},  {574, -968, 6, 1.5f},  {680, -1200, 8, 2.2f},    {360, -1290, 7, 1.8f},
                                      {556, -1318, 9, 2.4f}, {298, -1100, 6, 1.6f}, {762, -1040, 8, 2.4f},    {618, -1232, 6, 1.6f}};
  return r;
}

void Kit::East::ground() {
  float x0 = std::max(cell.x, PARK_X0), x1 = std::min(cell.y, PARK_X1), z0 = cell.z, z1 = std::min(cell.w, PARK_Z1), st = nr ? 2.f : 14.f;
  int nx = (int)ceilf((x1 - x0) / st), nz = (int)ceilf((z1 - z0) / st);
  const Raster &ra = raster();
  std::vector<uint32_t> id;
  m.st = S(0x5a6a34, M_GRASS, .95f);
  for (int j = 0; j <= nz; j++)
    for (int i = 0; i <= nx; i++) {
      float x = lerp(x0, x1, (float)i / nx), z = lerp(z0, z1, (float)j / nz), xs = clampf(x, PARK_X0 + .01f, PARK_X1 - .01f), zs = std::min(z, PARK_Z1 - .01f);
      bool low = nr && ((ra.at(xs - .7f, zs - .7f) | ra.at(xs + .7f, zs - .7f) | ra.at(xs - .7f, zs + .7f) | ra.at(xs + .7f, zs + .7f)) & (PATH | ROAD));
      id.push_back(m.vert({x, terrainY(xs, zs) - (low ? .03f : nr ? 0 : .12f), z}, terrainN(xs, zs), {x, z}));
    }
  for (int j = 0; j < nz; j++)
    for (int i = 0; i < nx; i++) {
      uint32_t a = id[j * (nx + 1) + i], b = a + 1, c = a + nx + 1;
      m.tri(a, c, c + 1);
      m.tri(a, c + 1, b);
    }
  auto skirt = [&](uint32_t a, uint32_t b) {
    vec3 p = m.out->v[a].p, q = m.out->v[b].p, d{0, -1.2f, 0}, n = m.out->v[a].n;
    uint32_t i = m.vert(p, n, {p.x, p.z});
    m.vert(q, n, {q.x, q.z});
    m.vert(q + d, n, {q.x, q.z});
    m.vert(p + d, n, {p.x, p.z});
    m.tri(i, i + 1, i + 2);
    m.tri(i, i + 2, i + 3);
  };
  for (int i = 0, e = nz * (nx + 1); i < nx; i++) {
    skirt(id[i + 1], id[i]);
    skirt(id[e + i], id[e + i + 1]);
  }
  for (int j = 0, w = nx + 1; j < nz; j++) {
    skirt(id[j * w], id[(j + 1) * w]);
    skirt(id[(j + 1) * w + nx], id[j * w + nx]);
  }  // hides the seam between near and far tiles
  if (dist2(POND) < 1) {
    m.st = S(0x31473c, M_RIVER, .05f, 0, .15f);
    int n = nr ? 48 : 16;
    for (int i = 0; i < n; i++) {
      float a = TAU * i / n, b = TAU * (i + 1) / n;
      uint32_t v = m.vert({POND.x, POND_Y, POND.y}, {0, 1, 0}, POND);
      for (float t : {a, b}) m.vert({POND.x + cosf(t) * 46, POND_Y, POND.y + sinf(t) * 46}, {0, 1, 0}, {POND.x + cosf(t) * 46, POND.y + sinf(t) * 46});
      m.tri(v, v + 2, v + 1);
    }
  }
}

void Kit::East::strips() {
  for (auto &w : ways()) {
    int nx = nr ? std::max(2, (int)ceilf(w.w / 1.9f)) : 1, step = nr ? 1 : 4, n = (int)w.p.size();
    auto side = [&](int i) {
      vec2 a = w.p[std::max(0, i - 1)], b = w.p[std::min(n - 1, i + 1)];
      if (n > 200 && (i == 0 || i == n - 1)) {
        a = w.p[n - 2];
        b = w.p[1];
      }
      vec2 d = norm(b - a);
      return vec2{-d.y, d.x};
    };
    const float lift = nr ? (w.road ? .012f : .006f) : .10f;
    Finish f = w.road ? S(0x45444a, M_ASPHALT, .9f) : w.w > 9 ? S(0x8d857a, M_PAVER, .8f) : S(0x77726a, M_ASPHALT, .9f);
    for (int i = 0; i + 1 < n; i += step) {
      int j = std::min(n - 1, i + step);
      vec2 a = w.p[i], b = w.p[j], c = (a + b) * .5f;
      if (!in(c.x, c.y)) continue;
      vec2 sa = side(i), sb = side(j);
      auto row = [&](float t, float up, float out = 0) {
        vec2 p = a + sa * t, q = b + sb * t;
        float dn = nr ? up : .10f;
        uint32_t v = m.vert(on(p.x, p.y, dn), out != 0 ? vec3{sa.x, 0, sa.y} * out : terrainN(p.x, p.y), {p.x + dn, p.y + dn});
        m.vert(on(q.x, q.y, dn), out != 0 ? vec3{sb.x, 0, sb.y} * out : terrainN(q.x, q.y), {q.x + dn, q.y + dn});
        return v;
      };
      m.st = f;
      uint32_t v = 0;
      for (int s = 0; s <= nx; s++) {
        uint32_t u = row((s / (float)nx - .5f) * w.w, lift);
        if (s) {
          m.tri(v, v + 1, u + 1);
          m.tri(v, u + 1, u);
        }
        v = u;
      }
      if (!nr) continue;
      m.st = S(0x8a8578, M_STONE, .9f, 0, 1);
      for (float e : {-.5f, .5f}) {
        float o = w.w * e, o2 = o + (e < 0 ? -.16f : .16f);
        vec2 out = a + sa * (o + e * 1.4f), at = a + sa * o;
        if (raster().at(out.x, out.y) & (PATH | ROAD) || built(at.x, at.y)) continue;
        uint32_t x1 = row(o, lift + .015f), x2 = row(o2, lift + .015f), x3 = row(o2, lift + .015f, e * 2), x4 = row(o2, -.10f, e * 2);
        auto band = [&](uint32_t p, uint32_t q) {
          if (e < 0) std::swap(p, q);
          m.tri(p, p + 1, q + 1);
          m.tri(p, q + 1, q);
        };
        band(x1, x2);
        band(x3, x4);
      }  // stone edging
      if (w.road && w.w > 7) {
        m.st = S(0xd8d4c4, M_PAINT, .7f);
        for (float o : {-1.3f, 3.35f}) {
          uint32_t x1 = row(o, lift + .012f), x2 = row(o + .13f, lift + .012f);
          m.tri(x1, x1 + 1, x2 + 1);
          m.tri(x1, x2 + 1, x2);
        }
        if (i % 14 < 2) {
          uint32_t x1 = row(1.0f, lift + .012f), x2 = row(1.12f, lift + .012f);
          m.tri(x1, x1 + 1, x2 + 1);
          m.tri(x1, x2 + 1, x2);
        }
      }
    }
    if (nr)
      for (int i = 5; i + 5 < n; i += w.road ? 13 : 9) {
        vec2 s = side(i), p = w.p[i] + s * (w.w * .5f + .7f);
        bool alt = (i / 9) & 1;
        if (!w.road && alt) p = w.p[i] - s * (w.w * .5f + .7f);
        if (!in(p.x, p.y) || raster().at(p.x, p.y) & (PATH | ROAD) || built(p.x, p.y)) continue;
        lantern(on(p.x, p.y), 3.7f);
        if (w.road) continue;
        vec2 q = w.p[std::min(n - 1, i + 1)] + s * ((alt ? -1 : 1) * (w.w * .5f + .55f));
        if (!(raster().at(q.x, q.y) & (PATH | ROAD))) k.prop(PR_BENCH, on(q.x, q.y), atan2f(s.y, s.x) + (alt ? -PI / 2 : PI / 2) + PI);
      }
  }
}

bool Kit::East::built(float x, float z) {
  auto b = [&](float x0, float x1, float z0, float z1) { return x > x0 && x < x1 && z > z0 && z < z1; };
  return b(500, 586, -1174, -1138) || b(522, 562, -1246, -1170) || b(740, 779, -1140, -1090) || b(509, 556, -1022, -988) || len(vec2{x, z} - POND) < 47 ||
         len(vec2{x, z} - vec2{334, -1216}) < 6.6f || len(vec2{x, z} - vec2{768, -937}) < 12.5f || len(vec2{x, z} - vec2{287, -936}) < 11 ||
         len(vec2{x, z} - vec2{640, -1110}) < 11;
}

// ---- trees ----
void Kit::East::bigTree(float x, float z, float h, unsigned leaf, int seed, int kind) {
  Rng r(seed);
  vec3 b = on(x, z);
  float R0 = kind == 1 ? h * .34f : kind == 2 ? h * .2f : h * .30f;
  vec3 c = b + vec3{0, h * (kind == 1 ? .72f : .64f), 0}, e{R0, h * (kind == 1 ? .25f : .33f), R0};
  if (!nr) {
    if (kind == 2) {
      m.st = S(leaf, M_LEAF, .9f, 0, 1);
      m.cyl(b + vec3{0, h * .1f, 0}, b + vec3{0, h, 0}, R0, .1f, 5, false);
      return;
    }
    m.st = S(0x51443a, M_WOOD, .95f, 0, 1);
    m.cyl(b, b + vec3{0, h * .5f, 0}, h * .03f, h * .02f, 3, false);
    m.crown(c, e, rgb(leaf), (float)seed);
    return;
  }
  m.st = S(kind == 2 ? 0x4a3424 : 0x51443a, M_WOOD, .95f, 0, 1);
  float rt = h * .027f;
  vec3 lean{r.r(-.05f, .05f) * h, 0, r.r(-.05f, .05f) * h}, t1 = b + vec3{0, h * .38f, 0} + lean;
  m.cyl(b - vec3{0, .3f, 0}, b + vec3{0, .5f, 0} + lean * .05f, rt * 1.7f, rt * 1.05f, 8, false);
  m.cyl(b + vec3{0, .5f, 0} + lean * .05f, t1, rt * 1.05f, rt * .8f, 8, false);
  if (kind == 2) {
    m.cyl(t1, b + vec3{0, h * .98f, 0}, rt * .8f, .02f, 5, false);
    for (int i = 0; i < 8; i++) {
      float t = i / 8.f, w = R0 * (1 - t) * r.r(.92f, 1.1f) + .25f;
      vec3 q = b + vec3{0, h * (.13f + .80f * t), 0};
      m.st = S(rgb(leaf) * r.r(.75f, 1.15f), M_LEAF, .9f, 0, 1);
      uint32_t v0 = (uint32_t)m.out->v.size();
      m.cyl(q, q + vec3{0, h * .20f, 0}, w, .10f, 9, false);
      m.cyl(q + vec3{0, h * .02f, 0}, q + vec3{0, h * .17f, 0}, w * .8f, .06f, 9, false);
      for (size_t v = v0; v < m.out->v.size(); v++) m.out->v[v].uv = m.out->v[v].uv * 1.7f;
    }
    leaves(b + vec3{0, h * .35f, 0}, {R0 * .85f, h * .22f, R0 * .85f}, 22, .5f, leaf, r);
  } else {
    int n = kind == 1 ? 6 : 5;
    for (int i = 0; i < n; i++) {
      float a = TAU * i / n + r.r(-.4f, .4f), q = r.r(.45f, .75f);
      vec3 t2 = lerp(t1, c, r.r(.2f, .5f)) + vec3{cosf(a) * R0 * q * .6f, 0, sinf(a) * R0 * q * .6f},
           t3 = c + vec3{cosf(a) * R0 * q, e.y * r.r(.0f, .5f), sinf(a) * R0 * q};
      m.cyl(t1 - vec3{0, h * .04f * (i & 1), 0}, t2, rt * .5f, rt * .32f, 5, false);
      m.cyl(t2, t3, rt * .32f, rt * .1f, 4, false);
    }
    leaves(c, e, 92, h * .066f, leaf, r);
    leaves(c + vec3{0, e.y * .1f, 0}, e * .70f, 34, h * .075f, leaf, r);
  }
  k.solid(SOL_CYL, b, {rt * 1.15f, 0, rt * 1.15f}, 0, b.y - .5f, b.y + h * .5f, b.y + h * .5f, SF_WOOD);
  if (kind != 2 && r.chance(.75f)) litter(x + r.r(-1.5f, 1.5f), z + r.r(-1.5f, 1.5f), R0 * .85f, leaf, r);
}

void Kit::East::litter(float x, float z, float s, unsigned c, Rng &r) {
  int n = (int)(s * 9);
  for (int i = 0; i < n; i++) {
    float a = r.r(0, TAU), q = s * 1.35f * r.f(), px = x + cosf(a) * q, pz = z + sinf(a) * q, e = r.r(.22f, .42f), t = r.r(0, TAU);
    if (built(px, pz) || !inPark(px, pz)) continue;
    vec3 nn = terrainN(px, pz), u = norm(cross(nn, vec3{cosf(t), 0, sinf(t)})) * e, w = cross(norm(u), nn) * e, p = on(px, pz, .03f + .004f * (i & 3));
    m.st = S(rgb(c) * r.r(.62f, .95f), M_LEAF, .9f, 0, .25f);
    vec2 o{(float)r.i(9), (float)r.i(9)};
    uint32_t v = m.vert(p - u - w, nn, o);
    m.vert(p + u - w, nn, {o.x + 1, o.y});
    m.vert(p + u + w, nn, {o.x + 1, o.y + 1});
    m.vert(p - u + w, nn, {o.x, o.y + 1});
    m.tri(v, v + 1, v + 2);
    m.tri(v, v + 2, v + 3);
  }
}

unsigned Kit::East::autumn(Rng &r, float x, float z) {
  static const unsigned c[] = {0xd8a02a, 0xc8702a, 0xa83c26, 0xe0b63e, 0x8f8a2c, 0x64802e, 0xc05a24, 0x567a2c};
  float t = .5f + .5f * sinf(x * .021f + 1) * sinf(z * .026f);
  return c[(int)(t * 5.9f + r.r(0, 2.99f)) % 8];
}

void Kit::East::woods() {
  const Raster &ra = raster();
  const float g = 10.5f;
  for (int j = (int)floorf(cell.z / g); j <= (int)floorf(cell.w / g); j++)
    for (int i = (int)floorf(cell.x / g); i <= (int)floorf(cell.y / g); i++) {
      Rng r((unsigned)i * 73856093u ^ (unsigned)j * 19349663u);
      float x = (i + r.r(.1f, .9f)) * g, z = (j + r.r(.1f, .9f)) * g;
      if (!in(x, z) || !inPark(x, z) || x < PARK_X0 + 2.5f || x > PARK_X1 - 2.5f || z > PARK_Z1 - 2.5f || ra.at(x, z) & (PATH | ROAD | KEEP) || z < -1402)
        continue;
      if (len(vec2{x, z} - POND) < 49 || lawn(x, z) < 1) continue;
      bool rk = false;
      for (vec4 q : rocks()) rk |= len(vec2{x - q.x, z - q.y}) < q.z;
      if (rk) continue;
      float d = .5f + .5f * sinf(x * .033f + 2) * sinf(z * .039f + .5f);
      if (!r.chance(lerp(.42f, 1.f, d))) continue;
      int kind = r.chance(.07f) ? 2 : r.chance(.15f) ? 1 : 0;
      bigTree(x, z, kind == 2 ? r.r(9, 14) : r.r(9, 15), kind == 2 ? 0x34502c : autumn(r, x, z), r.i(1 << 20), kind);
    }
  for (int s : {-1, 1})
    for (int row = 0; row < 2; row++)
      for (int i = 0; i < 9; i++) {
        float x = 544 + s * (7.4f + row * 6.5f), z = -1066 - i * 8.6f - row * 4.3f;
        if (z < -1136 || !in(x, z) || (ra.at(x, z - 1) | ra.at(x, z + 1)) & PATH) continue;
        Rng r(i * 31 + row * 7 + s);
        bigTree(x, z, r.r(14, 16.5f), r.chance(.7f) ? 0xe0b030 : 0xc88a2a, 900 + i * 4 + row * 2 + s, 1);
        if (nr && !row && !((raster().at(544 + s * 6.6f, z + 5.2f) | raster().at(544 + s * 6.6f, z + 3.4f)) & PATH)) {
          float bx = x - s * 1.5f;
          k.prop(PR_BENCH, on(bx, z + 4.3f), s > 0 ? PI / 2 : -PI / 2);
        }
      }
  if (nr) {
    Rng r((unsigned)(cell.x * 7 + cell.z));
    for (int i = 0; i < 26; i++) {
      float x = r.r(cell.x, cell.y), z = r.r(cell.z, cell.w);
      if (!inPark(x, z) || ra.at(x, z) & (PATH | ROAD) || built(x, z) || lawn(x, z) < .8f) continue;
      litter(x, z, r.r(1.4f, 2.8f), autumn(r, x, z), r);
    }
  }
}

// ---- schist ----
void Kit::East::outcrop(vec4 q, int seed) {
  Rng r(seed);
  float lo = 1e9f;
  for (int i = 0; i < 8; i++) lo = std::min(lo, gy(q.x + cosf(i * .785f) * q.z, q.y + sinf(i * .785f) * q.z));
  float y = gy(q.x, q.y);
  vec2 c{q.x, q.y}, dr{r.r(-.16f, .16f) * q.z, r.r(-.16f, .16f) * q.z};
  float ph = r.r(0, 6);
  int n = q.w > 2 ? 4 : 3;
  Finish f = S(0x7a766e, M_ROCK, .9f);
  for (int l = 0; l < n; l++) {
    float R = q.z * (1 - .21f * l), t = y + q.w * (l + 1) / n - (l ? 0 : .1f);
    Poly p;
    for (int i = 0; i < 6; i++) {
      float a = ph - TAU * i / 6 + r.r(-.22f, .22f), e = R * r.r(.72f, 1.02f);
      p.push_back({c.x + cosf(a) * e * 1.2f, c.y + sinf(a) * e * .82f});
    }
    c = c + dr;
    Poly in;
    vec2 m0{0, 0};
    for (vec2 v : p) m0 = m0 + v * (1 / 6.f);
    for (vec2 v : p) in.push_back(mid(v, m0, .10f));
    m.st = f;
    for (int i = 0; i < 6; i++) {
      vec2 a = p[i], b = p[(i + 1) % 6], a2 = in[i], b2 = in[(i + 1) % 6];
      float y0 = l ? t - q.w / n - .4f : lo - 1;
      m.quad({a.x, y0, a.y}, {b.x, y0, b.y}, {b.x, t - .16f, b.y}, {a.x, t - .16f, a.y});
      m.quad({a.x, t - .16f, a.y}, {b.x, t - .16f, b.y}, {b2.x, t, b2.y}, {a2.x, t, a2.y});
    }
    lid(in, t, f);
    if (nr) k.solidPoly(p, lo - 1, t - .02f, SF_CONCRETE);
  }
}

void Kit::East::launchRock() {
  const vec3 c = on(506, -958);
  const float L = 7, w = 3.2f, h = 2.3f;
  float y0 = gy(499, -958) - .02f;
  Finish f = S(0x7a766e, M_ROCK, .9f);
  if (nr) k.solid(SOL_WEDGE, c, {L, 0, w}, 0, y0 - 1, y0, y0 + h, SF_CONCRETE);
  m.st = f;
  auto P = [&](float u, float v, float d) { return vec3{c.x + u, y0 + h * (u + L) / (2 * L) - d, c.z + v}; };
  m.quad(P(-L, w, 0), P(L, w, 0), P(L, -w, 0), P(-L, -w, 0));
  Rng r(4);
  vec3 pa[2], pb[2];
  const int n = 9;
  for (int s = 0; s < 2; s++) {
    float e = s ? w : -w;
    for (int i = 0; i <= n; i++) {
      float u = lerp(-L, L, (float)i / n), o = r.r(.5f, 1.4f) * (s ? 1 : -1);
      vec3 a = P(u, e, 0), b{c.x + u, gy(c.x + u, c.z + e + o) - .3f, c.z + e + o};
      if (i) m.quad(pa[s], a, b, pb[s]);
      pa[s] = a;
      pb[s] = b;
    }
  }
  m.quad(P(L, -w, 0), P(L, w, 0), pb[1], pb[0]);
}
