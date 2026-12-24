// Kit: how a block is divided: sides, corners, signals, lots and what stands on them.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <utility>
#include <vector>

#include "core/math.h"
#include "map/map.h"
#include "map/roads.h"
#include "render/mesh.h"
#include "world/kit.h"
#include "world/world_types.h"

int Kit::dealShop(const char *trades, int &hand, int salt) {
  const auto &f = fascias();
  int n = (int)f.size();
  for (int k = 0; k < n * 2; k++) {
    int i = (hand + salt * 29) % n;
    hand += 37;
    if (strchr(trades, f[i].trade)) return i;
  }
  return 0;  // 37 shares no factor with the list length
}

// ---- the street: kerbs, paint on the road, corner posts and everything that stands on the sidewalk ----
void Kit::padPoly(const Poly &p, float y, Finish top, Finish side, float drop) {
  MB m = mb();
  m.st = top;
  bool cc = polyArea(p) > 0;
  uint32_t i0 = 0;
  for (size_t i = 0; i < p.size(); i++) {
    vec2 q = p[cc ? p.size() - 1 - i : i];
    uint32_t v = m.vert({q.x, y, q.y}, {0, 1, 0}, {q.x, q.y});
    if (!i) i0 = v;
  }
  for (uint32_t i = 1; i + 1 < p.size(); i++) m.tri(i0, i0 + i, i0 + i + 1);
  if (drop > 0) {
    m.st = side;
    for (size_t i = 0; i < p.size(); i++) {
      vec2 a = p[i], b = p[(i + 1) % p.size()];
      if (cc) std::swap(a, b);
      m.quad({a.x, y - drop, a.y}, {b.x, y - drop, b.y}, {b.x, y, b.y}, {a.x, y, a.y});
    }
  }
}

Poly Kit::wound(Poly p) {
  if (polyArea(p) > 0) std::reverse(p.begin(), p.end());
  return p;
}

Poly Kit::tidy(const Poly &p) {
  Poly r;
  for (vec2 q : p)
    if (r.empty() || len(q - r.back()) > .05f) r.push_back(q);
  while (r.size() > 1 && len(r[0] - r.back()) < .05f) r.pop_back();
  return r;
}

std::vector<Kit::Side> Kit::sides(const Poly &pad) {
  std::vector<Side> o;
  Poly p = wound(tidy(pad));
  for (size_t i = 0; i < p.size(); i++) {
    Side s;
    s.a = p[i];
    s.b = p[(i + 1) % p.size()];
    s.L = len(s.b - s.a);
    s.d = norm(s.b - s.a);
    s.n = {-s.d.y, s.d.x};
    s.av = s.st = -1;
    s.bway = false;
    vec2 m = (s.a + s.b) * .5f + s.n * 12.f;
    if (fabsf(s.n.x) > .995f) {
      s.walk = WALK_AV;
      s.av = (int)clampf(roundf((m.x - AV_X0) / AV_P), 0, AV_N - 1);
    } else if (fabsf(s.n.y) > .995f) {
      s.walk = WALK_ST;
      s.st = (int)clampf(roundf(47 - m.y / ST_P), ST_LO, ST_HI);
    } else {
      s.walk = BWAY_WALK;
      s.bway = true;
    }
    o.push_back(s);
  }
  return o;
}

// ---- corner posts and signals ----
std::vector<Kit::Corner> Kit::corners(const Block &b) {
  std::vector<Corner> o;
  for (auto &pad : b.pad) {
    auto s = sides(pad);
    for (size_t i = 0; i < s.size(); i++) {
      const Side &q = s[(i + s.size() - 1) % s.size()], &r = s[i];
      Corner c;
      c.v = r.a;
      c.e0 = q.d * -1.f;
      c.e1 = r.d;
      c.node = -1;
      float bd = 34;
      for (int k = 0; k < (int)gMap.node.size(); k++) {
        const Junction &j = gMap.node[k];
        if (j.p.x < SHORE_W) continue;
        float d = len(vec2{j.p.x, j.p.z} - c.v);
        if (d < bd) {
          bd = d;
          c.node = k;
        }
      }
      if (c.node < 0) continue;
      const Junction &j = gMap.node[c.node];
      c.sx = c.v.x > j.p.x ? 1 : -1;
      c.sz = c.v.y > j.p.z ? 1 : -1;
      float ang = dot(c.e0, c.e1), k = 1.35f * (ang > .3f ? 1.8f : 1);
      vec2 m = c.v + (c.e0 + c.e1) * k;
      c.p = {m.x, CURB, m.y};
      c.kind = 0;
      c.yaw = 0;
      bool dup = false;
      for (auto &a : o)
        if (a.node == c.node && a.sx == c.sx && a.sz == c.sz) {
          dup = true;
          if (bd < len(vec2{j.p.x, j.p.z} - a.v)) a = c;
        }
      if (!dup) o.push_back(c);
    }
  }
  for (auto &c : o) {
    const Junction &j = gMap.node[c.node];
    if (!j.signal) continue;
    int ax = 0, az = 0;
    bool two[2] = {false, false};
    for (int l : j.in) {
      vec3 d;
      gMap.at(l, gMap.lane[l].len, &d);
      if (gMap.lane[l].phase == 0) {
        int k = d.z > 0 ? 1 : -1;
        if (az && az != k) two[0] = true;
        if (!az) az = k;
      } else {
        int k = d.x > 0 ? 1 : -1;
        if (ax && ax != k) two[1] = true;
        if (!ax) ax = k;
      }
    }
    if (two[0]) az = -1;
    if (two[1]) ax = 1;
    if (!ax) ax = 1;
    if (!az) az = 1;
    bool far0 = c.sx == ax && c.sz == az, opp = c.sx == -ax && c.sz == -az;
    float arm = c.sx > 0 ? PI : 0;  // the arm reaches out over the avenue
    if (far0 || (opp && (two[0] || two[1]))) {
      c.yaw = arm;
      c.kind = (c.sx > 0) == (c.sz > 0) ? 1 : 2;
    } else if (opp)
      c.kind = 4;
    else if (!two[0] && !two[1]) {
      c.kind = 3;
      c.yaw = c.sx == ax ? (ax > 0 ? PI : 0) : (az > 0 ? -PI / 2 : PI / 2);
    } else
      c.kind = c.sx == ax ? 4 : 0;
  }
  return o;
}

