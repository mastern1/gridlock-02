// Kit: New Jersey: the land, the cliff, the quarry and the houses.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "core/math.h"
#include "map/map.h"
#include "render/mesh.h"
#include "world/kit.h"
#include "world/world_types.h"

void Kit::ground_mesh(float x0, float x1, float z0, float z1, int nx, int nz, const std::function<float(float, float)> &h,
                      const std::function<Finish(vec3, vec3)> &tint, const std::function<bool(float, float)> &skip) {
  MB m = mb();
  uint32_t b = (uint32_t)mesh.v.size();
  float dx = (x1 - x0) / nx, dz = (z1 - z0) / nz;
  std::vector<float> g((nx + 1) * (nz + 1));
  for (int j = 0; j <= nz; j++)
    for (int i = 0; i <= nx; i++) g[j * (nx + 1) + i] = h(x0 + i * dx, z0 + j * dz);
  auto G = [&](int i, int j) { return g[std::max(0, std::min(nz, j)) * (nx + 1) + std::max(0, std::min(nx, i))]; };
  for (int j = 0; j <= nz; j++)
    for (int i = 0; i <= nx; i++) {
      vec3 p{x0 + i * dx, G(i, j), z0 + j * dz},
          n = norm(vec3{(G(i - 1, j) - G(i + 1, j)) / (dx * (i > 0 && i < nx ? 2 : 1)), 1, (G(i, j - 1) - G(i, j + 1)) / (dz * (j > 0 && j < nz ? 2 : 1))});
      m.st = tint(p, n);
      m.vert(p, n, fabsf(n.y) > .6f ? vec2{p.x, p.z} : vec2{p.z, p.y});
    }
  for (int j = 0; j < nz; j++)
    for (int i = 0; i < nx; i++) {
      if (skip && skip(x0 + (i + .5f) * dx, z0 + (j + .5f) * dz)) continue;
      uint32_t k = b + j * (nx + 1) + i, w = nx + 1;
      m.tri(k, k + w + 1, k + 1);
      m.tri(k, k + w, k + w + 1);
    }
}

Finish Kit::earth(vec3 p, vec3 n) {
  float q = landNoise(p.x * .11f, p.z * .11f);
  return n.y < .70f   ? S(rgb(0x6e6258) * (.8f + .4f * q), M_ROCK, .95f)
         : n.y < .86f ? S(rgb(0x7a7048) * (.8f + .4f * q), M_GRASS, .95f)
                      : S(rgb(0x687a40) * (.82f + .36f * q), M_GRASS, .95f);
}

Finish Kit::dirt(vec3 p, vec3 n) {
  float q = landNoise(p.x * .15f, p.z * .15f), w = landNoise(p.x * .9f, p.z * .9f);
  int i = (int)(p.x - PIT_X0), j = (int)(p.z - PIT_Z0);
  float r = i >= 0 && j >= 0 && i < NjLand::PX && j < NjLand::PZ ? njLand().rut[j * NjLand::PX + i] : 99;
  if (r < 5.2f && n.y > .5f) return S(lerp(rgb(0x5c4026), rgb(0x7c5a36), smooth(2.6f, 5.2f, r)) * (.86f + .2f * w + .1f * q), M_ROOF, .9f);
  return n.y < .62f && r > 20 ? S(rgb(0x8a7462) * (.75f + .5f * q), M_ROCK, .95f) : S(rgb(0x9e8565) * (.70f + .3f * q + .12f * w), M_ROOF, .95f);
}

void Kit::grass(float x0, float x1, float z0, float z1, float y, unsigned c) {
  if (x1 - x0 < .05f || z1 - z0 < .05f) return;
  MB m = mb();
  m.st = S(c, M_GRASS, .95f);
  for (float x = x0; x < x1 - .01f; x += 45)
    for (float z = z0; z < z1 - .01f; z += 45) {
      float a = std::min(x1, x + 45), b = std::min(z1, z + 45);
      m.quad({x, y, b}, {a, y, b}, {a, y, z}, {x, y, z});
    }
}

void Kit::floor_(const Rect &t, const Rect &r, float y, Finish f) {
  MB m = mb();
  m.st = f;
  float x0 = std::max(r.x0, t.x0), x1 = std::min(r.x1, t.x1), z0 = std::max(r.z0, t.z0), z1 = std::min(r.z1, t.z1);
  for (float x = x0; x < x1 - .01f; x += 45)
    for (float z = z0; z < z1 - .01f; z += 45) {
      float a = std::min(x1, x + 45), b = std::min(z1, z + 45);
      m.quad({x, y, b}, {a, y, b}, {a, y, z}, {x, y, z});
    }
}

void Kit::board(vec3 a, vec3 r, vec3 u, vec4 uv, float emis) {
  sign(a, r, u, uv, emis);
  vec3 n = norm(cross(r, u)) * .1f;
  MB m = mb();
  m.st = S(0x7c8084, M_METAL, .5f);
  m.quad(a + r - n, a - n, a + u - n, a + r + u - n);
  m.quad(a + u, a + r + u, a + r + u - n, a + u - n);
  m.quad(a - n, a, a + u, a + u - n);
  m.quad(a + r, a + r - n, a + r + u - n, a + r + u);
}

void Kit::slabIn(const Rect &t, float x0, float x1, float z0, float z1, float y, Finish top, bool fine, const Rect *bed, Finish soil) {
  float a = std::max(x0, t.x0), b = std::min(x1, t.x1), c = std::max(z0, t.z0), d = std::min(z1, t.z1);
  if (b - a < .01f || d - c < .01f) return;
  MB m = mb();
  float lo = y - .1f, hi = y + CURB;
  if (bed) {
    const Rect &q = *bed;
    floor_(t, q, hi, soil);
    floor_(t, {x0, x1, z0, q.z0}, hi, top);
    floor_(t, {x0, x1, q.z1, z1}, hi, top);
    floor_(t, {x0, q.x0, q.z0, q.z1}, hi, top);
    floor_(t, {q.x1, x1, q.z0, q.z1}, hi, top);
  } else
    floor_(t, {x0, x1, z0, z1}, hi, top);
  m.st = S(0xa8a296, M_STONE, .8f, 0, 1);
  if (a == x0) m.quad({a, lo, c}, {a, lo, d}, {a, hi, d}, {a, hi, c});
  if (b == x1) m.quad({b, lo, d}, {b, lo, c}, {b, hi, c}, {b, hi, d});
  if (c == z0) m.quad({b, lo, c}, {a, lo, c}, {a, hi, c}, {b, hi, c});
  if (d == z1) m.quad({a, lo, d}, {b, lo, d}, {b, hi, d}, {a, hi, d});
  if (fine) solidBox({a, y - .5f, c}, {b, hi, d}, SF_CONCRETE);
}

void Kit::street_(const Rect &t, vec3 a, vec3 b, float hw, const std::vector<float> &gaps, bool fine) {
  bool ew = fabsf(b.x - a.x) > fabsf(b.z - a.z);
  float lo = ew ? std::min(a.x, b.x) : std::min(a.z, b.z), hi = ew ? std::max(a.x, b.x) : std::max(a.z, b.z), c = ew ? a.z : a.x, y = a.y,
        t0 = std::max(lo, ew ? t.x0 : t.z0), t1 = std::min(hi, ew ? t.x1 : t.z1), s0 = std::max(c - hw, ew ? t.z0 : t.x0),
        s1 = std::min(c + hw, ew ? t.z1 : t.x1);
  if (t1 - t0 < .01f || s1 - s0 < .01f) return;
  MB m = mb();
  m.st = S(0x434345, M_ASPHALT, .9f);
  if (ew)
    m.quad({t0, y, s1}, {t1, y, s1}, {t1, y, s0}, {t0, y, s0});
  else
    m.quad({s0, y, t1}, {s1, y, t1}, {s1, y, t0}, {s0, y, t0});
  if (!fine || c < (ew ? t.z0 : t.x0) || c >= (ew ? t.z1 : t.x1)) return;
  auto ln = [&](float o, float q0, float q1, float w, unsigned col) {
    if (q1 - q0 < .05f) return;
    if (ew)
      line(q0, c + o, q1, c + o, w, col, y + .012f);
    else
      line(c + o, q0, c + o, q1, w, col, y + .012f);
  };
  std::vector<float> g = gaps;
  std::sort(g.begin(), g.end());
  float from = lo;
  g.push_back(1e9f);
  for (float q : g) {
    float e = std::min(hi, q - hw - 5.2f), s = std::max(from, t0), f = std::min(e, t1);
    if (hw < 10) {
      ln(-.14f, s, f, .1f, 0xd8a81c);
      ln(.14f, s, f, .1f, 0xd8a81c);
      ln(-hw + .35f, s, f, .09f, 0xe0dccf);
      ln(hw - .35f, s, f, .09f, 0xe0dccf);
    }
    if (q > 1e8f) break;
    for (float sd : {-1.f, 1.f}) {
      float zc = q + sd * (hw + 2.4f);
      if (zc < t0 || zc >= t1 || zc < lo || zc > hi) continue;
      for (float o = -hw + .6f; o < hw; o += 1.15f)
        if (ew)
          line(zc - 1.4f, c + o, zc + 1.4f, c + o, .5f, 0xe0dccf, y + .012f);
        else
          line(c + o, zc - 1.4f, c + o, zc + 1.4f, .5f, 0xe0dccf, y + .012f);
      float st = zc + sd * 2.2f, side = ew ? sd : -sd;
      float u0 = side > 0 ? .3f : -hw + .4f, u1 = side > 0 ? hw - .4f : -.3f;
      if (ew)
        line(st, c + u0, st, c + u1, .35f, 0xe0dccf, y + .012f);
      else
        line(c + u0, st, c + u1, st, .35f, 0xe0dccf, y + .012f);
    }
    from = q + hw + 5.2f;
  }
}

