#include "render/gpu.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "render/shaders.h"

GLint Prog::u(const char *n) {
  for (auto &l : loc)
    if (l.first == n) return l.second;
  GLint g = glGetUniformLocation(id, n);
  loc.push_back({n, g});
  return g;
}

static GLuint compileStage(GLenum t, const char *name, const char *src, bool common, const std::string &defs) {
  GLuint s = glCreateShader(t);
  const char *p[4] = {"#version 450 core\n", defs.c_str(), common ? GLSL_COMMON : "", src};
  glShaderSource(s, 4, p, nullptr);
  glCompileShader(s);
  GLint ok;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetShaderInfoLog(s, sizeof log, nullptr, log);
    fprintf(stderr, "shader %s failed:\n%s\n", name, log);
    exit(1);
  }
  return s;
}
Prog makeProg(const char *name, const char *vs, const char *fs, const std::string &defs, bool vsCommon, bool fsCommon) {
  Prog p;
  p.id = glCreateProgram();
  GLuint a = compileStage(GL_VERTEX_SHADER, name, vs, vsCommon, defs), b = compileStage(GL_FRAGMENT_SHADER, name, fs, fsCommon, defs);
  glAttachShader(p.id, a);
  glAttachShader(p.id, b);
  glLinkProgram(p.id);
  GLint ok;
  glGetProgramiv(p.id, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetProgramInfoLog(p.id, sizeof log, nullptr, log);
    fprintf(stderr, "link %s failed:\n%s\n", name, log);
    exit(1);
  }
  glDeleteShader(a);
  glDeleteShader(b);
  GLuint k = glGetUniformBlockIndex(p.id, "Frame");
  if (k != GL_INVALID_INDEX) glUniformBlockBinding(p.id, k, 0);
  p.use();
  static const std::pair<const char *, int> un[] = {{"uNoise", TU_NOISE}, {"uAtlas", TU_ATLAS}, {"uRefl", TU_REFL}, {"uShadow", TU_SHADOW}, {"uWear", TU_WEAR},
                                                    {"uLDat", TU_LDAT},   {"uLIdx", TU_LIDX},   {"uWave", TU_WAVE}, {"uWords", TU_WORDS},   {"uDef", TU_DEF},
                                                    {"uLeaf", TU_LEAF},   {"uMeter", TU_METER}, {"uTex", TU_A},     {"uZ", TU_B},           {"uDepth", TU_C},
                                                    {"uBloom", TU_D},     {"uSsr", TU_D},       {"uAO", TU_E},      {"uRoof", TU_E},        {"uFont", TU_A},
                                                    {"uSurf", TU_SURF},   {"uSurfN", TU_SURFN}};
  for (auto &q : un) {
    GLint l = glGetUniformLocation(p.id, q.first);
    if (l >= 0) glUniform1i(l, q.second);
  }
  return p;
}

Cull::Cull(const mat4 &a, bool persp) : n(persp ? 5 : 4) {
  const float *m = a.m;
  for (int i = 0; i < n; i++) {
    int r = i / 2;
    float s = i & 1 ? -1.f : 1.f;
    vec4 q{m[3] + s * m[r], m[7] + s * m[4 + r], m[11] + s * m[8 + r], m[15] + s * m[12 + r]};
    float l = 1 / len(vec3{q.x, q.y, q.z});
    p[i] = {q.x * l, q.y * l, q.z * l, q.w * l};
  }
}

bool Cull::out(vec3 c, vec3 h) const {
  for (int i = 0; i < n; i++) {
    const vec4 &q = p[i];
    if (q.x * c.x + q.y * c.y + q.z * c.z + q.w < -(fabsf(q.x) * h.x + fabsf(q.y) * h.y + fabsf(q.z) * h.z)) return true;
  }
  return false;
}

bool Cull::out(vec3 c, float r) const {
  for (int i = 0; i < n; i++) {
    const vec4 &q = p[i];
    if (q.x * c.x + q.y * c.y + q.z * c.z + q.w < -r) return true;
  }
  return false;
}

void Veil::begin(const mat4 &vp) {
  M = vp;
  z.assign(VW * VH, 0.f);
  lo.assign(VW / BK * (VH / BK), 0.f);
}