void Kit::signalHeads(int node, std::vector<SignalHead> &out) {
  out.clear();
  const Junction &j = gMap.node[node];
  bool in[4] = {false, false, false, false};
  for (int l : j.in) {
    vec3 d;
    gMap.at(l, gMap.lane[l].len, &d);
    if (gMap.lane[l].phase == 0)
      in[d.z > 0] = true;
    else
      in[2 + (d.x > 0)] = true;
  }  // traffic heading -z, +z, -x, +x
  auto add = [&](const Corner &c, vec3 at, float face, bool walk, bool arm = false) {
    mat4 X = mAt(c.p, c.yaw);
    vec3 n = norm(flat(xdir(X, yawDir(face))));
    int ph = fabsf(n.z) > .7f ? 0 : 1;
    bool live = ph == 0 ? in[n.z < 0] : in[2 + (n.x < 0)];
    if (live || walk || arm) out.push_back({xform(X, at), n, ph, walk, c.p});
  };
  std::vector<int> seen;
  for (int dz = -1; dz <= 0; dz++)
    for (int dx = -1; dx <= 0; dx++) {
      const Block *b = gMap.blockAt(j.p.x + 20 + dx * 40, j.p.z + 20 + dz * 40);
      if (!b) continue;
      if (std::find(seen.begin(), seen.end(), b->id) != seen.end()) continue;
      seen.push_back(b->id);
      for (auto &c : corners(*b)) {
        if (c.node != node) continue;
        if (c.kind == 1 || c.kind == 2) {
          float s = c.kind == 1 ? PI / 2 : -PI / 2, z = c.kind == 1 ? .2f : -.2f;
          add(c, {6.1f, 5.05f, z}, s, false, true);
          add(c, {3.3f, 5.05f, z}, s, false, true);
          add(c, {.24f, 3.55f, 0}, 0, false);
          add(c, {0, 2.55f, z}, s, true);
        }
        if (c.kind == 3) {
          add(c, {.2f, 3.0f, 0}, 0, false);
          add(c, {.2f, 2.2f, 0}, 0, true);
        }
      }
    }
}

void Kit::housing(MB &m, vec3 c, float yaw, bool walk) {
  mat4 X = m.X;
  m.X = X * mAt(c, yaw);
  if (walk) {
    m.st = S(0xd8a010, M_PLAIN, .5f);
    m.box({-.06f, 0, 0}, {.09f, .17f, .17f});
    m.st = S(0x101214, M_PLAIN, .4f);
    m.box({.032f, 0, 0}, {.004f, .145f, .145f}, 1);
    m.X = X;
    return;
  }
  m.st = S(0xd8a010, M_PLAIN, .5f);
  m.box({-.09f, 0, 0}, {.10f, .47f, .17f});
  for (int i = -1; i <= 1; i++) {
    m.st = S(0x141618, M_PLAIN, .4f);
    m.cyl({.01f, i * .3f, 0}, {.02f, i * .3f, 0}, .12f, .12f, 12);
    m.st = S(0xb88808, M_PLAIN, .5f);
    for (int k = 0; k < 6; k++) {
      float a = PI * k / 6 - .1f, e = PI * (k + 1) / 6 + .1f;
      vec3 p{.01f, i * .3f + sinf(a) * .13f, cosf(a) * .13f}, q{.01f, i * .3f + sinf(e) * .13f, cosf(e) * .13f};
      m.quad(q, p, p + vec3{.17f, -.02f, 0}, q + vec3{.17f, -.02f, 0});
    }
  }
  m.X = X;
}

void Kit::mastArm(bool mirror) {
  MB m = mb();
  float s = mirror ? -1.f : 1.f;
  m.st = S(0x4a5250, M_METAL, .55f, 0, .3f);
  m.cyl({0, 0, 0}, {0, .55f, 0}, .17f, .15f, 12);
  m.cyl({0, .55f, 0}, {0, 6.3f, 0}, .10f, .075f, 10);
  m.ball({0, 6.3f, 0}, {.09f, .09f, .09f}, 8, 5);
  std::vector<vec3> arm;
  for (int i = 0; i <= 6; i++) {
    float t = i / 6.f;
    arm.push_back({t * 6.4f, 5.35f + .42f * sinf(t * PI * .55f), 0});
  }
  for (int i = 0; i < 6; i++) m.cyl(arm[i], arm[i + 1], .05f - i * .003f, .047f - i * .003f, 7, false);
  for (float x : {2.2f, 4.6f}) m.cyl({0, 6.2f, 0}, {x, 5.62f, 0}, .008f, .008f, 4, false);
  for (float x : {3.3f, 6.1f}) {
    m.st = S(0x4a5250, M_METAL, .55f, 0, .3f);
    m.cyl({x, 5.5f, s * .1f}, {x, 5.72f, 0}, .022f, .022f, 5, false);
    housing(m, {x, 5.05f, s * .2f}, s * PI / 2, false);
  }
  housing(m, {.24f, 3.55f, 0}, 0, false);
  housing(m, {0, 2.55f, s * .2f}, s * PI / 2, true);
  solid(SOL_CYL, {0, 0, 0}, {.13f, 0, .13f}, 0, 0, 6.2f, 6.2f, SF_METAL, true);
}

