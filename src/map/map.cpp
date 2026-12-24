#include "map/map.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

float bridgeY(float x) {
  if (x > BR_X0) return 0;
  if (x < BR_X2) return NJ_Y;
  if (x > BR_X1) {
    float u = (BR_X0 - x) / (BR_X0 - BR_X1);
    float e = .10f;
    float s = 1 / (1 - e);
    return BR_Y1 * (u < e ? s * u * u / (2 * e) : s * (u - e * .5f)) * (1 / (s * (1 - e * .5f)));
  }  // eases off the street, then a steady climb
  float u = (BR_X1 - x) / (BR_X1 - BR_X2), a = BR_Y1, b = NJ_Y, c = BR_YM;
  return lerp(a, b, u) + 4 * u * (1 - u) * (c - (a + b) * .5f);
}

// Points every step metres along straight runs and arcs; pitch(s) gives the slope at each distance, and heights are scaled so the path ends at y1.
struct Tracer {
  std::vector<vec3> p;
  vec2 at;
  float dir;  // dir: heading, 0 = +x, turning right increases it
  Tracer(vec2 o, float d) : at(o), dir(d) { p.push_back({o.x, 0, o.y}); }
  Tracer &run(float L, float step = 4) {
    int n = std::max(1, (int)(L / step));
    for (int i = 0; i < n; i++) {
      at = at + vec2{cosf(dir), sinf(dir)} * (L / n);
      p.push_back({at.x, 0, at.y});
    }
    return *this;
  }
  Tracer &turn(float ang, float r, float step = 3) {
    int n = std::max(2, (int)(fabsf(ang) * r / step));
    for (int i = 0; i < n; i++) {
      float a = ang / n;
      dir += a * .5f;
      at = at + vec2{cosf(dir), sinf(dir)} * (2 * r * sinf(fabsf(a) * .5f));
      dir += a * .5f;
      p.push_back({at.x, 0, at.y});
    }
    return *this;
  }
  std::vector<vec3> climb(float y0, float y1, const std::function<float(vec3, float)> &pitch) {
    std::vector<float> h(p.size(), 0);
    float s = 0;
    for (size_t i = 1; i < p.size(); i++) {
      float L = len(p[i] - p[i - 1]);
      s += L;
      h[i] = h[i - 1] + L * pitch((p[i] + p[i - 1]) * .5f, s);
    }
    for (size_t i = 0; i < p.size(); i++) p[i].y = y0 + (y1 - y0) * h[i] / h.back();
    return p;
  }
};
const std::vector<vec3> &cliffRoad() {
  static const std::vector<vec3> p = [] {
    Tracer t({-1420, 200}, 0);
    t.run(30).turn(-PI / 2, 24).run(124).turn(PI, 12, 2).run(98).turn(-PI, 12, 2).run(172).turn(PI / 2, 18);
    t.p.back() = {-1300, 0, -40};
    return t.climb(NJ_Y, NJ_LOW, [](vec3 q, float) {
      bool hair = q.z < 54 && q.x < -1341, hair2 = q.z > 148 && q.x > -1343 && q.x < -1317;
      return q.x < -1376 ? 0.f : hair || hair2 ? .040f : q.x < -1330 ? .104f * smooth(200, 180, q.z) + .02f : q.z > 10 ? .070f : q.z > -10 ? .03f : 0.f;
    });
  }();
  return p;
}

const std::vector<vec3> &rampUp() {
  static const std::vector<vec3> p = [] {
    Tracer t({RAMP_FOOT.x, RAMP_FOOT.z}, PI);
    t.run(30).turn(PI / 2, 26).run(RAMP_FOOT.z - 26 - RAMP_FORK.z);
    return t.climb(0, RAMP_FORK.y, [](vec3 q, float s) { return smooth(26, 50, s) * smooth(RAMP_FORK.z + 12, RAMP_FORK.z + 38, q.z); });
  }();
  return p;
}