void Kit::utility(vec3 p, float yaw, bool lampOn, int seed) {
  MB m = mb();
  m.X = mAt(p, yaw);
  m.st = S(0x5a4632, M_WOOD, .9f, 0, .8f);
  m.cyl({0, -.3f, 0}, {0, 9.4f, 0}, .17f, .12f, 8);
  m.box({0, 8.6f, 0}, {.06f, .07f, 1.15f});
  m.box({0, 7.7f, 0}, {.05f, .06f, .8f});
  m.st = S(0x8a9a94, M_PLAIN, .4f);
  for (float z : {-1.0f, -.45f, .45f, 1.0f}) m.cyl({0, 8.66f, z}, {0, 8.84f, z}, .04f, .03f, 6);
  if (seed % 4 == 0) {
    m.st = S(0x7a8284, M_METAL, .5f);
    m.cyl({.32f, 6.4f, 0}, {.32f, 7.4f, 0}, .24f, .24f, 12);
  }
  if (lampOn) {
    m.st = S(0x8a9092, M_METAL, .5f);
    m.tube({{0, 6.9f, 0}, {.8f, 7.6f, 0}, {1.9f, 7.8f, 0}}, .035f, 6);
    m.box({2.2f, 7.8f, 0}, {.36f, .07f, .15f});
    m.st = S(0xffd8a0, M_GLOW, .5f, .5f);
    m.box({2.24f, 7.72f, 0}, {.26f, .02f, .1f});
    emit.push_back({6, xform(m.X, {2.24f, 7.7f, 0})});
  }
  solid(SOL_CYL, p, {.17f, 0, .17f}, 0, p.y - .3f, p.y + 9, p.y + 9, SF_WOOD, true);
}

void Kit::poleLine(const Rect &t, vec3 a, vec3 b, float yaw, int seed, const std::vector<float> &gaps) {
  vec3 d = norm(b - a);
  float L = len(b - a), step = 31;
  int n = (int)(L / step);
  vec3 r = yawDir(yaw), s{-r.z, 0, r.x};
  for (int i = 0; i < n; i++) {
    vec3 p = a + d * ((i + .5f) * L / n), q = p + d * (L / n);
    if (!t.has(p.x, p.z)) continue;
    float c = fabsf(d.x) > .5f ? p.x : p.z;
    bool hit = false;
    for (float g : gaps) hit |= fabsf(c - g) < 9;
    if (!hit)
      utility(p, yaw, i % 2 == 0, seed + i);
    else
      continue;
    if (i + 1 < n) {
      float c2 = fabsf(d.x) > .5f ? q.x : q.z;
      bool h2 = false;
      for (float g : gaps) h2 |= fabsf(c2 - g) < 9;
      if (h2) q = q + d * (L / n);
      for (float z : {-1.f, -.45f, .45f, 1.f}) wire(sag(p + s * z + vec3{0, 8.84f, 0}, q + s * z + vec3{0, 8.84f, 0}, .5f, 6), .012f);
      wire(sag(p + vec3{0, 6.6f, 0}, q + vec3{0, 6.6f, 0}, .55f, 6), .03f);
    }
  }
}

// ---- cliff and bank ----
void Kit::columns(const Rect &t, bool fine) {
  float z0 = std::max(t.z0, -1500.f), z1 = std::min(t.z1, 1200.f);
  const float step = fine ? 2.3f : 3.9f;
  for (float z = floorf(z0 / step) * step; z < z1; z += step) {
    if (z < z0) continue;
    if (cliffFace(z) < 6) continue;
    int rows = fine ? 3 : 1;
    for (int k = 0; k < rows; k++) {
      uint32_t hs = (uint32_t)((int)(z * 13.7f) * 7919 + k * 104729);
      Rng r((int)(hs & 0x7fffffff));
      float zc = z + r.r(-.5f, .5f), xb = brink(zc), x = xb + .7f + k * 1.55f + r.r(-.3f, .5f), base = terrainY(x + 1.6f, zc) - 1.5f;
      if (fabsf(zc - BR_Z) < 15 && x > BR_X2 - 6) continue;
      float drop = k == 0 ? r.r(.06f, 1.1f) : k == 1 ? r.r(1.5f, 9) : r.r(8, 18), top = NJ_Y - drop - (r.chance(.10f) ? r.r(1, 5) : 0);
      if (top < base + 1.4f) continue;
      if (hitsRoad(x, zc, 1.9f)) continue;
      float R0 = (fine ? 1.35f : 2.3f) * r.r(.85f, 1.15f), a0 = r.r(0, 1), sh = r.r(.72f, 1.12f);
      vec3 c = rgb(r.chance(.25f) ? 0x7a6250 : 0x6f665e) * sh;
      MB m = mb();
      const int N = fine ? 6 : 4;
      Poly p;
      for (int i = 0; i < N; i++) {
        float a = a0 + TAU * i / N;
        p.push_back({x + cosf(a) * R0, zc + sinf(a) * R0});
      }
      for (int i = 0; i < N; i++) {
        vec2 u = p[i], v = p[(i + 1) % N];
        float mx = (u.x + v.x) * .5f - x;
        if (mx < -R0 * .5f) continue;
        m.st = S(c * (.9f + .2f * r.f()), M_ROCK, .95f);
        m.quad({v.x, base, v.y}, {u.x, base, u.y}, {u.x, top, u.y}, {v.x, top, v.y});
      }
      m.st = k == 0 && r.chance(.8f) ? S(0x687a40, M_GRASS, .95f) : S(c * 1.12f, M_ROCK, .95f);
      uint32_t i0 = 0;
      for (int i = 0; i < N; i++) {
        vec2 u = p[N - 1 - i];
        uint32_t v = m.vert({u.x, top, u.y}, {0, 1, 0}, {u.x, u.y});
        if (!i) i0 = v;
      }
      for (int i = 1; i + 1 < N; i++) m.tri(i0, i0 + i, i0 + i + 1);
      if (fine) solidPoly(p, base, top, SF_CONCRETE);
    }
  }
}

bool Kit::hitsRoad(float x, float z, float r) {
  if (z < -90 || z > 240) return false;
  static const Way w(cliffRoad());
  return w.dist({x, 0, z}) < NJ_HW + r;
}