void Kit::shortSignal() {
  MB m = mb();
  m.st = S(0x4a5250, M_METAL, .55f, 0, .3f);
  m.cyl({0, 0, 0}, {0, .4f, 0}, .14f, .12f, 12);
  m.cyl({0, .4f, 0}, {0, 3.6f, 0}, .06f, .055f, 9);
  m.ball({0, 3.62f, 0}, {.07f, .07f, .07f}, 8, 5);
  housing(m, {.2f, 3.0f, 0}, 0, false);
  housing(m, {.2f, 2.2f, 0}, 0, true);
  m.st = S(0x9aa0a2, M_METAL, .5f, 0, .5f);
  m.box({.05f, 1.1f, .1f}, {.05f, .09f, .04f});
  solid(SOL_CYL, {0, 0, 0}, {.09f, 0, .09f}, 0, 0, 3.6f, 3.6f, SF_METAL, true);
}

void Kit::cornerLamp(const Corner &c) {
  MB m = mb();
  m.X = mAt(c.p);
  Finish ir = S(0x3f4745, M_METAL, .55f, 0, .3f);
  m.st = ir;
  m.cyl({0, 0, 0}, {0, .18f, 0}, .26f, .24f, 8);
  m.cyl({0, .18f, 0}, {0, 1.0f, 0}, .19f, .13f, 8);
  m.cyl({0, 1.0f, 0}, {0, 8.4f, 0}, .10f, .065f, 10);
  vec2 out = norm((c.e0 + c.e1) * -1.f);
  vec3 o3{out.x, 0, out.y}, tip = vec3{0, 9.0f, 0} + o3 * 2.1f;
  m.cyl({0, 8.3f, 0}, tip, .04f, .032f, 7, false);
  m.roundBox(tip + o3 * .3f - vec3{0, .03f, 0}, {.32f, .08f, .32f}, .05f);
  m.st = S(0xffd9a0, M_GLOW, .5f, .5f);
  m.box(tip + o3 * .3f - vec3{0, .12f, 0}, {.22f, .02f, .22f});
  const Junction &j = gMap.node[c.node];
  int st = (int)roundf(47 - j.p.z / ST_P), av = (int)roundf((j.p.x - AV_X0) / AV_P);
  bool bw = fabsf(j.p.x - avX(clampi(av, 0, AV_N - 1))) > 3 || av < 0 || av >= AV_N;
  vec4 a = bw ? tBwayName : tAvName[av];
  vec3 ad = (bw ? vec3{BWAY_D.x, 0, BWAY_D.y} : vec3{0, 0, 1}) * (float)c.sz;
  auto blade = [&](float y, vec3 d, vec4 uv) {
    vec3 n = cross(d, vec3{0, 1, 0});
    m.st = S(0x0d5c36, M_PLAIN, .5f);
    vec3 p = d * .12f + vec3{0, y, 0};
    for (float s : {1.f, -1.f}) {
      vec3 q = p + n * (.012f * s) + (s < 0 ? d * .95f : vec3{});
      decal(m, q, d * (.95f * s), {0, .20f, 0}, uv);
    }
  };
  blade(3.15f, {c.sx * 1.f, 0, 0}, tStName[clampi(st, ST_LO, ST_HI)]);
  blade(3.42f, ad, a);
  for (int l : j.out)
    if (gMap.lane[l].phase == 1 && gMap.road[gMap.lane[l].road].back.empty()) {
      vec3 d;
      gMap.at(l, 0, &d);
      for (float q : {1.f, -1.f}) {
        vec3 n{0, 0, q}, r{q, 0, 0};
        decal(m, vec3{0, 2.62f, 0} + n * .11f - r * .45f, r * .9f, {0, .28f, 0}, dot(r, d) > 0 ? tOneWay : tOneWayL);
      }
      break;
    }
  solid(SOL_CYL, c.p, {.15f, 0, .15f}, 0, 0, 8, 8, SF_METAL, true);
}

// ---- what stands where along the kerbs. Pure data, so the traffic system can ask for the legal parking spaces of any block ----
bool Kit::stationAt(int av, int n) {
  return ((av == A8 || av == A7) && (n == 34 || n == 42 || n == 50 || n == 59)) || (av == A8 && n == 50) ||
         (av == A6 && (n == 34 || n == 42 || n == 47 || n == 57)) || (av == ALEX && (n == 33 || n == 42 || n == 51 || n == 59)) || (av == A5 && n == 53);
}

// ---- the plan: which building stands on which lot. Pure data from the block number, shared by the near and far versions ----
float Kit::centre(float x, float z) {
  float a = (x - 790) / 430, b = (z + 130) / 620;
  return expf(-a * a - b * b);
}

int Kit::useOf(char c) {
  const char *k = "TWLPAHOSMGBRCKQYF";
  const char *q = strchr(k, c);
  return q ? (int)(q - k) : 0;
}

const char *Kit::avenueMix(int a, int n) {
  switch (a) {
    case A12:
    case A11:
      return n > 53 ? "YYAGTPKR" : "YYGYTTKLRYF";
    case A10:
      return "TTTTRTAGTB";
    case A9:
      return "TTTTTTTRPBT";
    case A8:
      return n < 41 ? "LLHLTRBL" : n > 50 ? "THPAOTRB" : "TTRHOTTGH";
    case A7:
      return n < 41 ? "LLLLHLOB" : "HOSHOBTR";
    case A6:
      return n < 41 ? "LLOOLRB" : "SSSSOSH";
    case A5:
      return "OOOOBOPOR";
    case AMAD:
      return "OOOOSHOB";
    case APARK:
      return n > 45 ? "SSSSOSH" : "OOPOSPH";
    case ALEX:
      return "HOSPOHTB";
    case A3:
      return "SSASTASR";
    case A2:
      return "TTATTPTBT";
    default:
      return "AAPATSA";
  }
}