std::vector<vec3> bend(vec2 a, vec2 ta, vec2 tb, vec2 b) {
  std::vector<vec3> o;
  for (int i = 0; i <= 34; i++) {
    float t = i / 34.f, u = 1 - t;
    vec2 q = a * (u * u * u) + ta * (3 * u * u * t) + tb * (3 * u * t * t) + b * (t * t * t);
    o.push_back({q.x, 0, q.y});
  }
  return o;
}

std::vector<vec3> hang(std::vector<vec3> v, float y, float level) {
  const float R_ = BR_HW + 4;
  bool front = fabsf(v[0].z - BR_Z) < R_;
  if (!front) std::reverse(v.begin(), v.end());
  std::vector<float> d(v.size(), 0);
  size_t k = 0;
  for (size_t i = 1; i < v.size(); i++) {
    d[i] = d[i - 1] + len(flat(v[i] - v[i - 1]));
    if (!k && fabsf(v[i].z - BR_Z) > R_) k = i;
  }
  float y0 = bridgeY(v[k].x), L = d.back() - d[k] - level;
  for (size_t i = 0; i < v.size(); i++) {
    float t = sat((d[i] - d[k]) / L), e = .10f;
    float s = 1 / (1 - e), c = t < e ? s * t * t / (2 * e) : t > 1 - e ? 1 - s * (1 - t) * (1 - t) / (2 * e) : s * (t - e * .5f);
    v[i].y = i <= k ? bridgeY(v[i].x) : lerp(y0, y, c);
  }
  if (!front) std::reverse(v.begin(), v.end());
  return v;
}

const std::vector<vec3> &rampOn() {
  static const std::vector<vec3> p = [] {
    std::vector<vec3> v;
    const float r = 30, z = -782;
    v.push_back({-493, 0, -776});
    for (int i = 0; i < 16; i++) {
      float a = PI / 2 * i / 16;
      v.push_back({-493 - r + r * cosf(a), 0, z - r * sinf(a)});
    }
    auto w = bend({-493 - r, z - r}, {-568, z - r}, {-564, -784}, {BR_JOIN.x, BR_JOIN.z});
    v.insert(v.end(), w.begin(), w.end());
    v = hang(v, RAMP_FORK.y, 0);
    std::vector<vec3> o;
    for (int i = 0; i < 28; i++) o.push_back({-493, RAMP_FORK.y, lerp(RAMP_FORK.z, -776, i / 28.f)});
    o.insert(o.end(), v.begin(), v.end());
    return o;
  }();
  return p;
}

float landNoise(float x, float z) {
  int i = (int)floorf(x), j = (int)floorf(z);
  float u = x - i, v = z - j;
  u = u * u * (3 - 2 * u);
  v = v * v * (3 - 2 * v);
  auto h = [](int a, int b) {
    uint32_t q = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    q = (q ^ (q >> 13)) * 1274126177u;
    return ((q ^ (q >> 16)) & 0xffff) / 65535.f;
  };
  return lerp(lerp(h(i, j), h(i + 1, j), u), lerp(h(i, j + 1), h(i + 1, j + 1), u), v);
}