void Kit::bank(const Rect &t, bool fine) {
  if (t.x1 < NjLand::CX0 || t.x0 > NJ_SHORE) return;
  const float xa = NjLand::CX0, xb = -1308, z0 = t.z0, z1 = t.z1;
  auto H = [](float x, float z) {
    float y = terrainY(std::min(x, -1306.1f), z);
    return hitsRoad(x, z, .6f) ? y - .14f : y;
  };
  const float g0 = NjLand::CZ0 + 2 * floorf((z0 - NjLand::CZ0) * .5f), g1 = NjLand::CZ0 + 2 * ceilf((z1 - NjLand::CZ0) * .5f);
  ground_mesh(
      xa, xb, fine ? g0 : z0, fine ? g1 : z1, fine ? 39 : 13, fine ? (int)roundf((g1 - g0) * .5f) : 15,
      [&](float x, float z) {
        if (x < NJ_TOP + 1 && fabsf(z - BR_Z) < BR_OUT + .3f) return std::min(H(x, z), NJ_Y - .08f);
        return x < NjLand::CX0 + .5f ? NJ_Y : H(x, z);
      },
      earth);
  columns(t, fine);  // under the end of the bridge road
  {
    MB m = mb();
    const float st = fine ? 2.f : 9.f;
    for (float z = std::max(fine ? g0 : z0, -90.f); z < std::min(z1, 240.f) - .01f; z += st) {
      float a = terrainY(-1308.02f, z), b = terrainY(-1308.02f, z + st);
      if (std::max(a, b) < NJ_LOW + .15f) continue;
      m.st = S(0x8a7e70, M_STONE, .95f, 0, .7f);
      m.quad({-1308, NJ_LOW - .2f, z + st}, {-1308, NJ_LOW - .2f, z}, {-1308, a + .05f, z}, {-1308, b + .05f, z + st});
      if (fine) solidBox({-1308.5f, NJ_LOW - 1, z}, {-1308, std::max(a, b) + .05f, z + st}, SF_CONCRETE);
    }
  }  // retaining wall behind River Road
  // cliff road and its walls
  if (t.meets(-1430, -1290, -60, 230)) {
    Way w(cliffRoad());
    size_t n = w.p.size() - 1;
    const Finish st = S(0x8a7e70, M_STONE, .95f, 0, .7f), cp = S(0xa89c8a, M_STONE, .85f, 0, 1);
    std::vector<vec3> rl[2];
    auto flush = [&](int e) {
      if (rl[e].size() > 1) rail(rl[e], SF_CONCRETE, "Cliff Road Wall");
      rl[e].clear();
    };
    for (size_t i = 0; i < n; i++) {
      vec3 a = w.p[i], b = w.p[i + 1], c = (a + b) * .5f;
      if (!t.has(c.x, c.z) || c.x < NJ_AV[0] + NJ_HW || c.x > RIVER_RD - NJ_HW + .5f) {
        flush(0);
        flush(1);
        continue;
      }
      ribbon(w, i, i + 1, -NJ_HW, NJ_HW, .006f, S(0x434345, M_ASPHALT, .9f));
      if (c.x < NjLand::CX0) continue;
      for (int e = 0; e < 2; e++) {
        float s = e ? 1 : -1;
        vec3 q0 = w.off(i, s * (NJ_HW + .55f)), q1 = w.off(i + 1, s * (NJ_HW + .55f)), out = c + (w.s[i] + w.s[i + 1]) * (.5f * s * (NJ_HW + 4.5f));
        float y = terrainY(out.x, out.z);
        if (c.x > -1312 && fabsf(c.z + 40) < 14) {
          if (fine) flush(e);
          continue;
        }
        bool up = y > c.y + 1.2f, dn = y < c.y - .5f;
        float h = up ? std::min(y - c.y + .4f, 3.2f) : dn || w.s[i].y != 0 ? .85f : .3f;
        Way g({q0, q1});
        wall(g, 0, 1, 0, .5f, -1.2f, h, st, cp);
        if (!fine) continue;
        slope(q0, q1, .25f, 1.2f, h, SF_CONCRETE, h < 1, .05f);
        if (h < 1) {
          if (rl[e].empty()) rl[e].push_back(q0 + vec3{0, h + .01f, 0});
          rl[e].push_back(q1 + vec3{0, h + .01f, 0});
        } else
          flush(e);
      }
    }
    flush(0);
    flush(1);
    if (fine) {
      auto in = [&](float s) {
        vec3 c = w.at(s);
        return t.has(c.x, c.z) && c.x > NJ_AV[0] + 12 && c.x < RIVER_RD - 12;
      };
      for (float s = 10; s < w.len_ - 12; s += 6)
        if (in(s) && in(s + 6)) {
          for (float o : {-.14f, .14f}) stripe(w, s, s + 6, o, .1f, 0xd8a81c);
          for (float o : {-6.1f, 6.1f}) stripe(w, s, s + 6, o, .09f, 0xe0dccf);
        }
      for (float s = 46; s < w.len_ - 30; s += 34)
        if (in(s)) {
          vec3 d, c = w.at(s, &d);
          vec3 r = norm(vec3{-d.z, 0, d.x});
          vec3 q = c + r * (NJ_HW + .55f);
          prop(PR_LAMP, {q.x, c.y - .1f, q.z}, atan2f(-r.z, -r.x));
        }
      for (float s : {w.len_ * .30f, w.len_ * .55f})
        if (in(s)) {
          vec3 d, c = w.at(s, &d), r = norm(vec3{-d.z, 0, d.x}), q = c + r * (NJ_HW + .2f);
          MB m = mb();
          m.st = S(0x9aa0a2, M_METAL, .5f);
          m.cyl(q, q + vec3{0, 2.2f, 0}, .035f, .035f, 6);
          vec3 f = norm(flat(d));
          decal(m, q + vec3{0, 2.0f, 0} - f * .06f - r * .55f, r * 1.1f, {0, 1.1f, 0}, tRoad[0]);
        }
    }
  }
  // low bank: river road, its verges and the bulkhead
  float sz0 = z0, sz1 = z1;
  const float R = RIVER_RD;
  MB m = mb();
  auto strip_ = [&](float x0, float x1, float a, float b, Finish f, float y) {
    a = std::max(a, sz0);
    b = std::min(b, sz1);
    if (b - a < .01f) return;
    m.st = f;
    m.quad({x0, y, b}, {x1, y, b}, {x1, y, a}, {x0, y, a});
  };
  const float ZN = -1000, ZS = 560;
  const Finish gr = S(0x687a40, M_GRASS, .95f), pv = S(0xaca496, M_SIDEWALK, .9f);
  street_(t, {R, NJ_LOW, ZN - 7}, {R, NJ_LOW, ZS + 7}, NJ_HW, {-40, ZS}, fine);
  strip_(-1308, NJ_SHORE, -3000, ZN - 7, gr, NJ_LOW);
  strip_(-1308, NJ_SHORE, ZS + 7, 3000, gr, NJ_LOW);
  strip_(-1308, R - NJ_HW, ZN - 7, ZS + 7, gr, NJ_LOW);
  strip_(R + NJ_HW, NJ_SHORE, ZN - 7, YARD_Z0, gr, NJ_LOW - .01f);
  strip_(R + NJ_HW, NJ_SHORE, YARD_Z0, ZS + 7, S(0x4c4c4e, M_ASPHALT, .95f), NJ_LOW);
  slabIn(t, R + NJ_HW, R + NJ_HW + 2.6f, ZN + 8, ZS - 7, NJ_LOW, pv, fine);
  m.st = S(0x6b6154, M_STONE, .95f, 0, .6f);
  if (!onFill(NJ_SHORE + 1, (z0 + z1) * .5f)) {
    float a = z0, b = z1;
    if (a < YARD_Z0 && b > YARD_Z0) b = YARD_Z0;
    m.quad({NJ_SHORE, RIVERBED, b}, {NJ_SHORE, RIVERBED, a}, {NJ_SHORE, NJ_LOW, a}, {NJ_SHORE, NJ_LOW, b});
    if (fine) solidBox({NJ_SHORE - 1.2f, RIVERBED, a}, {NJ_SHORE, NJ_LOW, b}, SF_CONCRETE);
  }
  const vec3 rd{R + 6.5f, NJ_LOW, ZN - 6};
  if (t.has(rd.x, rd.z)) {  // the road's northern end: a turning circle, a rail to sit on and a view of the bridge from below
    m.st = S(0x434345, M_ASPHALT, .9f);
    int n = fine ? 32 : 12;
    for (int i = 0; i < n; i++) {
      float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
      m.quad(rd + yawDir(a) * 13 + vec3{0, .012f, 0}, rd + vec3{0, .012f, 0}, rd + vec3{0, .012f, 0}, rd + yawDir(b) * 13 + vec3{0, .012f, 0});
    }
    if (fine) {
      std::vector<vec3> g;
      for (int i = 0; i <= 16; i++) g.push_back(rd + yawDir(-PI * .82f + PI * .98f * i / 16) * 13.3f);
      Way w(g);
      wall(w, 0, w.p.size() - 1, 0, .2f, -.2f, .42f, S(0x6a5238, M_WOOD, .9f), S(0x7a6248, M_WOOD, .9f));
      for (size_t i = 0; i + 1 < g.size(); i++) slope(g[i], g[i + 1], .1f, .2f, .42f, SF_WOOD, true, .02f);
      for (vec3 &v : g) v.y += .43f;
      rail(g, SF_WOOD, "Dead End Timber");
      prop(PR_BENCH, rd + vec3{8, 0, -15.5f}, -PI / 2);
      prop(PR_LAMP, rd + vec3{0, 0, -14.4f}, PI / 2);
      prop(PR_TRASH, rd + vec3{11, 0, -13.5f}, 0);
      decal(m, {R - 9.2f, NJ_LOW + 2.1f, ZN + 14}, {1.0f, 0, 0}, {0, 1.0f, 0}, tRoad[0]);
      m.st = S(0x9aa0a2, M_METAL, .5f);
      m.cyl({R - 8.7f, NJ_LOW, ZN + 13.9f}, {R - 8.7f, NJ_LOW + 2.2f, ZN + 13.9f}, .035f, .035f, 6);
    }
  }
  for (int i = 0; i < 46; i += fine ? 1 : 3) {
    Rng q(i * 977 + (int)z0 * 5 + 7);
    float x = q.r(-1368, -1313), z = q.r(z0, z1), y = terrainY(x, z);
    if (hitsRoad(x, z, 3.2f) || (y > 12 && terrainN(x, z).y < .5f) || fabsf(z - BR_Z) < 18) continue;
    if (q.chance(.6f))
      grove(x, y - .3f, z, q.r(5, 9), fall(q), i + (int)z, fine);
    else if (fine)
      foliage(m, {x, y + .4f, z}, {1.1f, .6f, 1.1f}, 26, q, .26f);
  }
  if (!fine) {
    for (float z = z0 + 20; z < z1; z += 32)
      if (z > ZN + 24 && z < ZS - 14 && fabsf(z + 26) > 12) {
        Rng q((int)z);
        grove(R - NJ_HW - 2.2f, NJ_LOW, z, 7.5f, fall(q), (int)z & 1023, false);
      }
    return;
  }
  Rng r((int)z0 * 3 + 11);
  for (float z = z0; z < z1; z += 1.5f) {
    if (z > YARD_Z0 - 1 && z < YARD_Z1) continue;
    float s = r.r(.5f, 1.2f);
    m.st = S(rgb(0x7a7268) * r.r(.7f, 1.15f), M_ROCK, .95f);
    m.ball({NJ_SHORE + r.r(.2f, 1.8f), WATER_Y + r.r(-.5f, .9f), z}, {s, s * .7f, s}, 6, 4);
  }  // riprap
  for (float z = ceilf(z0 / 60) * 60; z < z1; z += 60)
    if (z < YARD_Z0 - 4 || z > YARD_Z1 + 4) ladder({NJ_SHORE + 1.6f, WATER_Y, z + 13}, 0, NJ_LOW - WATER_Y);
  for (float z = z0 + 6; z < z1; z += 32)
    if (z > ZN + 10 && z < ZS - 14 && fabsf(z + 40) > 12) {
      prop(PR_LAMP, {R + NJ_HW + .5f, NJ_LOW, z}, PI);
      if (z > ZN + 24) grove(R - NJ_HW - 2.2f, NJ_LOW, z + 14, r.r(6, 9), fall(r), (int)(z * 7) & 1023, true);
    }
}