const char *Kit::middleMix(int i, int n) {
  float x = avX(i) + 88;
  if (n >= ST_HI) return "WWPWAWPW";
  switch (districtAt({x, 0, stZ(n) - 38})) {
    case DS_PIERS:
    case DS_HELLS:
      return i == A12 ? "YYGTYKYL" : i == A11 ? "TTYGTYKTF" : i == A10 ? "TTTWTTTGKTWC" : "TTTWTTWGLTKF";
    case DS_GARMENT:
      return "LLLLLLGLHLKLC";
    case DS_THEATER:
      return "MMHTWTWMGOHTC";
    case DS_MIDTOWN:
      return "OOHWOSGOQWOLC";
    case DS_TURTLE:
      return "WWWPWAWWTGF";
    case DS_UPPER:
      return "WWPWAWPW";
    default:
      return i == A3 || i >= A2 ? "TWTWAWTPGF" : "OPWWHAGSOQC";
  }
}

std::vector<uint8_t> Kit::faces(const Poly &q, const std::vector<Side> &yard) {
  std::vector<uint8_t> f;
  for (size_t i = 0; i < q.size(); i++) {
    vec2 a = q[i], b = q[(i + 1) % q.size()], m = (a + b) * .5f, d = norm(b - a), n{-d.y, d.x};
    uint8_t k = fabsf(n.y) > .995f ? FC_REAR : FC_PARTY;
    for (auto &s : yard)
      if (dot(n, s.n) > .999f && fabsf(dot(m - s.a, s.n)) < .08f) k = s.st >= 0 && !s.bway ? FC_STREET : FC_AVENUE;
    f.push_back(k);
  }
  return f;
}