vec4 Veil::clip(vec3 p) const {
  const float *m = M.m;
  return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], 0, m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]};
}

vec3 Veil::pixel(vec4 c) {
  float i = 1 / c.w;
  return {(c.x * i * .5f + .5f) * VW, (c.y * i * .5f + .5f) * VH, i};
}

void Veil::wall(const vec3 *p) {
  vec4 a[3] = {clip(p[0]), clip(p[1]), clip(p[2])};
  vec3 q[4];
  int n = 0;
  const float N = .4f;
  for (int i = 0; i < 3; i++) {
    const vec4 &u = a[i], &v = a[(i + 1) % 3];
    if (u.w > N) q[n++] = pixel(u);
    if ((u.w > N) != (v.w > N)) {
      float t = (N - u.w) / (v.w - u.w);
      q[n++] = pixel({lerp(u.x, v.x, t), lerp(u.y, v.y, t), 0, N});
    }
  }
  for (int k = 2; k < n; k++) {
    vec3 A = q[0], B = q[k - 1], C = q[k];
    float ar = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x);
    if (fabsf(ar) < .5f) continue;
    if (ar < 0) {
      std::swap(B, C);
      ar = -ar;
    }
    float gx = ((B.z - A.z) * (C.y - A.y) - (C.z - A.z) * (B.y - A.y)) / ar, gy = ((C.z - A.z) * (B.x - A.x) - (B.z - A.z) * (C.x - A.x)) / ar,
          z0 = A.z - gx * A.x - gy * A.y - .5f * (fabsf(gx) + fabsf(gy));
    int y0 = std::max(0, (int)std::min({A.y, B.y, C.y})), y1 = std::min(VH - 1, (int)std::max({A.y, B.y, C.y}));
    const vec3 *e[4] = {&A, &B, &C, &A};
    for (int y = y0; y <= y1; y++) {
      float cy = y + .5f, l = 0, r = VW;
      for (int i = 0; i < 3; i++) {
        float dx = e[i + 1]->x - e[i]->x, dy = e[i + 1]->y - e[i]->y, f = dx * (cy - e[i]->y) + dy * e[i]->x;
        if (dy > 1e-6f)
          r = std::min(r, f / dy);
        else if (dy < -1e-6f)
          l = std::max(l, f / dy);
        else if (f < 0)
          r = -1;
      }
      float *o = &z[y * VW], v = z0 + gy * cy + gx * .5f;
      for (int x = std::max(0, (int)ceilf(l - .5f)), xe = std::min(VW - 1, (int)floorf(r - .5f)); x <= xe; x++) o[x] = std::max(o[x], v + gx * x);
    }
  }
}

void Veil::finish() {
  for (int b = 0; b < VH / BK; b++)
    for (int a = 0; a < VW / BK; a++) {
      float m = 1e9f;
      for (int y = 0; y < BK; y++)
        for (int x = 0; x < BK; x++) m = std::min(m, z[(b * BK + y) * VW + a * BK + x]);
      lo[b * (VW / BK) + a] = m;
    }
}

bool Veil::hides(vec3 c, vec3 h) const {
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, zn = 0;
  for (int i = 0; i < 8; i++) {
    vec4 q = clip({c.x + (i & 1 ? h.x : -h.x), c.y + (i & 2 ? h.y : -h.y), c.z + (i & 4 ? h.z : -h.z)});
    if (q.w < .3f) return false;
    vec3 s = pixel(q);
    x0 = std::min(x0, s.x);
    x1 = std::max(x1, s.x);
    y0 = std::min(y0, s.y);
    y1 = std::max(y1, s.y);
    zn = std::max(zn, s.z);
  }
  int a0 = std::max(0, (int)floorf(x0) - 1), a1 = std::min(VW - 1, (int)floorf(x1) + 1), b0 = std::max(0, (int)floorf(y0) - 1),
      b1 = std::min(VH - 1, (int)floorf(y1) + 1);
  zn *= 1.002f;  // a pixel of margin, so nothing peeps past the edge of a wall
  for (int b = b0 / BK; b <= b1 / BK; b++)
    for (int a = a0 / BK; a <= a1 / BK; a++) {
      if (lo[b * (VW / BK) + a] > zn) continue;
      for (int y = std::max(b0, b * BK), ye = std::min(b1, b * BK + BK - 1); y <= ye; y++)
        for (int x = std::max(a0, a * BK), xe = std::min(a1, a * BK + BK - 1); x <= xe; x++)
          if (z[y * VW + x] <= zn) return false;
    }
  return true;
}