static float talusTop(float z) { return 16 + 9 * landNoise(z * .017f, 11.7f); }  // where the bare columns end and the fallen rock begins
const Course &njCourse() {
  static const Course c = [] {
    Course c;
    Tracer t({-1770, 700}, 0);  // start straight along the south wall, then switchbacks north and home down the west side
    t.run(120, .5f)
        .turn(-PI, 17, .5f)
        .run(96, .5f)
        .turn(PI, 16, .5f)
        .run(112, .5f)
        .turn(-PI, 17, .5f)
        .run(92, .5f)
        .turn(PI, 16, .5f)
        .run(96, .5f)
        .turn(-PI / 2, 15, .5f)
        .run(16, .5f)
        .turn(-PI / 2, 15, .5f)
        .run(137, .5f)
        .turn(-PI / 2, 15, .5f);
    float gap = t.at.y;
    t.run(std::max(1.f, 685 - gap), .5f).turn(-PI / 2, 15, .5f);
    c.p = t.p;
    c.len = c.p.size() * .5f;
    auto bump = [&](float s0, float up, float top, float down, float h, float dy = 0) {
      for (size_t i = 0; i < c.p.size(); i++) {
        float s = i * .5f - s0;
        if (s < 0 || s > up + top + down) continue;
        c.p[i].y += (s < up ? h * powf(s / up, 1.35f) : s < up + top ? h : h * (1 - smooth(0, 1, (s - up - top) / down))) + (s > up && s < up + top ? dy : 0);
      }
    };
    bump(34, 11, 9, 13, 2.6f);
    bump(74, 9, .5f, 6, 2.2f);
    bump(92, 6, .5f, 11, 2.0f);                                       // tabletop, then a double
    for (int k = 0; k < 11; k++) bump(196 + k * 6.f, 3, 0, 3, .75f);  // whoops
    bump(322, 12, 14, 14, 3.4f);
    bump(372, 8, .5f, 6, 1.9f);
    for (int k = 0; k < 3; k++) bump(492 + k * 19.f, 7, 1, 8, 1.6f);
    bump(640, 13, 10, 15, 3.8f);
    bump(700, 8, .5f, 7, 1.7f);
    bump(800, 9, .5f, 7, 2.4f);
    bump(819, 7, .5f, 12, 2.2f);
    for (int k = 0; k < 7; k++) bump(852 + k * 6.f, 3, 0, 3, .7f);
    for (float g = 6; g < c.len; g += 62) {
      vec3 q = c.p[(size_t)(g * 2)];
      c.gate.push_back({q.x, q.z});
    }
    return c;
  }();
  return c;
}

float NjLand::tri(const std::vector<float> &g, int nx, int nz, float u, float v) {
  int i = std::max(0, std::min(nx - 2, (int)floorf(u))), j = std::max(0, std::min(nz - 2, (int)floorf(v)));
  u = sat(u - i);
  v = sat(v - j);
  float a = g[j * nx + i], b = g[j * nx + i + 1], c = g[(j + 1) * nx + i], d = g[(j + 1) * nx + i + 1];
  return u > v ? a + (b - a) * u + (d - b) * v : a + (d - c) * u + (c - a) * v;
}

float NjLand::talus(float x, float z) {
  float t = x - brink(z);
  if (t <= 0) return NJ_Y;
  float T = talusTop(z);
  if (t < 3) return lerp(NJ_Y, T, t / 3);
  float q = sat((t - 3) / (T * 1.35f));
  return NJ_LOW + (T - NJ_LOW) * powf(1 - q, 1.25f) + (1 - q) * sat(q * 8) * 2.2f * (landNoise(x * .22f, z * .22f) - .4f);
}