void Kit::woods(const Rect &t, float x0, float x1, float z0, float z1, float y, float gap, bool fine) {
  if (!t.meets(x0, x1, z0, z1)) return;
  float k = fine ? gap : gap * 1.35f;
  for (float x = x0; x < x1; x += k)
    for (float z = z0; z < z1; z += k) {
      Rng r((int)(x * 31) * 1009 + (int)(z * 17));
      float a = x + r.r(0, k), b = z + r.r(0, k);
      const float wild = landNoise(a * .035f + 7, b * .035f);
      if (!t.has(a, b) || a >= x1 || b >= z1 || inPit(a, b)) continue;
      if (wild < .36f) {
        if (fine) {
          MB m = mb();
          foliage(m, {a, y + .5f, b}, {1.5f, .7f, 1.5f}, 30, r, .24f, .1f);
        }
        continue;
      }
      grove(a, y, b, r.r(5.5f, 9) + wild * 6, fall(r), (int)(a * 3 + b * 5) & 4095, fine);
    }
}

// ---- the quarry with its dirt track ----
void Kit::quarry(const Rect &t, bool fine) {
  float a = std::max(t.x0, PIT_X0), b = std::min(t.x1, PIT_X1), c = std::max(t.z0, PIT_Z0), d = std::min(t.z1, PIT_Z1);
  if (b - a < .5f || d - c < .5f) return;
  float g = fine ? 1.f : 6.f;
  ground_mesh(
      a, b, c, d, std::max(1, (int)roundf((b - a) / g)), std::max(1, (int)roundf((d - c) / g)),
      [](float x, float z) { return njLand().pitY(std::min(x, PIT_X1 - .01f), std::min(z, PIT_Z1 - .01f)); }, dirt);
  if (!fine) return;
  Rng r((int)(a + c * 7));
  MB m = mb();
  const auto &C = njCourse();
  auto nearTrack = [&](float x, float z) {
    float q = 1e9f;
    for (size_t i = 0; i < C.p.size(); i += 4) q = std::min(q, (C.p[i].x - x) * (C.p[i].x - x) + (C.p[i].z - z) * (C.p[i].z - z));
    return sqrtf(q);
  };
  auto Y = [](float x, float z) { return terrainY(x, z); };
  for (size_t i = 0; i < C.gate.size(); i++) {
    vec2 q = C.gate[i];
    if (!t.has(q.x, q.y)) continue;
    size_t k = 0;
    float bd = 1e9f;
    for (size_t j = 0; j < C.p.size(); j++) {
      float e = len(vec2{C.p[j].x, C.p[j].z} - q);
      if (e < bd) {
        bd = e;
        k = j;
      }
    }
    vec3 f = norm(flat(C.p[(k + 2) % C.p.size()] - C.p[k])), s{-f.z, 0, f.x};
    for (float o : {-5.2f, 5.2f}) {
      vec3 p = C.p[k] + s * o;
      p.y = Y(p.x, p.z);
      m.st = S(i ? 0xe8b01a : 0xd8301f, M_PLAIN, .5f);
      m.cyl(p, p + vec3{0, i ? 1.6f : 5.f, 0}, i ? .16f : .1f, i ? .10f : .1f, 10);
      if (!i) solid(SOL_CYL, p, {.1f, 0, .1f}, 0, p.y, p.y + 5, p.y + 5, SF_METAL, true);
    }
    if (!i) {
      vec3 A = C.p[k] - s * 5.2f, B = C.p[k] + s * 5.2f;
      A.y = B.y = PIT_Y + 4.0f;
      roadSignBoard(A, B - A, 1.3f, tRoad[1], .08f);
      roadSignBoard(B + f * .1f, A - B, 1.3f, tRoad[1], .08f);
      m.st = S(0xf0ece2, M_PAINT, .8f);
      for (int u = 0; u < 8; u++)
        for (int v = 0; v < 2; v++)
          if ((u + v) & 1) {
            vec3 o = C.p[k] - s * 4 + s * (float)u + f * (float)v;
            o.y = PIT_Y + .13f;
            m.quad(o, o + s, o + s + f, o + f);
          }
    }
  }
  // tyre walls on the outside of the bends, hay bales, spectators' bank, a start hut and machines
  for (size_t i = 0; i + 40 < C.p.size(); i += 30) {
    vec3 u = norm(flat(C.p[i + 6] - C.p[i])), v = norm(flat(C.p[i + 30] - C.p[i + 24]));
    float tn = cross(u, v).y;
    if (fabsf(tn) < .35f) continue;
    vec3 q = C.p[i + 15], o = norm(vec3{-u.z, 0, u.x} + vec3{-v.z, 0, v.x}) * (tn > 0 ? 9.4f : -9.4f) + q;
    if (!t.has(o.x, o.z) || nearTrack(o.x, o.z) < 7) continue;
    o.y = Y(o.x, o.z);
    float yaw = r.r(0, 3);
    m.X = mAt(o, yaw);
    for (int k = 0; k < 5; k++)
      for (int h = 0; h < 2; h++) {
        m.st = S(h ? 0x1c1c1e : 0x242426, M_RUBBER, .95f);
        m.cyl({(k - 2) * .66f, h * .26f, 0}, {(k - 2) * .66f, h * .26f + .25f, 0}, .33f, .33f, 12);
      }
    m.X = mat4();
    solid(SOL_BOX, o, {1.65f, 0, .34f}, yaw, o.y, o.y + .5f, o.y + .5f, SF_DIRT, true);
  }
  for (int i = 0; i < 90; i++) {
    float x = r.r(a, b), z = r.r(c, d), y = Y(x, z);
    vec3 n = terrainN(x, z);
    if (nearTrack(x, z) < 6.5f || fabsf(x - (PIT_X0 + 12)) < 8) continue;
    float s = r.r(.3f, 1.3f);
    if (n.y > .8f && r.chance(.3f)) {
      foliage(m, {x, y + .3f, z}, {.8f, .5f, .8f}, 20, r, .22f);
      continue;
    }
    m.st = S(rgb(0x8a7462) * r.r(.7f, 1.1f), M_ROCK, .95f);
    m.ball({x, y + s * .2f, z}, {s, s * .7f, s * r.r(.7f, 1.2f)}, 7, 5);
    if (s > .7f) solid(SOL_CYL, {x, 0, z}, {s * .75f, 0, s * .75f}, 0, y - 1, y + s * .7f, y + s * .7f, SF_CONCRETE, true);
  }
  if (t.has(-1700, 556)) digger({-1700, Y(-1700, 556), 556}, .7f);
  if (t.has(-1660, 740)) digger({-1628, Y(-1628, 742), 742}, 3.6f);
}