static Fam famOf(uint8_t m) {
  switch (m) {
    case M_ASPHALT:
    case M_PAINT:
    case M_SIDEWALK:
    case M_PAVER:
      return FM_GROUND;
    case M_BRICK:
    case M_STONE:
    case M_WINDOW:
    case M_FACADE:
    case M_CURTAIN:
      return FM_WALL;
    case M_SHOPWIN:
    case M_WATER:
    case M_RIVER:
    case M_SCREEN:
    case M_GRASS:
    case M_ROCK:
      return FM_RICH;
    case M_SIGN:
    case M_LEAF:
    case M_FENCE:
      return FM_CUT;
    case M_PANE:
      return FM_PANE;
    default:
      return FM_BASE;
  }
}
// Finds equal keys: same(i, j) compares two items, hash(i) mixes one; returns for each item the first one equal to it.
template <class H, class E>
static std::vector<uint32_t> firstOf(uint32_t n, H &&hash, E &&same) {
  uint32_t cap = 16;
  while (cap < n * 2) cap *= 2;
  std::vector<uint32_t> tab(cap, ~0u), o(n);
  for (uint32_t i = 0; i < n; i++) {
    uint32_t h = hash(i) * 2654435761u;
    for (h = (h ^ h >> 15) & (cap - 1);; h = (h + 1) & (cap - 1)) {
      if (tab[h] == ~0u) {
        tab[h] = o[i] = i;
        break;
      }
      if (same(tab[h], i)) {
        o[i] = tab[h];
        break;
      }
    }
  }
  return o;
}
struct Cell3 {
  int x, y, z;
  bool operator==(const Cell3 &o) const { return x == o.x && y == o.y && z == o.z; }
  uint32_t mix() const { return (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ (uint32_t)z * 83492791u; }
};
static std::vector<Cell3> cellsOf(const Mesh &m, float k) {
  std::vector<Cell3> o(m.v.size());
  for (size_t i = 0; i < o.size(); i++) {
    vec3 p = m.v[i].p;
    o[i] = {(int)floorf(p.x * k), (int)floorf(p.y * k), (int)floorf(p.z * k)};
  }
  return o;
}
// Coarsest level at which each triangle still shows, judged by the whole connected piece it belongs to: a small box counts as small, a sliver of a wall does
// not.
static std::vector<uint8_t> partLevels(const Mesh &m) {
  const uint32_t nv = (uint32_t)m.v.size();
  auto cl = cellsOf(m, 512);
  auto up = firstOf(nv, [&](uint32_t i) { return cl[i].mix(); }, [&](uint32_t a, uint32_t b) { return cl[a] == cl[b]; });
  auto root = [&](uint32_t i) {
    while (up[i] != i) i = up[i] = up[up[i]];
    return i;
  };
  for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
    uint32_t a = root(m.i[t]), b = root(m.i[t + 1]), c = root(m.i[t + 2]);
    up[b] = a;
    up[root(c)] = a;
  }
  std::vector<vec3> lo(nv, vec3{1e9f, 1e9f, 1e9f}), hi(nv, vec3{-1e9f, -1e9f, -1e9f});
  for (uint32_t i = 0; i < nv; i++) {
    uint32_t r = root(i);
    vec3 p = m.v[i].p;
    lo[r] = {std::min(lo[r].x, p.x), std::min(lo[r].y, p.y), std::min(lo[r].z, p.z)};
    hi[r] = {std::max(hi[r].x, p.x), std::max(hi[r].y, p.y), std::max(hi[r].z, p.z)};
  }
  std::vector<uint8_t> o(m.i.size() / 3);
  for (size_t t = 0; t < o.size(); t++) {
    uint32_t r = root(m.i[t * 3]);
    vec3 d = hi[r] - lo[r];
    float a = std::max(d.x, std::max(d.y, d.z)), c = std::min(d.x, std::min(d.y, d.z)), b = d.x + d.y + d.z - a - c, s = sqrtf(a * std::max(b, a * .02f));
    int k = LODS - 1;
    while (k > 0 && s < LOD_SIZE[k] * 1.5f) k--;
    o[t] = famOf(m.v[m.i[t * 3]].m[0]) == FM_CUT ? LODS - 1 : (uint8_t)k;
  }
  return o;  // leaves are small but make up a tree
}
Cooked cook(const Mesh &m, float grain, bool lod) {
  Cooked o;
  size_t nt = m.i.size() / 3;
  o.i.resize(nt * 3);
  o.v.resize(m.v.size());
  o.lo = {1e9f, 1e9f, 1e9f};
  o.hi = {-1e9f, -1e9f, -1e9f};
  auto cell = [&](float v) { return (uint32_t)std::max(0, std::min(1023, (int)floorf((v + 4096) / grain))); };
  for (size_t k = 0; k < m.v.size(); k++) {
    const Vtx &a = m.v[k];
    auto q = [](float f) { return (uint32_t)((int)lrintf(clampf(f, -1, 1) * 511) & 1023); };
    GVtx &g = o.v[k];
    g.p = a.p;
    g.n = q(a.n.x) | q(a.n.y) << 10 | q(a.n.z) << 20;
    g.uv = a.uv;
    memcpy(g.c, a.c, 4);
    memcpy(g.m, a.m, 4);
  }
  std::vector<uint64_t> key(nt);
  for (size_t t = 0; t < nt; t++) {
    const Vtx &a = m.v[m.i[t * 3]];
    key[t] = (uint64_t)((uint32_t)famOf(a.m[0]) << 20 | (grain > 0 ? cell(a.p.x) << 10 | cell(a.p.z) : 0)) << 32 | (uint32_t)t;
  }
  if (grain > 0)
    std::sort(key.begin(), key.end());
  else {
    size_t at[FM_N + 1] = {};
    for (uint64_t k : key) at[(k >> 52) + 1]++;
    for (int f = 0; f < FM_N; f++) at[f + 1] += at[f];
    std::vector<uint64_t> t(nt);
    for (uint64_t k : key) t[at[k >> 52]++] = k;
    key.swap(t);
  }
  for (size_t t = 0; t < nt;) {
    size_t e = t;
    uint64_t k0 = key[t] >> 32;
    vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    Chunk c{};
    for (; e < nt && key[e] >> 32 == k0; e++) {
      const uint32_t *w = &m.i[(size_t)(uint32_t)key[e] * 3];
      const Vtx &va = m.v[w[0]], &vb = m.v[w[1]], &vc = m.v[w[2]];
      bool rev = lod && dot(cross(vb.p - va.p, vc.p - va.p), va.n + vb.n + vc.n) < 0;
      for (int j = 0; j < 3; j++) {
        uint32_t q = o.i[e * 3 + j] = w[rev ? 2 - j : j];
        vec3 p = m.v[q].p;
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
      }
    }
    c.c = (lo + hi) * .5f;
    c.h = (hi - lo) * .5f;
    c.fam = (Fam)(k0 >> 20);
    for (int l = 0; l < LODS; l++) {
      c.first[l] = (uint32_t)t * 3;
      c.n[l] = (uint32_t)(e - t) * 3;
    }
    o.ch.push_back(c);
    o.lo = {std::min(lo.x, o.lo.x), std::min(lo.y, o.lo.y), std::min(lo.z, o.lo.z)};
    o.hi = {std::max(hi.x, o.hi.x), std::max(hi.y, o.hi.y), std::max(hi.z, o.hi.z)};
    t = e;
  }
  for (size_t t = 0; t < nt && lod; t++) {
    const Vtx &a = m.v[o.i[t * 3]], &b = m.v[o.i[t * 3 + 1]], &c = m.v[o.i[t * 3 + 2]];
    if ((famOf(a.m[0]) == FM_WALL || a.m[0] == M_ROOF) && len(cross(b.p - a.p, c.p - a.p)) > 20)
      for (vec3 p : {a.p, b.p, c.p}) o.wall.push_back(p);
  }
  if (!lod || nt < 60) return o;
  auto lev = partLevels(m);
  const std::vector<uint32_t> full = o.i;
  o.i.reserve(nt * 6);
  auto near_ = [&](uint32_t a, uint32_t b) {  // two house fronts share a corner but not their windows: there the texture coordinates have to agree too
    const uint8_t k = m.v[a].m[0];
    if (k != M_FACADE && k != M_CURTAIN && k != M_WINDOW && k != M_SHOPWIN && k != M_SCREEN) return true;
    vec2 d = m.v[a].uv - m.v[b].uv;
    const float t = k == M_SCREEN ? .01f : .8f;
    return fabsf(d.x) < t && fabsf(d.y) < t && abs(m.v[a].c[0] - m.v[b].c[0]) + abs(m.v[a].c[1] - m.v[b].c[1]) + abs(m.v[a].c[2] - m.v[b].c[2]) < 12;
  };
  for (int l = 1; l < LODS; l++) {  // merge points of one material that face the same way and share a cell of this level's size
    auto cl = cellsOf(m, 1 / LOD_SIZE[l]);
    std::vector<uint32_t> tag(m.v.size());
    for (size_t i = 0; i < tag.size(); i++) {
      const Vtx &v = m.v[i];
      tag[i] = (uint32_t)(lrintf(v.n.x * 1.4f) + 1) | (uint32_t)(lrintf(v.n.y * 1.4f) + 1) << 2 | (uint32_t)(lrintf(v.n.z * 1.4f) + 1) << 4 |
               (uint32_t)v.m[0] << 6 | (uint32_t)(v.c[0] >> 6) << 14 | (uint32_t)(v.c[1] >> 6) << 16 | (uint32_t)(v.c[2] >> 6) << 18 |
               (uint32_t)(v.m[2] >> 5) << 20;
    }
    auto rep = firstOf((uint32_t)m.v.size(), [&](uint32_t i) { return cl[i].mix() ^ tag[i] * 40503u; },
                       [&](uint32_t a, uint32_t b) { return tag[a] == tag[b] && cl[a] == cl[b] && near_(a, b); });
    for (auto &c : o.ch) {
      uint32_t f = (uint32_t)o.i.size();
      for (uint32_t k = c.first[0], e = k + c.n[0]; k < e; k += 3) {
        if (lev[(uint32_t)key[k / 3]] < l) continue;
        uint32_t q[3] = {full[k], full[k + 1], full[k + 2]};
        if (c.fam != FM_CUT)
          for (uint32_t &i : q) i = rep[i];
        else if (l > 1 && m.v[q[0]].m[0] == M_LEAF && (uint32_t)key[k / 3] / 2 * 2654435761u >> 24 > (l == 2 ? 190u : 130u))
          continue;
        if (q[0] == q[1] || q[1] == q[2] || q[0] == q[2]) continue;
        o.i.insert(o.i.end(), q, q + 3);
      }
      c.first[l] = f;
      c.n[l] = (uint32_t)o.i.size() - f;
    }
  }
  return o;
}