Kit::Lot Kit::makeLot(const Poly &raw, int use, const std::vector<Side> &yard, Rng &r) {
  Lot o;
  o.p = wound(tidy(raw));
  o.face = faces(o.p, yard);
  o.use = use;
  o.seed = r.i(60);
  o.style = 0;
  o.corner = false;
  o.main = false;
  int fr = 0;
  for (auto f : o.face) {
    if (f >= FC_STREET) fr++;
    o.main |= f == FC_AVENUE;
  }
  o.corner = fr > 1;
  vec2 c{0, 0};
  for (vec2 q : o.p) c = c + q * (1.f / o.p.size());
  float k = centre(c.x, c.y), A = fabsf(polyArea(o.p));
  auto pick = [&](std::initializer_list<unsigned> l) { return *(l.begin() + r.i((int)l.size())); };
  o.G = 4.3f;
  o.F = 3.4f;
  o.mat = M_FACADE;
  o.wall = 0x8a4a36;
  o.trim = 0xa89c88;
  o.floors = 1;
  float setK = 0;
  bool plaza = false;
  switch (use) {
    case US_TENEMENT:
      o.floors = 3 + r.i(3);
      if (o.main) o.floors = 4 + r.i(2);
      o.style = r.chance(.25f) ? 7 : 0;
      o.wall = pick({0x7a3c2e, 0x8a4a36, 0x6e3a30, 0x9a5a40, 0xa8765a, 0xb89a78, 0x5c3630, 0xc0ae94, 0x8c5a48, 0x94867a, 0x7c4a3a});
      o.trim = pick({0xc8b8a0, 0x4a3a34, 0x2f5a4a, 0xa89c88, 0xd8ccb4, 0x6a2a24});
      break;
    case US_BROWNSTONE:
      o.floors = 2 + r.i(3);
      o.G = 4.1f;
      o.style = 7;
      o.wall = pick({0x6a4434, 0x5c3a2e, 0x7a5040, 0x8a6a58, 0xb8a890, 0x6e4238, 0x9a8878});
      o.trim = pick({0x5a3a2e, 0x8a6a58, 0xb0a08c, 0x3a2a24});
      break;
    case US_LOFT:
      o.floors = 6 + r.i(7) + (o.main ? 3 : 0) + (int)(k * 6);
      o.G = 5;
      o.style = 6;
      o.wall = pick({0x8a6a50, 0xa08468, 0x7a5040, 0x9c9080, 0xb0a288, 0x8c7460, 0x6e5a4c, 0xc0b298});
      o.trim = pick({0xb8ac98, 0x9a8c78, 0xc8bca4});
      setK = o.floors > 10 ? 4 : 0;
      break;
    case US_PREWAR:
      o.floors = 8 + r.i(7) + (int)(k * 3);
      o.style = r.chance(.5f) ? 1 : 7;
      o.wall = o.style == 1 ? pick({0xc0b49c, 0xa88e74, 0x9a9890, 0xd0c8b6}) : pick({0x7a4636, 0x8a5844, 0x6a4238, 0x946450});
      o.trim = 0xc4b8a0;
      o.G = 4.6f;
      setK = o.floors > 11 && A > 420 ? 3 : 0;
      break;
    case US_POSTWAR:
      o.floors = 14 + r.i(14) + (int)(k * 6);
      if (A < 380) o.floors = std::min(o.floors, 14);
      o.style = 2;
      o.wall = pick({0xd4d0c4, 0xb2b6b2, 0xb8a890, 0xa87a62, 0xcac6bc});
      o.trim = 0xd8d4cc;
      o.G = 4.4f;
      plaza = r.chance(.3f) && A > 800;
      break;
    case US_HOTEL:
      o.floors = 9 + r.i(9) + (int)(k * 14);
      o.style = pick({1, 1, 3, 4, 7});
      o.wall = o.style == 7 ? pick({0x7a4636, 0x8a5844}) : pick({0xb8ac94, 0xcfc9ba, 0x9c8474, 0x8e8c86});
      o.trim = 0xc8bca4;
      o.G = 5.2f;
      setK = o.floors > 13 && A > 420 ? 3.5f : 0;
      break;
    case US_OFFICE:
      o.floors = 11 + r.i(9) + (int)(k * 24);
      if (A < 420) o.floors = std::min(o.floors, 16);
      o.style = pick({1, 3, 3, 1, 4, 7});
      o.wall = o.style == 7 ? pick({0x7a4636, 0x84604c}) : pick({0xb4a890, 0x9ea09c, 0x8a7c6a, 0xd2cdbf, 0x9c7c68, 0xc9b68e});
      o.trim = 0xc0b49c;
      o.G = 5.4f;
      setK = o.floors > 12 && A > 420 ? 4 : 0;
      break;
    case US_SLAB:
      o.floors = 14 + r.i(10) + (int)(k * 22);
      if (A < 520) o.floors = std::min(o.floors, 20);
      o.G = 6;
      if (r.chance(.72f)) {
        o.mat = M_CURTAIN;
        o.F = 3.9f;
        o.style = pick({0, 1, 2, 3, 4, 5, 3, 2});
        o.wall = pick({0x6a7478, 0x4a4038, 0x9aa2a6, 0x2a2c30});
      } else {
        o.style = r.chance(.5f) ? 5 : 4;
        o.wall = pick({0xb0aca2, 0x9a968c, 0xc0bcb2, 0x8c8478});
      }
      o.trim = 0xa8a8a4;
      plaza = A > 900 && r.chance(.6f);
      break;
    case US_THEATRE:
      o.floors = 3;
      o.G = 5;
      o.style = 1;
      o.wall = pick({0xb8a888, 0xa8907a, 0x8a5844, 0xc4b498});
      o.trim = 0xd0c4a8;
      break;
    case US_GARAGE:
      o.floors = 3 + r.i(5);
      o.G = 4.6f;
      o.style = 4;
      o.wall = pick({0xa8a49a, 0x9a8a78, 0xb0a890});
      o.trim = 0x8c8880;
      break;
    case US_BANK:
      o.floors = 2 + r.i(2);
      o.G = 6;
      o.style = 1;
      o.wall = pick({0xc8c0ac, 0xb8b0a0, 0xd0c8b4});
      o.trim = 0xd8d0bc;
      break;
    case US_RETAIL:
      o.floors = r.i(2);
      o.style = 5;
      o.wall = pick({0xb0a898, 0x8c7a68, 0xc8c0b0, 0x6e6a66});
      o.trim = 0xb8b0a0;
      break;
    case US_SHED:
      o.floors = r.i(3);
      o.G = 5.2f;
      o.style = 6;
      o.wall = pick({0x8a5a44, 0x9a8a74, 0x7a7068, 0xa87a5a, 0x6e4a3c});
      o.trim = 0x9a9080;
      break;
    case US_FIRE:
      o.floors = 2;
      o.G = 4.8f;
      o.style = 7;
      o.wall = 0x8a3a2c;
      o.trim = 0xd0c4ac;
      break;
    case US_SITE:
      o.floors = 7 + r.i(9);
      o.style = 4;
      o.wall = 0x9a948a;
      break;
    default:
      o.floors = -1;
      break;
  }
  if (use == US_PARKING || use == US_POCKET) {
    o.G = o.H = 0;
    return o;
  }
  o.H = o.G + o.floors * o.F + (o.mat == M_CURTAIN ? .3f : .15f);
  if (use == US_RETAIL && !o.floors) o.H = o.G + .6f;
  if (use == US_SITE) {
    o.H = o.G + o.floors * o.F;
    return o;
  }
  auto addTier = [&](const Poly &p, float y0, float y1) {
    Tier t;
    t.p = wound(tidy(p));
    t.y0 = y0;
    t.y1 = y1;
    for (size_t i = 0; i < t.p.size(); i++) {
      vec2 d = norm(t.p[(i + 1) % t.p.size()] - t.p[i]);
      uint8_t f = FC_PARTY;
      for (size_t j = 0; j < o.p.size(); j++)
        if (dot(d, norm(o.p[(j + 1) % o.p.size()] - o.p[j])) > .999f) f = o.face[j];
      t.face.push_back(f);
    }
    o.tier.push_back(t);
  };
  auto cutBack = [&](float front, float side) {
    return insetPoly(o.p, [&](vec2 n) {
      float d = side;
      for (size_t j = 0; j < o.p.size(); j++) {
        vec2 e = norm(o.p[(j + 1) % o.p.size()] - o.p[j]);
        if (dot(n, {-e.y, e.x}) > .999f) d = o.face[j] >= FC_STREET ? front : o.face[j] == FC_REAR ? front * .8f : side;
      }
      return d;
    });
  };
  auto fy = [&](int f) { return o.G + f * o.F; };
  auto fits = [&](const Poly &p, float a) {
    if (p.size() < 3 || p.size() > 6 || fabsf(polyArea(p)) < a) return false;
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    }
    return hi.x - lo.x > 9 && hi.y - lo.y > 9;
  };
  if (plaza) {
    Poly t = cutBack(7.5f, 2.5f);
    if (fits(t, 380)) {
      addTier(t, 0, o.H);
      return o;
    }
  }  // a slab standing back on its plaza
  if (setK > 0) {  // wedding cake: the higher, the further back
    int f1 = std::min(o.floors - 2, 7 + r.i(5)), f2 = f1 + std::max(2, (int)((o.floors - f1) * r.r(.35f, .6f)));
    Poly a = cutBack(setK, r.chance(.6f) ? 0 : setK * .6f), b = cutBack(setK * 2 + 1, setK * .9f), c = cutBack(setK * 3.2f + 1, setK * 1.8f);
    addTier(o.p, 0, fits(a, 150) ? fy(f1) : o.H);
    if (fits(a, 150)) {
      bool more = fits(b, 150) && f2 < o.floors - 1;
      addTier(a, fy(f1), more ? fy(f2) : o.H);
      if (more) {
        int f3 = f2 + (o.floors - f2) * 2 / 3;
        bool top = fits(c, 150) && o.floors - f3 > 2 && f3 > f2 + 1;
        addTier(b, fy(f2), top ? fy(f3) : o.H);
        if (top) addTier(c, fy(f3), o.H);
      }
    }
    return o;
  }
  addTier(o.p, 0, o.H);
  return o;
}