NjLand::NjLand() {
  const auto &r = cliffRoad();
  size_t n = r.size(), h1 = 0, h2 = 0;
  for (size_t i = 0; i < n; i++) {
    if (r[i].x < -1340 && r[i].z < r[h1].z) h1 = i;
    if (r[i].x > -1343 && r[i].x < -1317 && r[i].z > r[h2].z - (r[h2].x < -1343 ? 1e4f : 0)) h2 = i;
  }
  const float S0 = NJ_HW + 1.7f;  // the level shelf the road needs
  cliff.resize(CX * CZ);
  for (int j = 0; j < CZ; j++)
    for (int i = 0; i < CX; i++) {
      float x = CX0 + i * 2, z = CZ0 + j * 2, y = talus(x, z);
      if (z > -80 && z < 230 && x > brink(z)) {
        float W = 1 / 36.f, H = y * W;
        size_t cut[4] = {0, h1, h2, n - 1};
        for (int k = 0; k < 3; k++) {
          float bd = 1e9f, by = 0;
          for (size_t q = cut[k]; q < cut[k + 1]; q++) {
            vec3 a = r[q], e = r[q + 1] - a;
            float L2 = e.x * e.x + e.z * e.z;
            if (L2 < 1e-6f) continue;
            float t = sat(((x - a.x) * e.x + (z - a.z) * e.z) / L2), dx = x - a.x - e.x * t, dz = z - a.z - e.z * t, d = dx * dx + dz * dz;
            if (d < bd) {
              bd = d;
              by = a.y + e.y * t;
            }
          }
          float d = std::max(0.f, sqrtf(bd) - S0), w = sat(1.4f - d / 40) / (d * d + .0004f);
          W += w;
          H += w * by;
        }
        y = H / W;
      }
      if (x > -1308) y = NJ_LOW;
      cliff[j * CX + i] = y;
    }
  pit.resize(PX * PZ);
  rut.resize(PX * PZ);
  std::vector<float> bd(PX * PZ, 1e9f), by(PX * PZ, 0);
  const auto &c = njCourse();
  for (auto &q : c.p) {
    int a = (int)(q.x - PIT_X0), b = (int)(q.z - PIT_Z0);
    for (int j = std::max(0, b - 9); j <= std::min(PZ - 1, b + 10); j++)
      for (int i = std::max(0, a - 9); i <= std::min(PX - 1, a + 10); i++) {
        float dx = PIT_X0 + i - q.x, dz = PIT_Z0 + j - q.z, d = dx * dx + dz * dz;
        if (d < bd[j * PX + i]) {
          bd[j * PX + i] = d;
          by[j * PX + i] = q.y;
        }
      }
  }
  for (int j = 0; j < PZ; j++)
    for (int i = 0; i < PX; i++) {
      float x = PIT_X0 + i, z = PIT_Z0 + j, w = 5 * landNoise(x * .05f, z * .05f),
            e = std::min(std::min(x - PIT_X0, PIT_X1 - x), std::min(z - PIT_Z0, PIT_Z1 - z)) - w;
      auto face = [](float a) { return smooth(0, 2.2f, a); };  // two benches cut into the rock, then the floor
      float d0 = sqrtf(bd[j * PX + i]);
      rut[j * PX + i] = d0;
      float y = NJ_Y - 7 * face(e - 3) - 7 * face(e - 14);
      float rx = x - (PIT_X0 + 12);
      if (fabsf(rx) < 9 && z < PIT_Z0 + 106) y = lerp(NJ_Y - 14 * smooth(4, 104, z - PIT_Z0), y, smooth(6, 9, fabsf(rx)));  // the haul road down from the north
      if (e > 17) y += .8f * (landNoise(x * .09f, z * .09f) - .5f) * sat((e - 17) / 6);
      float d = d0;
      if (d < 9) {
        float t = PIT_Y + .1f + by[j * PX + i];
        y = lerp(t, y, smooth(4.6f, 8.6f, d));
      }
      pit[j * PX + i] = y;
    }
  for (size_t k = 0; k + 12 < c.p.size(); k += 2) {  // banked walls on the outside of the bends
    vec3 a = c.p[k + 6] - c.p[k], b = c.p[k + 12] - c.p[k + 6];
    float t = cross(flat(a), flat(b)).y;
    if (fabsf(t) < .5f) continue;
    vec3 q = c.p[k + 6], o = norm(vec3{-a.z, 0, a.x}) * (t > 0 ? 1.f : -1.f);
    for (float s = 2; s < 8.5f; s += .5f)
      for (float f = -1; f <= 1; f += .5f) {
        vec3 g = q + o * s + norm(flat(a)) * f;
        int i = (int)roundf(g.x - PIT_X0), j = (int)roundf(g.z - PIT_Z0);
        if (i < 0 || j < 0 || i >= PX || j >= PZ) continue;
        float h = PIT_Y + .1f + q.y + 2.3f * powf(sat((s - 1.6f) / 4.4f), 1.7f) * smooth(8.5f, 7, s);
        pit[j * PX + i] = std::max(pit[j * PX + i], h);
      }
  }
}