void Kit::digger(vec3 p, float yaw) {
  MB m = mb();
  m.X = mAt(p, yaw);
  m.st = S(0x24262a, M_RUBBER, .9f);
  for (float z : {-1.25f, 1.25f}) m.roundBox({0, .5f, z}, {2.1f, .5f, .38f}, .3f);
  m.st = S(0xe0a21c, M_CARPAINT, .5f);
  m.box({-.5f, 1.7f, 0}, {1.9f, .7f, 1.3f});
  m.box({.8f, 2.5f, -.75f}, {.75f, .85f, .55f});
  m.st = S(0x24343a, M_METAL, .15f, 0, .8f);
  m.box({.82f, 2.7f, -.75f}, {.77f, .5f, .57f});
  m.st = S(0xe0a21c, M_CARPAINT, .5f);
  strut(m, {1.2f, 1.9f, .4f}, {4.4f, 5.0f, .4f}, .4f, .6f, true);
  strut(m, {4.4f, 5.0f, .4f}, {6.4f, 2.2f, .4f}, .32f, .42f, true);
  m.st = S(0x55585a, M_METAL, .6f);
  plate(m, {6.0f, 1.2f, 1.1f}, {7.2f, 1.6f, 1.1f}, {7.2f, 1.6f, -.3f}, {6.0f, 1.2f, -.3f}, .7f);
  solid(SOL_BOX, p, {2.4f, 0, 1.6f}, yaw, p.y, p.y + 2.4f, p.y + 2.4f, SF_METAL);
}

// ---- Palisade Heights ----  the town on the plateau
void Kit::blk(vec3 lo, vec3 hi, Finish f, bool fine, int surf, int skip) {
  MB m = mb();
  m.st = f;
  m.bbox(lo, hi, skip);
  if (fine) solidBox(lo, hi, surf);
}

void Kit::tinCar(vec3 p, float yaw, int kind, unsigned tint, bool fine) {
  MB m = mb();
  m.X = mAt(p, yaw);
  Finish body = S(tint, M_CARPAINT, .3f);
  if (!fine) {
    m.st = body;
    m.box({0, .72f, 0}, {2.4f, .3f, .9f}, 4);
    m.st = S(0x1a2226, M_METAL, .12f, 0, .85f);
    if (kind == 3)
      m.box({-.6f, 1.45f, 0}, {1.9f, .5f, .84f}, 4);
    else
      m.box({-.3f, 1.2f, 0}, {1.0f, .25f, .74f}, 4);
    return;
  }
  Finish gl = S(0x1a2226, M_METAL, .12f, 0, .85f);
  const bool van = kind == 3;
  const float L = van ? 2.6f : 2.45f, W_ = .92f, wr = van ? .82f : .68f;
  std::vector<vec2> pr =
      van ? std::vector<vec2>{{-L, .5f}, {-L, 1.1f}, {-L + .1f, 2.02f}, {.9f, 2.02f}, {1.7f, 1.2f}, {L, 1.02f}, {L, .45f}}
          : std::vector<vec2>{{-L, .48f}, {-L, .98f}, {-1.55f, 1.02f}, {-.95f, 1.43f}, {.35f, 1.45f}, {1.05f, 1.0f}, {L - .08f, .86f}, {L, .45f}};
  const float belt = van ? 1.2f : 1.0f;
  auto wd = [&](float y) { return y > belt ? lerp(W_, wr, sat((y - belt) / (van ? .8f : .42f))) : y < .6f ? W_ - .05f : W_; };
  for (size_t i = 0; i + 1 < pr.size(); i++) {
    vec2 a = pr[i], b = pr[i + 1];
    float wa = wd(a.y), wb = wd(b.y);
    bool g = van ? i == 3 : i == 2 || i == 4;
    m.st = body;
    m.quad({a.x, a.y, wa}, {b.x, b.y, wb}, {b.x, b.y, -wb}, {a.x, a.y, -wa});
    if (g) {
      m.st = gl;
      vec2 c = a + (b - a) * .12f, d = a + (b - a) * .9f;
      vec2 n = norm(vec2{-(b.y - a.y), b.x - a.x}) * .012f;
      float k = .86f;
      m.quad({c.x + n.x, c.y + n.y, wd(c.y) * k}, {d.x + n.x, d.y + n.y, wd(d.y) * k}, {d.x + n.x, d.y + n.y, -wd(d.y) * k},
             {c.x + n.x, c.y + n.y, -wd(c.y) * k});
    }
  }
  for (float s : {-1.f, 1.f}) {
    m.st = body;
    auto Q = [&](vec2 v) { return vec3{v.x, v.y, s * wd(v.y)}; };
    if (van) {
      m.quad(Q(pr[0]), Q(pr[6]), Q(pr[5]), Q(pr[1]));
      m.quad(Q(pr[1]), Q(pr[4]), Q(pr[3]), Q(pr[2]));
    } else {
      m.quad(Q(pr[0]), Q(pr[7]), Q(pr[6]), Q(pr[1]));
      m.quad(Q(pr[1]), Q(pr[6]), Q(pr[5]), Q(pr[2]));
      m.quad(Q(pr[2]), Q(pr[5]), Q(pr[4]), Q(pr[3]));
    }
    m.st = gl;
    auto P = [&](float x, float y) { return vec3{x, y, s * (wd(y) + .012f)}; };
    if (van)
      m.quad(P(.1f, 1.25f), P(1.5f, 1.25f), P(.95f, 1.85f), P(.1f, 1.85f));
    else
      m.quad(P(-1.35f, 1.05f), P(.88f, 1.05f), P(.3f, 1.37f), P(-.88f, 1.37f));
    if (fine) {
      m.st = body;
      m.quad(P(-.32f, 1.04f) + vec3{0, 0, s * .004f}, P(-.22f, 1.04f) + vec3{0, 0, s * .004f}, P(-.22f, 1.38f) + vec3{0, 0, s * .004f},
             P(-.32f, 1.38f) + vec3{0, 0, s * .004f});
    }
    for (float x : {-1.5f, 1.52f}) {
      m.st = S(0x141416, M_RUBBER, .9f);
      m.cyl({x, .33f, s * (W_ - .2f)}, {x, .33f, s * (W_ + .015f)}, .33f, .33f, fine ? 14 : 6);
      if (fine) {
        m.st = S(0xa8acb0, M_METAL, .35f, 0, .9f);
        m.cyl({x, .33f, s * (W_ + .01f)}, {x, .33f, s * (W_ + .025f)}, .19f, .19f, 10);
      }
    }
    for (float x : {-1.02f, .12f, 1.0f})
      if (!van || x > 0) {
        m.st = S(rgb(tint) * .45f, M_PLAIN, .8f);
        m.box({x, .74f, s * W_}, {.008f, .24f, .004f});
      }
    m.st = S(0x202224, M_PLAIN, .6f);
    m.box({.78f, belt + .06f, s * (W_ + .1f)}, {.07f, .06f, .1f});
    m.st = S(0xf4f0e0, M_PLAIN, .2f);
    m.box({L - .02f, .7f, s * .62f}, {.035f, .07f, .16f});
    m.st = S(0xa01818, M_PLAIN, .3f);
    m.box({-L - .0f, .82f, s * .68f}, {.02f, .07f, .15f});
  }
  m.st = S(0x1a1b1d, M_PLAIN, .9f);
  m.box({0, .3f, 0}, {L - .1f, .16f, W_ - .12f});
  m.st = S(van ? 0x2c2e30 : 0x9a9fa2, M_METAL, .4f, 0, .6f);
  m.box({L + .03f, .5f, 0}, {.07f, .09f, W_ - .04f});
  m.box({-L - .03f, .54f, 0}, {.07f, .09f, W_ - .04f});
  m.st = S(0x15161a, M_PLAIN, .6f);
  m.box({L - .015f, .72f, 0}, {.03f, .08f, .42f});
  m.st = S(0xe8e0c8, M_PLAIN, .6f);
  m.box({-L - .02f, .76f, 0}, {.02f, .075f, .16f});
  if (van) {
    m.st = gl;
    m.quad({-L + .03f, 1.35f, -.62f}, {-L + .03f, 1.35f, .62f}, {-L + .085f, 1.85f, .58f}, {-L + .085f, 1.85f, -.58f});
  }
  if (!fine) return;
  vec3 f = yawDir(yaw);
  if (van) {
    solid(SOL_BOX, p - f * .75f, {1.85f, 0, .9f}, yaw, p.y, p.y + 2.0f, p.y + 2.0f, SF_METAL, true);
    solid(SOL_WEDGE, p + f * 1.4f, {.5f, 0, .85f}, yaw + PI, p.y, p.y + 1.15f, p.y + 2, SF_METAL, true);
  } else {
    solid(SOL_BOX, p, {L, 0, .9f}, yaw, p.y, p.y + .93f, p.y + .93f, SF_METAL, true);
    solid(SOL_BOX, p - f * .3f, {.66f, 0, .7f}, yaw, p.y, p.y + 1.44f, p.y + 1.44f, SF_METAL, true);
  }
}