float Kit::usual(int use) {
  static const float w[] = {7.6f, 6.4f, 19, 22, 30, 24, 28, 38, 27, 20, 18, 14, 30, 22, 17, 24, 10};
  return w[use];
}

std::vector<Kit::Lot> Kit::plan(const Block &b) {
  if (b.special == BK_SKATE) return skateLots(b.n);
  if (b.special != BK_CITY) return {};
  std::vector<Lot> out;
  Rng r(b.id * 97 + 11);
  int count[32] = {};
  auto once = [&](int u, int alt) {
    int lim = u == US_THEATRE ? 4 : u == US_GARAGE || u == US_BANK || u == US_FIRE || (u >= US_SITE && u != US_SHED) ? 1 : 99;
    return count[u]++ < lim ? u : alt;
  };
  for (auto &pad : b.pad) {
    Poly in = wound(tidy(insetPoly(pad, walkDepth)));
    if (in.size() < 3 || fabsf(polyArea(in)) < 40) continue;
    auto yard = sides(in);
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : in) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    }
    float dz = hi.y - lo.y, W = fabsf(polyArea(in)) / dz;
    int alt = b.i <= A9 || b.i >= A2 ? US_TENEMENT : b.n < 41 ? US_LOFT : US_OFFICE;
    auto put = [&](const Poly &p, int u) {
      if (p.size() < 3 || fabsf(polyArea(p)) < 24) return;
      if (fabsf(polyArea(p)) < 90 && u != US_TENEMENT && u != US_BROWNSTONE) u = US_RETAIL;
      out.push_back(makeLot(p, u, yard, r));
    };
    auto west = std::max_element(yard.begin(), yard.end(), [](const Side &p, const Side &q) { return -p.n.x * p.L < -q.n.x * q.L; }),
         east = std::max_element(yard.begin(), yard.end(), [](const Side &p, const Side &q) { return p.n.x * p.L < q.n.x * q.L; });
    // Cuts one end of the pad off as a row of lots facing the avenue and returns what is left.
    auto endRow = [&](const Poly &from, const Side &s, float deep, const char *mix) {
      vec2 q = s.a - s.n * deep;
      Poly strip = clipPoly(from, q, s.n), rest = clipPoly(from, q, s.n * -1.f);
      int u = once(useOf(mix[r.i((int)strlen(mix))]), alt);
      float z0 = std::min(s.a.y, s.b.y), z1 = std::max(s.a.y, s.b.y);
      if (z1 - z0 < 14) {
        put(strip, u);
        return rest;
      }
      std::vector<float> cut;
      std::vector<int> use = {u};
      float z = z0;
      bool whole = (u == US_SLAB || u == US_POSTWAR) && r.chance(.75f);
      while (!whole) {
        float w = usual(use.back()) * r.r(.8f, 1.2f);
        if (use.back() == US_TENEMENT) w = r.r(6.8f, 8.6f);
        if (z + w > z1 - 7) break;
        z += w;
        cut.push_back(z);
        use.push_back(once(r.chance(use.back() == US_TENEMENT ? .72f : .25f) ? use.back() : useOf(mix[r.i((int)strlen(mix))]), alt));
      }
      float a = lo.y - 9;
      for (size_t k = 0; k < use.size(); k++) {
        float e = k < cut.size() ? cut[k] : hi.y + 9;
        put(clipPoly(clipPoly(strip, {0, a}, {0, 1}), {0, e}, {0, -1}), use[k]);
        a = e;
      }
      return rest;
    };
    const char *mw = west->av >= 0 ? avenueMix(west->av, b.n)
                     : b.n < 41    ? "LLLOLB"
                                   : "HOSROHBT",
               *me = east->av >= 0 ? avenueMix(east->av, b.n)
                     : b.n < 41    ? "LLLOLB"
                                   : "HOSROHBT",
               *mm = middleMix(b.i, b.n);
    if (W < 16) {
      put(in, US_RETAIL);
      continue;
    }
    if (W < 44) {
      float zc = lerp(lo.y, hi.y, r.r(.42f, .58f));
      put(clipPoly(in, {0, zc}, {0, -1}), once(useOf(mw[r.i((int)strlen(mw))]), alt));
      put(clipPoly(in, {0, zc}, {0, 1}), once(useOf(me[r.i((int)strlen(me))]), alt));
      continue;
    }
    auto deepOf = [&](const char *m) { return strchr(m, 'S') && W > 100 ? r.r(34, 42) : strchr(m, 'O') ? r.r(27, 33) : r.r(23, 27); };
    float dw = std::min(deepOf(mw), W * .42f), de = std::min(deepOf(me), W * .42f);
    Poly mid = endRow(endRow(in, *west, dw, mw), *east, de, me);
    if (mid.size() < 3) continue;
    // the middle: two rows back to back, with a through lot now and then
    float xa = -1e9f, xb = 1e9f;
    for (vec2 q : mid) {
      if (q.x < (lo.x + hi.x) * .5f)
        xa = std::max(xa, q.x);
      else
        xb = std::min(xb, q.x);
    }
    const float zn = lerp(lo.y, hi.y, .5f);
    float x = -1e9f, at = xa;
    int nm = (int)strlen(mm);
    const bool low = strchr(mm, 'W') || strchr(mm, 'Y');
    auto slice = [&](const Poly &p, float a, float e) { return clipPoly(clipPoly(p, {a, 0}, {1, 0}), {e, 0}, {-1, 0}); };
    while (x < xb) {
      int u = useOf(mm[r.i(nm)]);
      bool through =
          (u == US_SLAB || u == US_OFFICE || u == US_HOTEL || u == US_POSTWAR || u == US_THEATRE || u == US_SITE) && r.chance(u == US_THEATRE ? .4f : .55f);
      float w = through ? usual(u) * r.r(.9f, 1.25f) : r.r(30, 48), e = at + w;
      if (xb - e < 20) e = 1e9f;
      if (through) {
        u = once(u, alt);
        put(slice(mid, x, e), u);
      } else
        for (int side = 0; side < 2; side++) {
          float deep = low ? r.r(15.5f, 18.5f) : r.r(20, 24);
          Poly row = clipPoly(slice(mid, x, e), {0, side ? hi.y - deep : lo.y + deep}, {0, side ? 1.f : -1.f});
          float p = x, q = at, end = std::min(e, xb);
          int v = useOf(mm[r.i(nm)]);
          for (int guard = 0; guard < 12; guard++) {
            v = once(v, alt);
            float lw = usual(v) * r.r(.88f, 1.15f), t = q + lw;
            if (v == US_TENEMENT || v == US_BROWNSTONE) t = q + r.r(6, 8);
            if (end - t < 6) t = e;
            Poly lot = slice(row, p, t);
            if (v == US_TENEMENT || v == US_BROWNSTONE || r.chance(.6f))
              put(lot, v);
            else {
              Poly dp = clipPoly(slice(mid, p, t), {0, side ? zn + .6f : zn - .6f}, {0, side ? 1.f : -1.f});
              put(dp, v);
            }
            if (t >= e) break;
            p = q = t;
            if (!r.chance(v == US_TENEMENT || v == US_BROWNSTONE ? .78f : .3f)) v = useOf(mm[r.i(nm)]);
          }
        }
      x = at = e;
    }
  }
  expose(out);
  return out;
}