float parkHill(float x, float z) {
  float e = std::min(std::min(x - PARK_X0, PARK_X1 - x), std::min(PARK_Z1 - z, z - PARK_Z0 + 60));
  if (e <= 0) return 0;
  float f = smooth(0, 42, e), h = 2.3f + 2.0f * sinf(x * .023f + 1.1f) * sinf(z * .027f) + 1.2f * sinf(x * .049f + z * .033f) + .5f * sinf(x * .11f - z * .09f);
  float d = len(vec2{x, z} - POND);
  return lerp(CURB, h, f) * smooth(POND_R * .8f, POND_R + 26, d) - 1.6f * smooth(POND_R + 2, POND_R - 14, d);
}

float polyArea(const Poly &p) {
  float a = 0;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 q = p[k], r = p[(k + 1) % p.size()];
    a += q.x * r.y - r.x * q.y;
  }
  return a * .5f;
}

Poly clipPoly(const Poly &p, vec2 o, vec2 n) {
  Poly r;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 a = p[k], b = p[(k + 1) % p.size()];
    float da = dot(a - o, n), db = dot(b - o, n);
    if (da >= 0) r.push_back(a);
    if (da * db < 0) r.push_back(a + (b - a) * (da / (da - db)));
  }
  return r;
}

Poly insetPoly(const Poly &p, const std::function<float(vec2)> &d) {
  float s = polyArea(p) > 0 ? 1.f : -1.f;
  Poly r = p;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 a = p[k], e = norm(p[(k + 1) % p.size()] - a), in{-e.y * s, e.x * s};
    r = clipPoly(r, a + in * d(in * -1.f), in);
    if (r.size() < 3) return {};
  }
  return r;
}

int specialAt(int i, int n) {
  if (i == A10 && (n == 46 || n == 47)) return BK_SKATE;
  if ((i == A8 || i == A7) && n >= 42 && n <= 46) return BK_TIMES;
  if (i == A6 && n == 33) return BK_EMPIRE;
  if (i == A7 && n == 34) return BK_HERALD;
  if (i == A8 && n == 33) return BK_GARDEN;
  if (i == A9 && n == 33) return BK_POST;
  if (i == A6 && (n == 40 || n == 41)) return BK_BRYANT;
  if (i == A6 && n >= 48 && n <= 50) return BK_ROCK;
  if (i == A6 && n == 53) return BK_MOMA;
  if (i == A5 && n == 50) return BK_PATRICK;
  if (i == APARK && (n == 42 || n == 43)) return BK_CENTRAL;
  if ((i == AMAD || i == APARK) && n == 45) return BK_HELMSLEY;
  if (i == ALEX && n == 42) return BK_CHRYSLER;
  if (i == ALEX && n == 53) return BK_CITICORP;
  if (i == A6 && n == 58) return BK_PLAZA;
  if (i == A7 && n == 56) return BK_CARNEGIE;
  if (i == A9 && (n == 40 || n == 41)) return BK_PORTAUTH;
  if (i == A12 && n >= 34 && n <= 37) return BK_JAVITS;
  if (i == APARK && (n == 52 || n == 53)) return BK_LEVER;
  if (i == A8 && n == 58) return BK_CIRCLE;
  if (i >= A8 && i <= A6 && n >= 59) return BK_PARK;
  return BK_CITY;
}

int districtAt(vec3 p) {
  if (p.x < NJ_SHORE || onFill(p.x, p.z)) return DS_JERSEY;
  if (fabsf(p.z - BR_Z) < 16 && p.x < BR_X0 && p.y > 4) return DS_BRIDGE;
  if (p.x < SHORE_W || p.x > SHORE_E) return p.x < SHORE_W && p.y > -1 ? DS_PIERS : DS_RIVER;
  if (inPark(p.x, p.z)) return DS_PARK;
  if (p.x < avX(A12) + 14) return DS_PIERS;
  float n = 47 - p.z / ST_P;
  if (n > 59) return DS_UPPER;
  if (p.x < avX(A8)) return n < 41 ? DS_GARMENT : DS_HELLS;
  if (p.x < avX(A6)) return n < 40 ? DS_GARMENT : DS_THEATER;
  if (p.x < avX(APARK)) return DS_MIDTOWN;
  return p.x > avX(A3) && n < 51 && n > 40 ? DS_TURTLE : DS_EAST;
}