void Kit::clap(vec3 o, vec3 r, vec3 n, float w, float y0, float y1, unsigned c, bool fine, float gable) {
  MB m = facade(o, r, n);
  m.st = S(c, M_PLAIN, .75f);
  if (!fine) {
    m.quad({0, y0, 0}, {w, y0, 0}, {w, y1, 0}, {0, y1, 0});
    if (gable > 0) m.quad({0, y1, 0}, {w, y1, 0}, {w * .5f, y1 + gable, 0}, {w * .5f, y1 + gable, 0});
    return;
  }
  float h = .22f;
  for (float y = y0; y < y1 + gable - .02f; y += h) {
    float t = std::min(y + h, y1 + gable), a = y > y1 ? w * .5f * (y - y1) / gable : 0, b = t > y1 ? w * .5f * (t - y1) / gable : 0;
    m.quad({a, y, .028f}, {w - a, y, .028f}, {w - b, t, 0}, {b, t, 0});
    m.quad({a, y, 0}, {w - a, y, 0}, {w - a, y, .028f}, {a, y, .028f});
  }
}

void Kit::roof2(MB &m, float x0, float x1, float z0, float z1, float y, float h, bool ridgeX, float ov, Finish f) {
  m.st = f;
  if (ridgeX) {
    float zc = (z0 + z1) * .5f, k = h / (zc - z0) * ov;
    plate(m, {x0 - ov, y - k, z1 + ov}, {x1 + ov, y - k, z1 + ov}, {x1 + ov, y + h, zc}, {x0 - ov, y + h, zc}, .14f);
    plate(m, {x1 + ov, y - k, z0 - ov}, {x0 - ov, y - k, z0 - ov}, {x0 - ov, y + h, zc}, {x1 + ov, y + h, zc}, .14f);
  } else {
    float xc = (x0 + x1) * .5f, k = h / (xc - x0) * ov;
    plate(m, {x1 + ov, y - k, z1 + ov}, {x1 + ov, y - k, z0 - ov}, {xc, y + h, z0 - ov}, {xc, y + h, z1 + ov}, .14f);
    plate(m, {x0 - ov, y - k, z0 - ov}, {x0 - ov, y - k, z1 + ov}, {xc, y + h, z1 + ov}, {xc, y + h, z0 - ov}, .14f);
  }
}