void Kit::expose(std::vector<Lot> &out) {
  for (auto &l : out)
    for (size_t i = 0; i < l.p.size(); i++)
      if (l.face[i] == FC_PARTY) {
        vec2 a = l.p[i], d = norm(l.p[(i + 1) % l.p.size()] - a), m = (a + l.p[(i + 1) % l.p.size()]) * .5f + vec2{-d.y, d.x} * .8f;
        bool hid = false;
        for (auto &q : out)
          if (&q != &l && q.H > 0 && inside(q.p, m)) hid = true;
        if (!hid) {
          l.face[i] = FC_REAR;
          for (auto &t : l.tier)
            for (size_t k = 0; k < t.p.size(); k++)
              if (dot(norm(t.p[(k + 1) % t.p.size()] - t.p[k]), d) > .999f) t.face[k] = FC_REAR;
        }
      }
}

bool Kit::inside(const Poly &p, vec2 q) {
  for (size_t i = 0; i < p.size(); i++) {
    vec2 e = p[(i + 1) % p.size()] - p[i], v = q - p[i];
    if (e.x * v.y - e.y * v.x > 0) return false;
  }
  return p.size() > 2;
}

const char *Kit::tradesAt(vec2 c, bool ave) {
  int av = (int)clampf(roundf((c.x - AV_X0) / AV_P), 0, AV_N - 1), d = districtAt({c.x, 0, c.y});
  if (d == DS_GARMENT) return ave && av == A8 ? "dpfsvemy" : "ffffodym";
  if (d == DS_THEATER) return ave ? "ssterydvpxc" : "rrbbtyr";
  if (d == DS_MIDTOWN) return av == A5 || av == AMAD ? "qqqcjhx" : "yydoxqqjcr";
  if (av == A8) return "svdpebtsy";
  if (av == A9 || av == A10) return "gdprbbrlnxm";
  if (av <= A11) return "dbm";
  if (av >= A2) return "bbrrdnlyxmp";
  return ave ? "ydoxrnjhec" : "rrybl";
}