// The short form of cook() for the mesh of all that moves, which is made anew for every picture: one part per family, a single level, one box around
// everything, and the memory is kept.
static void brew(const Mesh &m, Cooked &o) {
  static const std::array<uint8_t, 256> FAM = [] {
    std::array<uint8_t, 256> t;
    for (int i = 0; i < 256; i++) t[i] = famOf((uint8_t)i);
    return t;
  }();
  const size_t nv = m.v.size(), nt = m.i.size() / 3;
  o.v.resize(nv);
  o.i.resize(nt * 3);
  o.ch.clear();
  float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
  for (size_t k = 0; k < nv; k++) {
    const Vtx &a = m.v[k];
    GVtx &g = o.v[k];
    auto q = [](float f) { return (uint32_t)((int)(clampf(f, -1, 1) * 511 + 512.5f) - 512) & 1023; };
    g.p = a.p;
    g.n = q(a.n.x) | q(a.n.y) << 10 | q(a.n.z) << 20;
    g.uv = a.uv;
    memcpy(g.c, a.c, 4);
    memcpy(g.m, a.m, 4);
    const float p[3] = {a.p.x, a.p.y, a.p.z};
    for (int j = 0; j < 3; j++) {
      lo[j] = std::min(lo[j], p[j]);
      hi[j] = std::max(hi[j], p[j]);
    }
  }
  uint32_t n[FM_N] = {}, at[FM_N] = {};
  for (size_t t = 0; t < nt; t++) n[FAM[m.v[m.i[t * 3]].m[0]]] += 3;
  for (int f = 1; f < FM_N; f++) at[f] = at[f - 1] + n[f - 1];
  o.lo = {lo[0], lo[1], lo[2]};
  o.hi = {hi[0], hi[1], hi[2]};
  for (int f = 0; f < FM_N; f++)
    if (n[f]) {
      Chunk c{};
      c.c = (o.lo + o.hi) * .5f;
      c.h = (o.hi - o.lo) * .5f;
      c.fam = (Fam)f;
      for (int l = 0; l < LODS; l++) {
        c.first[l] = at[f];
        c.n[l] = n[f];
      }
      o.ch.push_back(c);
    }
  for (size_t t = 0; t < nt; t++) {
    const uint32_t *w = &m.i[t * 3];
    uint32_t &k = at[FAM[m.v[w[0]].m[0]]];
    memcpy(&o.i[k], w, 12);
    k += 3;
  }
}
void GpuMesh::layout(GLuint &a) const {
  glGenVertexArrays(1, &a);
  glBindVertexArray(a);
  glBindBuffer(GL_ARRAY_BUFFER, vb);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib);
  for (int k = 0; k < 5; k++) glEnableVertexAttribArray(k);
  glVertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(GVtx), (void *)offsetof(GVtx, p));
  glVertexAttribPointer(1, 4, GL_INT_2_10_10_10_REV, 1, sizeof(GVtx), (void *)offsetof(GVtx, n));
  glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(GVtx), (void *)offsetof(GVtx, uv));
  glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, sizeof(GVtx), (void *)offsetof(GVtx, c));
  glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, 1, sizeof(GVtx), (void *)offsetof(GVtx, m));
}