void Kit::house(vec3 p, float yaw, int seed, bool fine) {
  Rng r(seed * 7919 + 13);
  static const unsigned side[] = {0xe8e2d0, 0xc8d2d4, 0xd8cda8, 0xb8c4b0, 0xe0c8b0, 0x9aa8b0, 0xd0d0cc, 0xb09a88, 0x8fa08a, 0xe4dcc4},
                        tr[] = {0xf4f2ea, 0xf4f2ea, 0x3a4a3a, 0x6a2a24, 0x2a3a52}, rf[] = {0x4a4644, 0x5a4a40, 0x3c4246, 0x6a4a3c, 0x54504a};
  const int type = r.i(8);
  const bool brick = type == 1 || type == 5;
  const float w = type == 3 ? 8 : type == 4 ? 11 : r.r(7.4f, 9.2f), d = type == 4 ? 9 : r.r(10, 12.5f), F = 2.9f, b0 = brick ? .5f : r.r(.45f, .9f);
  const int fl = type == 3 ? 3 : type == 4 ? 1 : 2;
  const float h = b0 + fl * F, x0 = -d, z0 = -w * .5f, z1 = w * .5f;
  unsigned wall = brick ? (r.chance(.5f) ? 0x8a4a38 : 0xa06a4c) : side[r.i(10)], trim = tr[r.i(5)], rc = rf[r.i(5)];
  const bool flat_ = brick || type == 3;
  mat4 X = mAt(p, yaw);
  auto Wd = [&](vec3 q) { return xform(X, q); };
  auto Dr = [&](vec3 q) { return xdir(X, q); };
  MB m = mb();
  m.X = X;
  vec3 o[4] = {{0, 0, z1}, {x0, 0, z1}, {x0, 0, z0}, {0, 0, z0}}, rr[4] = {{0, 0, -1}, {1, 0, 0}, {0, 0, 1}, {-1, 0, 0}},
       nn[4] = {{1, 0, 0}, {0, 0, 1}, {-1, 0, 0}, {0, 0, -1}};
  const float wl[4] = {w, d, w, d};
  const float gh = flat_ ? 0 : w * r.r(.34f, .5f);
  const bool ridgeX = type != 2 && type != 4;
  m.st = S(0x9a9488, M_STONE, .9f, 0, .5f);
  m.bbox({x0 + .05f, 0, z0 + .05f}, {-.05f, b0, z1 - .05f}, fine ? 12 : 13);
  const float gz = type == 2 || type == 4 ? d * .32f : gh;
  for (int s = 0; s < 4; s++) {
    bool front = s == 0, gab = !flat_ && (ridgeX ? s % 2 == 0 : s % 2 == 1);
    if (brick) {
      MB q = facade(Wd(o[s]), Dr(rr[s]), Dr(nn[s]));
      q.st = S(wall, M_BRICK, .9f, 0, .6f);
      q.quad({0, b0, 0}, {wl[s], b0, 0}, {wl[s], h, 0}, {0, h, 0});
    } else
      clap(Wd(o[s]), Dr(rr[s]), Dr(nn[s]), wl[s], b0, h, wall, fine, gab ? gz : 0);
    int nx = s % 2 ? (fine ? 3 : 1) : !fine && s == 2 ? 2 : type == 4 ? 4 : 3;
    panes(Wd(o[s] + vec3{0, b0, 0}), Dr(rr[s]), Dr(nn[s]), wl[s], nx, fl, front ? 1.15f : .95f, 1.45f, .85f, F, seed * 3 + s,
          fine ? (brick ? 0xd8d0c0 : trim) : 0);
  }
  if (!brick && fine) {
    m.st = S(0xf4f2ea, M_PLAIN, .6f);
    for (float x : {x0, 0.f})
      for (float z : {z0, z1}) m.box({x, (b0 + h) * .5f, z}, {.09f, (h - b0) * .5f, .09f}, 12);
  }
  if (flat_) {
    m.st = S(0x55504a, M_ROOF, .95f);
    m.quad({x0, h, z1}, {0, h, z1}, {0, h, z0}, {x0, h, z0});
    m.st = S(brick ? 0xc8bfa8 : trim, M_STONE, .8f, 0, 1);
    m.bbox({-.05f, h - .35f, z0 - .1f}, {.32f, h + .45f, z1 + .1f}, fine ? 0 : 4);
    if (fine) {
      m.st = S(brick ? wall : 0x8a8478, brick ? M_BRICK : M_PLAIN, .9f, 0, .6f);
      for (float z : {z0, z1 - .2f}) m.bbox({x0, h, z}, {0, h + .35f, z + .2f}, 4);
    }
  } else {
    if (fine)
      roof2(m, x0, 0, z0, z1, h, gz, ridgeX, .45f, S(rc, M_ROOF, .95f));
    else {
      m.st = S(rc, M_ROOF, .95f);
      const float e = .45f;
      if (ridgeX)
        for (float s : {-1.f, 1.f}) m.quad({x0 - e, h - .2f, s * (z1 + e)}, {e, h - .2f, s * (z1 + e)}, {e, h + gz, 0}, {x0 - e, h + gz, 0});
      else
        for (float s : {-1.f, 1.f})
          m.quad({x0 * .5f + s * (d * .5f + e), h - .2f, z0 - e}, {x0 * .5f + s * (d * .5f + e), h - .2f, z1 + e}, {x0 * .5f, h + gz, z1 + e},
                 {x0 * .5f, h + gz, z0 - e});
    }
    if (fine && type != 4) {
      m.st = S(0x8a4a38, M_BRICK, .9f, 0, .6f);
      m.box({x0 * .62f, h + gz * .7f + .6f, z0 + w * .3f}, {.38f, gz * .3f + .8f, .32f});
    }
  }
  // the entrance: porch, stoop or stacked porches
  const float dz = type == 4 ? 1.2f : (r.chance(.5f) ? z0 + w * .5f / 3 : z1 - w * .5f / 3), pd = brick ? 0 : 2.1f;
  if (type == 0 || type == 6 || type == 7 || type == 3) {
    for (int f = 0; f < (type == 3 ? 3 : 1); f++) {
      float y = b0 + f * F;
      m.st = S(0x8a8478, M_WOOD, .8f, 0, .3f);
      m.bbox({0, y - .18f, z0}, {pd, y, z1}, fine ? 0 : 53);
      m.st = S(trim == 0x3a4a3a ? 0xf4f2ea : trim, M_PLAIN, .6f);
      for (float z : {z0 + .12f, 0.f, z1 - .12f})
        if (fine || z != 0) m.bbox({pd - .22f, y, z - .08f}, {pd - .06f, y + 2.5f, z + .08f}, 12);
      m.st = S(rc, M_ROOF, .95f);
      if (type != 3 || f == 2) m.bbox({-.05f, y + 2.5f, z0 - .15f}, {pd + .2f, y + 2.68f, z1 + .15f}, fine ? 0 : 1);
      if (fine) {
        m.st = S(0xf4f2ea, M_PLAIN, .6f);
        for (float s : {z0, z1}) m.bbox({.05f, y + .82f, s - .03f}, {pd - .1f, y + .9f, s + .03f});
        auto railz = [&](float a, float b) {
          if (b - a < .3f) return;
          m.bbox({pd - .18f, y + .82f, a}, {pd - .1f, y + .9f, b});
          for (float z = a + .1f; z < b; z += .17f) m.bbox({pd - .155f, y + .05f, z}, {pd - .125f, y + .82f, z + .03f}, 12);
          vec3 u = Wd({pd - .14f, y + .91f, a}), v = Wd({pd - .14f, y + .91f, b});
          rail({u, v}, SF_WOOD, "Porch Rail");
          solid(SOL_BOX, (u + v) * .5f, {.05f, 0, (b - a) * .5f}, yaw, p.y + y, p.y + y + .9f, p.y + y + .9f, SF_WOOD, true);
        };
        if (f == 0) {
          railz(z0, dz - .8f);
          railz(dz + .8f, z1);
        } else
          railz(z0, z1);
        solid(SOL_BOX, Wd({pd * .5f, 0, 0}), {pd * .5f, 0, w * .5f}, yaw, p.y + y - (f ? .18f : 1), p.y + y, p.y + y, SF_WOOD, f > 0);
        if (f == (type == 3 ? 2 : 0))
          solid(SOL_BOX, Wd({pd * .5f, 0, 0}), {pd * .5f + .1f, 0, w * .5f}, yaw, p.y + y + 2.5f, p.y + y + 2.68f, p.y + y + 2.68f, SF_WOOD, true);
      }
    }
  }
  if (fine) {
    float sx = pd > 0 && (type == 0 || type == 6 || type == 7 || type == 3) ? pd : 0;
    int k = std::max(2, (int)ceilf(b0 / .19f));
    m.st = brick ? S(0xb8ae9c, M_STONE, .85f, 0, .5f) : S(0xa8a296, M_STONE, .85f, 0, .5f);
    for (int i = 0; i < k; i++) m.bbox({sx, 0, dz - .75f}, {sx + .3f * (k - i), b0 * (i + 1) / k, dz + .75f}, 4);
    solid(SOL_WEDGE, Wd({sx + .15f * k, 0, dz}), {.15f * k, 0, .75f}, yaw + PI, p.y, p.y, p.y + b0, SF_CONCRETE, true);
    m.st = S(0x2a2c30, M_METAL, .5f);
    for (float s : {-.72f, .72f}) {
      vec3 a{sx + .3f * k, .85f, dz + s}, b{sx + .05f, b0 + .85f, dz + s};
      m.cyl(a, b, .025f, .025f, 6);
      m.cyl({a.x, 0, a.z}, a, .022f, .022f, 6, false);
      if (s > 0) rail({Wd(a) + vec3{0, .02f, 0}, Wd(b) + vec3{0, .02f, 0}}, SF_METAL, "Stoop Rail");
    }
    MB q = facade(Wd({0, b0, dz + .5f}), Dr({0, 0, -1}), Dr({1, 0, 0}));
    static const unsigned dc[] = {0x6a1f1c, 0x1f3a2c, 0x23324e, 0xf0ece2, 0x4a3422};
    q.st = S(0xf4f2ea, M_PLAIN, .6f);
    q.bbox({-.12f, 0, 0}, {1.12f, 2.35f, .05f}, 16);
    q.st = S(dc[r.i(5)], M_PLAIN, .5f);
    q.bbox({0, 0, .05f}, {1, 2.15f, .08f}, 16);
    q.st = S(0xffffff, M_WINDOW, .1f);
    q.quadUV({.25f, 1.3f, .085f}, {.75f, 1.3f, .085f}, {.75f, 1.95f, .085f}, {.25f, 1.95f, .085f}, {seed * 5.f, 1, seed * 5.f + .5f, 1.6f});
    q.st = S(0xffe0b0, M_GLOW, .5f, .35f);
    q.box({1.3f, 1.95f, .1f}, {.05f, .09f, .05f});
    if (brick) {
      static const unsigned ac[] = {0x2a5a3a, 0x8a2020, 0x2a3a6a};
      m.st = S(ac[seed % 3], M_CLOTH, .8f);
      m.quad({0, b0 + 2.75f, dz + .9f}, {1.4f, b0 + 2.35f, dz + .9f}, {1.4f, b0 + 2.35f, dz - .9f}, {0, b0 + 2.75f, dz - .9f});
      m.quad({1.4f, b0 + 2.35f, dz + .9f}, {1.4f, b0 + 2.15f, dz + .9f}, {1.4f, b0 + 2.15f, dz - .9f}, {1.4f, b0 + 2.35f, dz - .9f});
    }
    if (r.chance(.5f)) dish(m, {-.6f, h + (flat_ ? .1f : gz * .3f), z0 + 1}, .34f, r.r(0, 6));
  }
  // dormer or garage
  if (type == 2 && fine) {
    m.st = S(wall, M_PLAIN, .7f);
    m.bbox({-d * .32f, h, -1.3f}, {-.9f, h + 1.7f, 1.3f}, 4);
    m.st = S(0xffffff, M_WINDOW, .1f);
    m.quadUV({-.88f, h + .5f, .6f}, {-.88f, h + .5f, -.6f}, {-.88f, h + 1.5f, -.6f}, {-.88f, h + 1.5f, .6f}, {seed * 2.f, .9f, seed * 2.f + 1.2f, 1.9f});
    roof2(m, -d * .45f, -.9f, -1.3f, 1.3f, h + 1.7f, .8f, true, .2f, S(rc, M_ROOF, .95f));
  }
  if (type == 4) {
    MB q = facade(Wd({.02f, 0, z0 + 3.6f}), Dr({0, 0, -1}), Dr({1, 0, 0}));
    q.st = S(0xf0ece2, M_CORRUGATE, .7f);
    q.quad({0, .05f, .03f}, {2.9f, .05f, .03f}, {2.9f, 2.4f, .03f}, {0, 2.4f, .03f});
  }
  if (!fine) return;
  solid(SOL_BOX, Wd({x0 * .5f, 0, 0}), {d * .5f, 0, w * .5f}, yaw, p.y - .5f, p.y + h, p.y + h, brick ? SF_BRICK : SF_WOOD);
  if (!flat_) {
    if (ridgeX)
      for (float s : {-1.f, 1.f})
        solid(SOL_WEDGE, Wd({x0 * .5f, 0, s * w * .25f}), {w * .25f, 0, d * .5f}, yaw + (s > 0 ? -PI / 2 : PI / 2), p.y + h, p.y + h, p.y + h + gz, SF_WOOD);
    else
      for (float s : {-1.f, 1.f})
        solid(SOL_WEDGE, Wd({x0 * .5f + s * d * .25f, 0, 0}), {d * .25f, 0, w * .5f}, yaw + (s > 0 ? PI : 0), p.y + h, p.y + h, p.y + h + gz, SF_WOOD);
  }
}