std::vector<Kit::Module> Kit::modules(const Lot &l, size_t e, int salt) {
  std::vector<Module> o;
  vec2 a = l.p[e], c = l.p[(e + 1) % l.p.size()];
  const float w = len(c - a);
  bool ave = l.face[e] == FC_AVENUE;
  Rng r(l.seed * 131 + salt * 7 + (int)e * 17 + (int)(a.x * 3 + a.y));
  vec2 mid = (a + c) * .5f;
  const char *tr = tradesAt(mid, ave);
  int hand = r.i(89);
  float x = 0;
  auto put = [&](int k, float mw, int art = 0) {
    o.push_back({k, x, mw, art});
    x += mw;
  };
  auto deep = [&](float x0, float x1) {
    vec2 d = norm(c - a), n{-d.y, d.x};
    return inside(l.p, a + d * (x0 + .1f) - n * 4.f) && inside(l.p, a + d * (x1 - .1f) - n * 4.f);
  };  // room for a modelled interior
  auto shopsTo = [&](float end, float pitch, const char *t) {
    float W = end - x;
    if (W < 2.6f) {
      if (W > .05f) put(MD_WALL, W);
      return;
    }
    int n = std::max(1, (int)roundf(W / pitch));
    float q = W / n;
    for (int i = 0; i < n; i++) {
      static const char *old = "dopevcolxoxmnodyhjnqxgf";
      int k = r.i(23);
      if (q > 5.4f && q < 9.5f && r.chance(.26f) && strchr(t, old[k]) && deep(x, x + q))
        put(MD_OLD, q, k);
      else
        put(MD_SHOP, q, dealShop(t, hand, salt));
    }
  };
  auto wallTo = [&](float end) {
    if (end - x > .05f) put(MD_WALL, end - x);
  };
  if (w < 1.2f) {
    put(MD_WALL, w);
    return o;
  }
  // on a side street the shops of a corner building stop a few metres round the corner
  bool cornerSide = l.corner && !ave && l.main, first = cornerSide && l.face[(e + l.p.size() - 1) % l.p.size()] == FC_AVENUE;
  if (cornerSide && w > 12 && l.use != US_THEATRE && l.use != US_BANK && l.use != US_RETAIL && l.use != US_SLAB) {
    float sw = std::min(w * .35f, r.r(5, 7));
    int extra = l.use == US_LOFT || (l.use == US_OFFICE && r.chance(.6f)) ? (r.chance(.5f) ? MD_DOCK : MD_GATE)
                : l.use == US_PREWAR || l.use == US_POSTWAR               ? MD_APT
                : l.use == US_GARAGE                                      ? MD_GARAGE
                : l.use == US_HOTEL                                       ? MD_LOBBY
                                                                          : MD_DOOR;
    float ew = extra == MD_DOOR ? 1.8f : extra == MD_APT ? 5 : extra == MD_GATE ? 5 : 7;
    ew = std::min(ew, w - sw - 1);
    if (first) {
      shopsTo(sw, 6, tr);
      wallTo(lerp(sw, w - ew, r.r(.4f, 1)));
      put(extra, ew);
      wallTo(w);
    } else {
      wallTo(lerp(0, w - sw - ew, r.r(0, .6f)));
      put(extra, ew);
      wallTo(w - sw);
      shopsTo(w, 6, tr);
    }
    return o;
  }
  switch (l.use) {
    case US_TENEMENT:
      if (ave || r.chance(.30f)) {
        bool lf = r.chance(.5f);
        if (lf) put(MD_DOOR, 1.7f);
        shopsTo(lf ? w : w - 1.7f, 6.4f, tr);
        if (!lf) put(MD_DOOR, w - x);
      } else if (w > 6.6f && w < 9.5f && r.chance(.55f))
        put(MD_STOOP, w);
      else {
        float q = r.r(.2f, .6f) * (w - 2);
        wallTo(q);
        put(MD_DOOR, 1.8f);
        wallTo(w);
      }
      break;
    case US_BROWNSTONE:
      if (w > 5.6f && w < 9.5f && r.chance(.74f))
        put(MD_STOOP, w);
      else if (r.chance(.5f))
        put(MD_SHOP, w, dealShop("rbynl", hand, salt));
      else {
        wallTo(w * .3f);
        put(MD_DOOR, 1.8f);
        wallTo(w);
      }
      break;
    case US_LOFT: {
      float dk = w > 13 && !ave ? 7 : 0, lb = w > 10 ? 3.4f : 0;
      if (dk > 0 && r.chance(.5f)) {
        put(r.chance(.6f) ? MD_DOCK : MD_GATE, dk);
        dk = 0;
      }
      shopsTo(x + (w - x - dk - lb) * .5f, 6, tr);
      if (lb > 0) put(MD_LOBBY, lb, r.i(6));
      shopsTo(w - dk, 6, tr);
      if (dk > 0) put(r.chance(.6f) ? MD_DOCK : MD_GATE, dk);
    } break;
    case US_PREWAR:
    case US_POSTWAR: {
      float lb = std::min(w, l.use == US_PREWAR ? 5.f : 8.f);
      if (ave && l.corner)
        shopsTo(w, 6.6f, tr);
      else if (ave) {
        shopsTo((w - lb) * .5f, 6.6f, tr);
        put(MD_APT, lb, r.i(6));
        shopsTo(w, 6.6f, tr);
      } else {
        wallTo((w - lb) * .5f);
        put(MD_APT, lb, r.i(6));
        wallTo(w);
      }
    } break;
    case US_HOTEL: {
      float lb = std::min(w, 9.5f);
      int k = (l.seed + salt) % 6;
      shopsTo((w - lb) * .5f, 7, "rbytr");
      put(MD_HOTEL, lb, k);
      shopsTo(w, 7, "rbsyr");
    } break;
    case US_OFFICE: {
      float lb = std::min(w, w > 24 ? 9.f : 6.f);
      if (ave)
        shopsTo((w - lb) * .5f, 7.2f, tr);
      else
        wallTo((w - lb) * (r.chance(.5f) ? .5f : .2f));
      put(MD_LOBBY, lb, r.i(6));
      if (ave)
        shopsTo(w, 7.2f, tr);
      else if (w - x > 8) {
        wallTo(w - 6);
        put(r.chance(.5f) ? MD_GATE : MD_DOCK, 6);
      } else
        wallTo(w);
    } break;
    case US_SLAB: {
      int n = std::max(1, (int)roundf(w / 9));
      for (int i = 0; i < n; i++) put(MD_LOBBY, w / n, i == n / 2 ? r.i(6) : -1);
    } break;
    case US_THEATRE:
      if (w < 11)
        shopsTo(w, 6, "t");
      else {
        float tw = std::min(w, 20.f);
        wallTo((w - tw) * .5f);
        put(MD_THEATRE, tw, (l.seed + salt) % 8);
        wallTo(w);
      }
      break;
    case US_GARAGE: {
      float g = std::min(w, 8.f);
      bool lf = r.chance(.5f);
      if (!lf) wallTo(w - g);
      put(MD_GARAGE, g);
      wallTo(w);
    } break;
    case US_BANK:
      put(MD_BANK, w);
      break;
    case US_FIRE:
      put(MD_FIRE, w);
      break;
    case US_SHED: {
      int n = std::max(1, (int)(w / 6));
      for (int i = 0; i < n; i++) put(r.chance(.8f) ? MD_GATE : MD_WALL, w / n, i ? 0 : 1);
    } break;
    default:
      shopsTo(w, 7.5f, ave ? tr : "rdmyl");
      break;
  }
  return o;
}