void GpuMesh::commit(const Cooked &m, bool dyn) {
  if (!vb) {
    glGenBuffers(1, &vb);
    glGenBuffers(1, &ib);
    layout(vao);
  }
  glBindVertexArray(vao);
  glBindBuffer(GL_ARRAY_BUFFER, vb);
  GLenum use = dyn ? GL_STREAM_DRAW : GL_STATIC_DRAW;
  ch = m.ch;
  wall = m.wall;
  c = (m.lo + m.hi) * .5f;
  h = (m.hi - m.lo) * .5f;
  glBufferData(GL_ARRAY_BUFFER, m.v.size() * sizeof(GVtx), m.v.data(), use);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, m.i.size() * 4, m.i.data(), use);
  n = 0;
  for (auto &q : ch) n += (GLsizei)q.n[0];
}

void GpuMesh::upload(const Mesh &m, bool dyn) {
  if (!dyn) return commit(cook(m, 0));
  static Cooked o;
  brew(m, o);
  commit(o, true);
}

void GpuMesh::free() {
  if (vb) {
    glDeleteVertexArrays(1, &vao);
    if (vaoI) glDeleteVertexArrays(1, &vaoI);
    glDeleteBuffers(1, &vb);
    glDeleteBuffers(1, &ib);
  }
  vao = vaoI = vb = ib = 0;
  n = 0;
  ch.clear();
  wall.clear();
}

void GpuMesh::instances(GLuint ivb, size_t at, int k, int fam, int lod) const {
  for (auto &q : ch)
    if (q.fam == fam && q.n[lod]) {
      if (!vaoI) {
        layout(vaoI);
        for (int a = 5; a < 10; a++) {
          glEnableVertexAttribArray(a);
          glVertexAttribDivisor(a, 1);
        }
      }
      glBindVertexArray(vaoI);
      glBindBuffer(GL_ARRAY_BUFFER, ivb);
      for (int a = 0; a < 4; a++) glVertexAttribPointer(5 + a, 4, GL_FLOAT, 0, sizeof(InstV), (void *)(at + a * 16));
      glVertexAttribPointer(9, 1, GL_FLOAT, 0, sizeof(InstV), (void *)(at + offsetof(InstV, def)));
      glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)q.n[lod], GL_UNSIGNED_INT, (void *)(size_t)(q.first[lod] * 4), k);
    }
}

GLuint makeTex(int w, int h, GLenum ifmt, GLenum fmt, GLenum type, const void *px, bool lin, GLenum wrap) {
  GLuint t;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, ifmt, w, h, 0, fmt, type, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
  return t;
}