void Kit::lot(vec3 p, float yaw, float w, float D, int seed, bool fine) {
  Rng r(seed * 31 + 7);
  mat4 X = mAt(p, yaw);
  auto Wd = [&](vec3 q) { return xform(X, q); };
  MB m = mb();
  m.X = X;
  float set = r.r(4.5f, 6.5f), hz = 1.4f;
  vec3 c = rgb(0x667a40) * r.r(.8f, 1.15f);
  m.st = S(c, M_GRASS, .95f);
  m.quad({-D, .05f, w * .5f}, {0, .05f, w * .5f}, {0, .05f, -w * .5f}, {-D, .05f, -w * .5f});
  house(Wd({-set, 0, hz}), yaw, seed, fine);
  if (!fine) {
    if (seed % 3) {
      vec3 q = Wd({-D + 4, 0, r.r(-w * .3f, w * .3f)});
      grove(q.x, q.y, q.z, r.r(6, 10), fall(r), seed, false);
    }
    return;
  }
  m.st = S(0x8a8680, M_SIDEWALK, .95f);
  m.quad({-set - 11, .075f, -w * .5f + 3.0f}, {0, .075f, -w * .5f + 3.0f}, {0, .075f, -w * .5f + .4f}, {-set - 11, .075f, -w * .5f + .4f});
  m.quad({-set, .075f, hz + .6f}, {0, .075f, hz + .6f}, {0, .075f, hz - .6f}, {-set, .075f, hz - .6f});
  if (r.chance(.42f)) {
    vec3 q = Wd({-set - r.r(1, 6), .045f, -w * .5f + 1.7f});
    tinCar(q, yaw + (r.chance(.8f) ? 0 : PI), r.chance(.75f) ? 1 : 3, carTint(r), true);
  }
  if (r.chance(.3f)) {
    vec3 q = Wd({-.6f, 0, -w * .5f + 4.4f});
    prop(PR_GARBAGE, q, yaw);
  } else {
    vec3 q = Wd({-set - 1.2f, 0, -w * .5f + 3.5f});
    prop(PR_TRASH, q, yaw);
  }
  for (int i = 0; i < 4; i++) {
    float z = r.r(hz - 4, w * .5f - .8f);
    if (fabsf(z - hz) < 1.6f) continue;
    foliage(m, {-set + .9f, .4f, z}, {.6f, .4f, .7f}, 18, r, .2f, .1f);
  }
  float pool = w * .5f - 3.2f;
  if (r.chance(.55f)) {
    const float tz = r.r(-w * .3f, w * .3f);
    if (tz > 0) pool = -pool;
    vec3 q = Wd({-D + r.r(3, 8), 0, tz});
    grove(q.x, q.y, q.z, r.r(6, 11), fall(r), seed, true);
  }
  int k = r.i(6);
  if (k == 0) {
    vec3 q = Wd({-D + 6, 0, pool});
    m.st = S(0x8fb8c8, M_PLAIN, .5f);
    m.cyl({-D + 6, 0, pool}, {-D + 6, 1.1f, pool}, 2.6f, 2.6f, 20, false);
    m.st = S(0x3aa0c8, M_WATER, .08f);
    m.cyl({-D + 6, .9f, pool}, {-D + 6, .95f, pool}, 2.55f, 2.55f, 20);
    solid(SOL_CYL, q, {2.6f, 0, 2.6f}, 0, q.y, q.y + 1.1f, q.y + 1.1f, SF_METAL, true);
  } else if (k == 1) {
    m.st = S(0x7a6a58, M_WOOD, .8f, 0, .4f);
    m.bbox({-D + .8f, 0, 2}, {-D + 3.4f, 2.1f, 4.8f}, 4);
    roof2(m, -D + .8f, -D + 3.4f, 2, 4.8f, 2.1f, .8f, true, .2f, S(0x4a4644, M_ROOF, .95f));
    solid(SOL_BOX, Wd({-D + 2.1f, 0, 3.4f}), {1.3f, 0, 1.4f}, yaw, p.y, p.y + 2.5f, p.y + 2.5f, SF_WOOD);
  } else if (k == 2) {
    m.st = S(0xd8d8d2, M_METAL, .5f);
    for (float z : {-2.5f, 2.5f}) m.cyl({-D + 5, 0, z}, {-D + 5, 2, z}, .04f, .04f, 6, false);
    laundry(Wd({-D + 5, 1.95f, -2.5f}), Wd({-D + 5, 1.95f, 2.5f}), seed);
  }
  // fences: chain link or pickets down the side, rail-able low iron at the street
  if (r.chance(.7f)) {
    vec3 a = Wd({-D, 0, w * .5f}), b = Wd({-set, 0, w * .5f});
    fence(a, b, 1.25f);
    rail({a + vec3{0, 1.28f, 0}, b + vec3{0, 1.28f, 0}}, SF_METAL, "Chain-link Fence");
  }
  if (r.chance(.4f)) {
    m.st = S(0xf0ece2, M_PLAIN, .7f);
    float a = hz + .9f, b = w * .5f - .1f;
    m.bbox({-.35f, .25f, a}, {-.31f, .33f, b});
    m.bbox({-.35f, .68f, a}, {-.31f, .76f, b});
    for (float z = a; z < b; z += .19f) m.bbox({-.3f, .05f, z}, {-.27f, .95f, z + .11f}, 4);
    vec3 u = Wd({-.3f, .96f, a}), v = Wd({-.3f, .96f, b});
    rail({u, v}, SF_WOOD, "Picket Fence");
    solid(SOL_BOX, (u + v) * .5f, {.05f, 0, (b - a) * .5f}, yaw, p.y, p.y + .95f, p.y + .95f, SF_WOOD, true);
  }
}

void Kit::homes(const Rect &t, Rect b, int id, bool fine, int faces) {
  const float D = 34, WK = 3.4f, y = NJ_Y + CURB;
  Rng r(id * 977 + 3);
  int n = 0;
  auto row = [&](float a, float c, vec3 o, vec3 d, float yaw) {
    int k = std::max(1, (int)((c - a) / 13.2f));
    float w = (c - a) / k;
    for (int i = 0; i < k; i++) {
      vec3 p = o + d * (a + (i + .5f) * w);
      vec3 mid = p - yawDir(yaw) * (D * .35f);
      int sd = id * 100 + n++;
      if (t.has(mid.x, mid.z)) lot(p, yaw, w, D, sd, fine);
    }
  };
  float x0 = b.x0 + WK, x1 = b.x1 - WK, z0 = b.z0 + WK, z1 = b.z1 - WK;
  if (faces & 1) row(x0, x1, {0, y, z0}, {1, 0, 0}, -PI / 2);
  if (faces & 2) row(x0, x1, {0, y, z1}, {1, 0, 0}, PI / 2);
  float a = z0 + (faces & 1 ? D : 0), c = z1 - (faces & 2 ? D : 0);
  if (faces & 4) row(a, c, {x0, y, 0}, {0, 0, 1}, PI);
  if (faces & 8) row(a, c, {x1, y, 0}, {0, 0, 1}, 0);
}

void Kit::carPark(const Rect &t, Rect b, float y, float full, int seed, bool fine, std::vector<float> rowsZ) {
  float a = std::max(b.x0, t.x0), c = std::min(b.x1, t.x1), e = std::max(b.z0, t.z0), f = std::min(b.z1, t.z1);
  if (c - a > 0 && f - e > 0) {
    MB m = mb();
    m.st = S(0x48484a, M_ASPHALT, .95f);
    m.quad({a, y + .03f, f}, {c, y + .03f, f}, {c, y + .03f, e}, {a, y + .03f, e});
  }
  Rng r(seed);
  for (size_t q = 0; q < rowsZ.size(); q++)
    for (float x = b.x0 + 2; x < b.x1 - 4.6f; x += 2.75f) {
      bool has = r.chance(full);
      unsigned tint = carTint(r);
      int kind = r.chance(.78f) ? 1 : 3;
      bool rev = r.chance(.5f);
      if (!t.has(x + 1.4f, rowsZ[q])) continue;
      if (fine) line(x, rowsZ[q] - 2.6f, x, rowsZ[q] + 2.6f, .1f, 0xe0dccf, y + .042f);
      if (has && (fine || !((int)(x * 4) & 7))) tinCar({x + 1.38f, y + .03f, rowsZ[q]}, rev ? PI / 2 : -PI / 2, kind, tint, fine);
    }
}

void Kit::poleSign(vec3 p, float yaw, float w, float h, vec4 uv, float up, bool fine) {
  MB m = mb();
  m.X = mAt(p, yaw);
  m.st = S(0x8a9092, M_METAL, .5f);
  for (float s : {-w * .3f, w * .3f}) m.cyl({s, 0, 0}, {s, up, 0}, .13f, .13f, fine ? 8 : 4, false);
  m.st = S(0x2a2c30, M_METAL, .5f);
  m.box({0, up + h * .5f, 0}, {w * .5f + .12f, h * .5f + .12f, .24f});
  decal(m, {-w * .5f, up, .25f}, {w, 0, 0}, {0, h, 0}, uv, .45f);
  decal(m, {w * .5f, up, -.25f}, {-w, 0, 0}, {0, h, 0}, uv, .45f);
  if (fine)
    for (float s : {-w * .3f, w * .3f}) {
      vec3 q = xform(m.X, {s, 0, 0});
      solid(SOL_CYL, q, {.13f, 0, .13f}, 0, p.y, p.y + up, p.y + up, SF_METAL, true);
    }
}
