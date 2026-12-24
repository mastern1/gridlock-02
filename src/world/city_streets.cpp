// Kit: street furniture, pavements, road markings and the edge of the map.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

#include "core/math.h"
#include "map/map.h"
#include "map/roads.h"
#include "render/mesh.h"
#include "world/kit.h"
#include "world/world_types.h"

Kit::Street Kit::furnish(const Block &b, const std::vector<Lot> &lots) {
  Street o;
  Rng r(b.id * 53 + 29);
  const bool city = b.special == BK_CITY || b.special == BK_SKATE;
  int ds = districtAt({(b.x0 + b.x1) * .5f, 0, (b.z0 + b.z1) * .5f});
  bool green = ds == DS_HELLS || ds == DS_TURTLE || ds == DS_UPPER || ds == DS_EAST;
  int steam = 0;
  for (auto &pad : b.pad) {
    auto ss = sides(pad);
    for (auto &s : ss) {
      const bool own = city && !(b.special == BK_SKATE && s.st == 47);
      std::vector<Cut> cut;
      std::vector<vec2> busy, kerb, roof;
      const float L = s.L;
      auto at = [&](float d, float in) {
        vec2 p = s.a + s.d * d - s.n * in;
        return vec3{p.x, CURB, p.y};
      };
      auto open = [&](const std::vector<vec2> &v, float a, float e) {
        for (vec2 q : v)
          if (a < q.y && e > q.x) return false;
        return true;
      };
      auto tall = [](int k) { return (k >= PR_TREE_A && k <= PR_TREE_C) || k == PR_SHELTER || k == PR_NEWSSTAND || k == PR_CART || k == PR_HOTDOG; };
      auto put = [&](int k, float d, float in, float yaw, float half) {
        if (d - half < 2.2f || d + half > L - 2.2f || !open(busy, d - half, d + half) || (tall(k) && !open(roof, d - half - .8f, d + half + .8f))) return false;
        o.item.push_back({k, at(d, in), yaw});
        busy.push_back({d - half, d + half});
        return true;
      };
      if (L > 9)
        for (float d : {2.9f, L - 2.9f}) cut.push_back({d - .8f, d + .8f});
      bool shut = ramp57(s, (s.a.x + s.b.x) * .5f) || (b.i == A10 && b.special == BK_SKATE && s.st == 47);
      busy.push_back({0, 4.2f});
      busy.push_back({L - 4.2f, L});
      kerb.push_back({0, 6.5f});
      kerb.push_back({L - 6.5f, L});
      const bool ave = s.av >= 0 || s.bway;
      float ny = yawTo(s.n), in = yawTo(s.n * -1.f);
      if (own)
        for (auto &l : lots)
          for (size_t e = 0; e < l.p.size(); e++)
            if (l.face[e] >= FC_STREET) {  // what the buildings need at the kerb
              vec2 a = l.p[e], c = l.p[(e + 1) % l.p.size()];
              if (dot(norm(c - a), s.d) < .999f || fabsf(dot(a - s.a, s.n) + s.walk) > .2f) continue;
              float s0 = dot(a - s.a, s.d);
              auto need = [&](float m, float half) {
                if (m - half > 5 && m + half < L - 5 && !shut) {
                  cut.push_back({m - half, m + half});
                  busy.push_back({m - half - .5f, m + half + .5f});
                  kerb.push_back({m - half - 1, m + half + 1});
                }
              };
              if (l.use == US_PARKING) {
                need(s0 + len(c - a) * .5f, 3);
                continue;
              }
              if (l.use == US_POCKET) continue;
              auto shed = [&] {
                float w = len(c - a);
                int n = (int)(w / 3);
                roof.push_back({s0, s0 + w});
                for (int k = 0; k < n; k++) o.item.push_back({PR_SHED, at(s0 + (w - n * 3) * .5f + 1.5f + k * 3, s.walk), ny});
              };
              if (l.use == US_SITE) {
                shed();
                continue;
              }
              if (l.tier.empty() || fabsf(polyArea(l.tier[0].p)) < fabsf(polyArea(l.p)) * .98f) continue;
              for (auto &m : modules(l, e, b.id)) {
                float c0 = s0 + m.x + m.w * .5f;
                if (drives(m.kind))
                  need(m.kind == MD_GATE ? s0 + m.x + (m.w - std::min(m.w - 1.4f, 4.2f)) * .4f + std::min(m.w - 1.4f, 4.2f) * .5f : c0,
                       m.kind == MD_GARAGE ? 3.2f : 2.3f);
                if (m.kind == MD_APT) busy.push_back({c0 - 2.2f, c0 + 2.2f});
                if (m.kind == MD_HOTEL || m.kind == MD_THEATRE) {
                  busy.push_back({c0 - 4, c0 + 4});
                  if (!shut && c0 > 12 && c0 < L - 12) {
                    vec2 p = s.a + s.d * c0 + s.n * 1.15f;
                    o.spot.push_back({{p.x, 0, p.y}, 0, 1});
                    kerb.push_back({c0 - 6, c0 + 6});
                    busy.push_back({c0 - 5, c0 + 5});
                  }
                }
                if (m.kind == MD_DOCK && c0 > 12 && c0 < L - 12 && !shut) {
                  vec2 p = s.a + s.d * c0 + s.n * 1.3f;
                  o.spot.push_back({{p.x, 0, p.y}, 0, 2});
                  kerb.push_back({c0 - 5, c0 + 5});
                  busy.push_back({c0 - 4.5f, c0 + 4.5f});
                }
              }
              if (l.floors > 4 && len(c - a) > 11 && l.seed % 11 == 0 && l.use != US_THEATRE && l.use != US_HOTEL && l.use != US_SLAB) {
                auto ms = modules(l, e, b.id);
                if (std::none_of(ms.begin(), ms.end(), [&](auto &m) { return drives(m.kind); })) shed();
              }  // a sidewalk shed, but never with its posts in a driveway
            }
      if (s.st == 57 && shut) {
        o.cut.push_back(cut);
        continue;
      }
      bool right = s.av >= 0 && avDir(s.av) != 0 ? (avDir(s.av) > 0) == (s.n.x < 0) : true;
      float first = s.av >= 0 && avDir(s.av) > 0 ? 1 : 0;  // on the right of one-way traffic; buses stop just past the corner
      if (own && L > 40) {
        for (int e = 0; e < 2 && s.av >= 0; e++) {
          int n = (e == 0) == (s.d.y > 0) ? b.n + 1 : b.n;
          if (stationAt(s.av, n) && (s.n.x < 0) == (n & 1)) {
            float d = e ? L - 9.4f : 9.4f;
            o.item.push_back({IT_SUBWAY, at(d, .55f), yawTo(s.d) + (e ? 0 : PI)});
            busy.push_back({d - 3.4f, d + 3.4f});
            for (int k = 0; k < 3; k++) {
              float v = e ? L - 18.f - k * 3.4f : 18.f + k * 3.4f;
              o.item.push_back({IT_VENT, at(v, 1.7f), yawTo(s.d)});
            }
          }
        }
        if (s.av >= 0 && s.av != A12 && s.av != A11 && s.av != APARK && right && (b.n % 2 == 0 || s.av == A5)) {
          float d = first > 0 ? L - 13.5f : 13.5f;
          if (s.av >= 0 && put(PR_SHELTER, d, 1.35f, faceTo(s.n), 3)) kerb.push_back({d - 11, d + 11});
        }
        float h = L * (r.chance(.5f) ? .36f : .63f);
        for (int k = 0; k < 6; k++)
          if (put(PR_HYDRANT, h, .55f, ny, .7f)) {
            kerb.push_back({h - 3.6f, h + 3.6f});
            break;
          } else
            h += 1.7f;
        for (float d = 15; d < L - 9; d += ave ? 26 : 31)
          for (int k = 0; k < 5; k++)
            if (put(PR_LAMP, d + k * 1.3f, .5f, ny, .5f)) break;
        for (int k = 0; k < 2; k++)
          if (r.chance(ave ? .8f : .45f)) put(PR_TRASH, k ? L - 5.2f : 5.2f, .7f, 0, .5f);
        if (ave) {
          float d = r.chance(.5f) ? 6.6f : L - 9.2f;
          int n = 3 + r.i(3);
          if (open(busy, d - .4f, d + n * .56f))
            for (int k = 0; k < n; k++) put(newsKind(r.i(4)), d + k * .56f, .55f, in, .27f);
          if (r.chance(.4f)) put(PR_MAILBOX, L * .5f - 8 + r.r(-4, 4), .6f, in, .5f);
          if (r.chance(.7f)) {
            float p = L * r.r(.3f, .7f);
            if (put(PR_PHONE, p, .7f, in, .45f) && r.chance(.5f)) put(PR_PHONE, p + .95f, .7f, in, .45f);
          }
        }
        bool mid = ds == DS_MIDTOWN || ds == DS_THEATER || ds == DS_EAST || ds == DS_GARMENT;
        if (mid && s.av >= A8 && s.av <= ALEX) {
          if (r.chance(.30f)) put(PR_NEWSSTAND, r.chance(.5f) ? 12.f : L - 12.f, 1.15f, in, 2.2f);
          for (int k = 0; k < 2; k++)
            if (r.chance(.32f)) put(r.chance(.5f) ? PR_HOTDOG : PR_CART, k ? L - 7.6f : 7.6f, 1.0f, faceTo(s.n), 1.3f);
        }
        if ((s.av == A9 || s.av == A2 || ds == DS_TURTLE) && r.chance(.3f)) put(PR_BIKERACK, L * r.r(.25f, .75f), .9f, ny + PI / 2, 1.4f);
        if (mid && ave && r.chance(.35f))
          for (int k = 0; k < 4; k++) put(PR_PLANTER, L * .5f + (k - 1.5f) * 2.6f, .75f, r.r(0, 6), .6f);
        float td = green ? 9.5f : ds == DS_MIDTOWN ? 13.f : 17.f;
        if (s.av == A7 || s.av == A8 || s.bway || (ds == DS_GARMENT && !ave)) td = 26;
        for (float d = r.r(6, 10); d < L - 6; d += td * r.r(.85f, 1.2f))
          if (r.chance(.88f)) put(PR_TREE_A + r.i(3), d, 1.0f, r.r(0, 6), .85f);
        if (!ave && !shut)
          for (int k = 0; k < 4; k++)
            if (r.chance(green ? .55f : .4f)) put(PR_GARBAGE, r.r(8, L - 8), .75f, yawTo(s.d) + (r.chance(.5f) ? PI : 0), 1.0f);
        for (float d = r.r(9, 14); d < L - 8; d += ave ? 38 : 24) put(PR_SIGNPOST, d, .45f, yawTo(s.d), .25f);
        if (own && s.st != 57)
          for (auto &l : lots)
            if (l.tier.size() && l.seed % 4 == 1 && (l.use == US_TENEMENT || l.use == US_RETAIL))
              for (size_t e = 0; e < l.p.size(); e++) {
                vec2 a = l.p[e], c = l.p[(e + 1) % l.p.size()];
                if (dot(norm(c - a), s.d) < .999f || fabsf(dot(a - s.a, s.n) + s.walk) > .2f) continue;
                auto ms = modules(l, e, b.id);
                for (auto &q : ms)
                  if (q.kind == MD_SHOP || q.kind == MD_OLD) {
                    float d = dot(a - s.a, s.d) + q.x + q.w - .7f;
                    if (d > 5 && d < L - 5) o.item.push_back({PR_AFRAME, at(d, s.walk - .95f), yawTo(s.d) + r.r(-.2f, .2f)});
                    break;
                  }
              }
      }
      // parking: a car every 6.2 m where nothing forbids it
      float hw = s.av >= 0 ? avHW(s.av) : s.bway ? BWAY_HW : stHW(clampi(s.st, ST_LO, ST_HI));
      bool park = !shut && s.av != A12 && (ave || hw < 8) && L > 24 && (s.st < 0 || (s.st > ST_LO && s.st < ST_HI));
      vec2 way = s.d * -1.f;
      if (s.av >= 0 && avDir(s.av)) way = {0, (float)-avDir(s.av)};
      if (s.st >= 0 && stDir(s.st)) way = {(float)stDir(s.st), 0};
      if (s.bway) way = BWAY_D;
      float wy = yawTo(way);
      for (auto &q : o.spot)
        if (q.yaw == 0 && q.want) q.yaw = wy != 0 ? wy : 1e-5f;
      if (park && own && !ave && !steam && r.chance(.12f)) {
        float d = L * r.r(.3f, .7f);
        if (open(kerb, d - 1, d + 1)) {
          steam = 1;
          o.item.push_back({IT_STEAM, at(d, -1.1f), 0});
          kerb.push_back({d - .6f, d + .6f});
        }
      }
      if (park) {
        int n = 0;
        for (float d = 9.6f; d < L - 9.4f; d += 6.1f) {
          if (!open(kerb, d - 2.6f, d + 2.6f)) continue;
          vec2 p = s.a + s.d * d + s.n * 1.15f;
          o.spot.push_back({{p.x, 0, p.y}, wy, 0});
          if (own && ave && !(n++ & 1)) put(PR_METER, d + 2.9f, .4f, wy, .15f);
        }
      }

      o.cut.push_back(cut);
    }
  }
  for (auto &l : lots)
    if (l.use == US_PARKING)
      for (auto &q : stalls(l)) o.spot.push_back(q);
  return o;
}

void Kit::kerbSpots(const Block &b, std::vector<Spot> &out) {
  out = furnish(b, plan(b)).spot;
  out.erase(std::remove_if(out.begin(), out.end(), [](const Spot &q) { return inPark(q.p.x, q.p.z); }), out.end());
  if (b.special == BK_SKATE)
    for (auto &q : skateCars())
      if ((q.p.z < 0) == (b.n == 47)) out.push_back(q);
  out.erase(std::remove_if(out.begin(), out.end(), [](const Spot &q) { return q.p.x > 246 && q.p.x < 266 && fabsf(q.p.z - 1027.5f) < 11; }), out.end());
}

// ---- pavement ----
void Kit::pavement(const Poly &pad, const std::vector<std::vector<Cut>> &cuts, size_t first, bool solidToo) {
  const Finish top = S(0xb4aca0, M_SIDEWALK, .9f), kerb = S(0xa09a92, M_STONE, .8f, 0, 1);
  if (farView) {
    padPoly(pad, CURB, top, kerb, CURB);
    return;
  }
  auto ss = sides(pad);
  size_t n = ss.size();
  const float rim = 1.2f, ks = .16f;
  Poly in = wound(insetPoly(pad, [&](vec2) { return rim; }));
  if (in.size() < 3) {
    padPoly(pad, CURB, top, kerb, CURB);
    if (solidToo) solidPoly(pad, 0, CURB, SF_CONCRETE);
    return;
  }
  padPoly(in, CURB, top, Finish(), 0);
  if (solidToo) solidPoly(in, 0, CURB, SF_CONCRETE, true);
  MB m = mb();
  auto P = [&](vec2 q, float y) { return vec3{q.x, y, q.y}; };
  std::vector<float> cut0(n), cut1(n);
  struct Arc {
    vec2 c;
    float r, a0, a1;
  };
  std::vector<Arc> arc(n);
  for (size_t i = 0; i < n; i++) {  // corner i sits between side i-1 and side i
    const Side &p = ss[(i + n - 1) % n], &q = ss[i];
    float turn = acosf(clampf(dot(p.d, q.d), -1, 1)), rr = 2.0f, t = rr * tanf(turn * .5f), cap = std::min(p.L, q.L) * .3f;
    if (t > std::min(cap, 3.2f)) {
      t = std::min(cap, 3.2f);
      rr = t / tanf(turn * .5f);
    }
    vec2 c = q.a + q.d * t - q.n * rr;
    arc[i] = {c, rr, atan2f(p.n.y, p.n.x), 0};
    arc[i].a1 = arc[i].a0 - turn;
    cut1[(i + n - 1) % n] = t;
    cut0[i] = t;
    int k = std::max(2, (int)(turn / .26f));
    vec2 hub = in.size() == n ? q.a - (q.n + p.n) * (rim / (1 + dot(p.n, q.n))) : c;
    for (int j = 0; j < k; j++) {
      float a = lerp(arc[i].a0, arc[i].a1, (float)j / k), e = lerp(arc[i].a0, arc[i].a1, (j + 1.f) / k);
      vec2 u{cosf(a), sinf(a)}, v{cosf(e), sinf(e)};
      vec2 A = c + u * rr, B = c + v * rr, A1 = c + u * (rr - ks), B1 = c + v * (rr - ks);
      m.st = kerb;
      m.quad(P(A, 0), P(B, 0), P(B, CURB), P(A, CURB));
      m.quad(P(A, CURB), P(B, CURB), P(B1, CURB), P(A1, CURB));
      m.st = top;
      uint32_t w = m.vert(P(A1, CURB), {0, 1, 0}, A1);
      m.vert(P(B1, CURB), {0, 1, 0}, B1);
      m.vert(P(hub, CURB), {0, 1, 0}, hub);
      m.tri(w, w + 1, w + 2);
      if (j == 0) {
        vec2 z = p.b - p.d * t - p.n * rim;
        w = m.vert(P(A1, CURB), {0, 1, 0}, A1);
        m.vert(P(hub, CURB), {0, 1, 0}, hub);
        m.vert(P(z, CURB), {0, 1, 0}, z);
        m.tri(w, w + 1, w + 2);
      }
      if (j == k - 1) {
        vec2 z = q.a + q.d * t - q.n * rim;
        w = m.vert(P(B1, CURB), {0, 1, 0}, B1);
        m.vert(P(z, CURB), {0, 1, 0}, z);
        m.vert(P(hub, CURB), {0, 1, 0}, hub);
        m.tri(w, w + 1, w + 2);
      }
    }
    if (solidToo) solid(SOL_CYL, {c.x, 0, c.y}, {rr, 0, rr}, 0, 0, CURB, CURB, SF_CONCRETE, true);
  }
  for (size_t i = 0; i < n; i++) {
    const Side &s = ss[i];
    std::vector<Cut> c = first + i < cuts.size() ? cuts[first + i] : std::vector<Cut>();
    std::sort(c.begin(), c.end(), [](Cut a, Cut b) { return a.s0 < b.s0; });
    float at = cut0[i], end = s.L - cut1[i], yaw = yawTo(s.d);
    auto Q = [&](float d, float inn) { return s.a + s.d * d - s.n * inn; };
    auto level = [&](float a, float b) {
      if (b - a < .02f) return;
      m.st = kerb;
      m.quad(P(Q(a, 0), 0), P(Q(b, 0), 0), P(Q(b, 0), CURB), P(Q(a, 0), CURB));
      m.quad(P(Q(a, 0), CURB), P(Q(b, 0), CURB), P(Q(b, ks), CURB), P(Q(a, ks), CURB));
      m.st = top;
      m.quad(P(Q(a, ks), CURB), P(Q(b, ks), CURB), P(Q(b, rim), CURB), P(Q(a, rim), CURB));
      if (solidToo) {
        vec2 k = Q((a + b) * .5f, rim * .5f);
        solid(SOL_BOX, {k.x, 0, k.y}, {(b - a) * .5f, 0, rim * .5f + .01f}, yaw, 0, CURB, CURB, SF_CONCRETE, true);
      }
    };
    for (auto &q : c) {
      float a = std::max(q.s0, at), b = std::min(q.s1, end);
      if (b - a < .5f) continue;
      level(at, a);
      const float lo = .015f, fl = .28f;
      m.st = S(0xa49c90, M_SIDEWALK, .9f);
      m.quad(P(Q(a + fl, 0), lo), P(Q(b - fl, 0), lo), P(Q(b, rim), CURB), P(Q(a, rim), CURB));
      m.st = top;
      for (int k = 0; k < 2; k++) {
        vec2 e = Q(k ? b : a, 0), f = Q(k ? b - fl : a + fl, 0), g = Q(k ? b : a, rim);
        uint32_t w = m.vert(P(e, CURB), {0, 1, 0}, e);
        m.vert(P(f, lo), {0, 1, 0}, f);
        m.vert(P(g, CURB), {0, 1, 0}, g);
        m.tri(w, w + 1, w + 2);
        m.st = kerb;
        w = m.vert(P(e, 0), P(s.n, 0), {0, 0});
        m.vert(P(f, lo), P(s.n, 0), {.3f, 0});
        m.vert(P(e, CURB), P(s.n, 0), {0, .14f});
        m.tri(w, w + 1, w + 2);
        m.st = top;
      }
      if (solidToo) {
        vec2 k = Q((a + b) * .5f, rim * .5f);
        solid(SOL_WEDGE, {k.x, 0, k.y}, {rim * .5f + .01f, 0, (b - a) * .5f}, yawTo(s.n * -1.f), 0, lo, CURB, SF_CONCRETE, true);
      }
      at = b;
    }
    level(at, end);
  }
}

void Kit::walks(const Block &b, bool solidToo) {
  Street st;
  if (!farView) st = furnish(b, {});
  size_t k = 0;
  for (auto &p : b.pad) {
    pavement(p, st.cut, k, solidToo);
    k += sides(p).size();
  }
}

// ---- the roadway: asphalt and everything painted on it ----
void Kit::roads(float x0, float x1, float z0, float z1) {
  MB m = mb();
  m.st = S(0x3a3a3c, M_ASPHALT, .9f);
  m.quad({x0, 0, z1}, {x1, 0, z1}, {x1, 0, z0}, {x0, 0, z0});
  const float y = farView ? .045f : .012f;
  Finish white = S(0xd8d6cc, M_PAINT, .7f), yellow = S(0xd8a828, M_PAINT, .7f);
  auto mine = [&](vec3 p) { return p.x >= x0 && p.x < x1 && p.z >= z0 && p.z < z1; };
  m.st = white;
  auto bar = [&](vec3 c, vec3 d, float hl, float hw) {
    if (!mine(c)) return;
    vec3 n{-d.z * hw, 0, d.x * hw}, e = d * hl;
    c.y = y;
    m.quad(c - e + n, c + e + n, c + e - n, c - e - n);
  };  // a painted rectangle along d
  auto stencil = [&](vec3 c, vec3 d, float w, float h, vec4 uv, bool half) {
    if (!mine(c) || farView) return;
    vec3 r{-d.z, 0, d.x};
    c.y = y + .002f;
    m.st = S(half ? vec3{.75f, .75f, .72f} : vec3{.85f, .85f, .82f}, M_SIGN, .8f);
    m.quadUV(c - r * (w * .5f) - d * (h * .5f), c + r * (w * .5f) - d * (h * .5f), c + r * (w * .5f) + d * (h * .5f), c - r * (w * .5f) + d * (h * .5f), uv);
    m.st = white;
  };
  for (size_t id = 0; id < gMap.road.size(); id++) {
    const Road &q = gMap.road[id];
    if (q.kind == RK_BRIDGE || q.kind == RK_JERSEY) continue;
    vec3 a = q.p[0], b = q.p.back();
    if (std::max(a.x, b.x) < x0 - 20 || std::min(a.x, b.x) > x1 + 20 || std::max(a.z, b.z) < z0 - 20 || std::min(a.z, b.z) > z1 + 20) continue;
    vec3 d = b - a;
    float L = len(d);
    d = d / L;
    vec3 r{-d.z, 0, d.x};
    bool two = !q.back.empty(), ave = q.kind == RK_AVENUE;
    int av = ave ? (int)roundf((a.x - AV_X0) / AV_P) : -1;
    Rng rg((int)id * 31 + 7);
    auto edge = [&](int nd) {
      const Junction &j = gMap.node[nd];
      return std::min(fabsf(d.x) > .05f ? j.rx / fabsf(d.x) : 1e9f, fabsf(d.z) > .05f ? j.rz / fabsf(d.z) : 1e9f);
    };
    float e0 = edge(q.n0), e1 = L - edge(q.n1);
    bool sg0 = gMap.node[q.n0].signal, sg1 = gMap.node[q.n1].signal;
    float s0 = e0 + (sg0 ? 5 : 1), s1 = e1 - (sg1 ? 5 : 1);
    if (s1 - s0 < 6) continue;
    auto at = [&](float s, float o) { return a + d * s + r * o; };
    // crossings and stop lines
    for (int e = 0; e < 2; e++) {
      if (!(e ? sg1 : sg0)) continue;
      bool shared = false;  // where Broadway leaves by the mouth of an avenue, the avenue's crossing does for both
      if (q.kind == RK_BROADWAY)
        for (auto &o : gMap.road)
          if (o.kind == RK_AVENUE)
            for (int z = 0; z < 2; z++)
              shared |= (z ? o.n1 : o.n0) == (e ? q.n1 : q.n0) && dot(norm(o.p.back() - o.p[0]), d) * (z == e ? 1.f : -1.f) > .9f &&
                        fabsf(at(e ? e1 - 2.4f : e0 + 2.4f, 0).x - o.p[0].x) < q.hw + o.hw;
      if (shared) continue;
      float c = e ? e1 - 2.4f : e0 + 2.4f;
      int n = (int)(q.hw * 2 / (farView ? 2.3f : 1.15f));
      for (int i = 0; i < n; i++) bar(at(c, lerp(-q.hw + .5f, q.hw - .5f, (i + .5f) / n)), d, 1.4f, farView ? .55f : .28f);
      bool arrives = e ? true : two;
      if (arrives) {
        float w0 = two ? (e ? .25f : -q.hw + .4f) : -q.hw + .4f, w1 = two ? (e ? q.hw - .4f : -.25f) : q.hw - .4f;
        bar(at(e ? e1 - 4.5f : e0 + 4.5f, (w0 + w1) * .5f), r, (w1 - w0) * .5f, .22f);
      }
    }
    // lanes
    const float gap = 9, dash = 1.5f;
    std::vector<float> dv;
    for (size_t i = 0; i + 1 < q.fwd.size(); i++) dv.push_back((q.fwd[i] + q.fwd[i + 1]) * .5f);
    for (size_t i = 0; i + 1 < q.back.size(); i++) dv.push_back(-(q.back[i] + q.back[i + 1]) * .5f);
    int lane0 = ave && (av == AMAD || av == ALEX || av == A3 || av == A5) ? 1 : 0;  // these avenues keep the right lane for buses
    for (size_t i = 0; i < dv.size(); i++) {
      bool bus = lane0 && !two && i + 1 == dv.size();
      float g = bus ? 7.5f : gap, h = bus ? 3.4f : dash;
      for (float s = s0 + h; s < s1 - h; s += g) bar(at(s, dv[i]), d, h, bus ? .10f : farView ? .11f : .07f);
    }
    if (two && av != APARK && av != A12) {
      m.st = yellow;
      for (float o : {-.14f, .14f})
        for (float s = s0 + 5; s < s1; s += 10) {
          float h = std::min(5.f, s1 - s);
          bar(at(s, o), d, h, farView ? .09f : .055f);
          if (farView) break;
        }
      if (farView)
        for (float s = s0 + 15; s < s1; s += 20) bar(at(s, 0), d, 9.9f, .12f);
      m.st = white;
    }
    if (av == A12) {
      m.st = yellow;
      for (float o : {-1.6f, 1.6f})
        for (float s = s0 + 9; s < s1 - 5; s += 10) bar(at(s, o), d, std::min(5.f, (s1 - 4 - s) * .5f + 2), farView ? .09f : .055f);
      m.st = white;
    }  // along the granite trough
    if (ave && lane0)
      for (float s = s0 + 16; s < s1 - 14; s += 30) stencil(at(s, 3.5f), d, 2.4f, 3.6f, tBusLane, false);
    if (!two && q.kind != RK_BROADWAY && sg1) {
      float s = s1 - 6;
      bool rt = false, lt = false;
      for (int l : gMap.node[q.n1].out) {
        vec3 e;
        gMap.at(l, 0, &e);
        float t = d.x * e.z - d.z * e.x;
        if (t > .8f) rt = true;
        if (t < -.8f) lt = true;
      }
      for (size_t i = 0; i < q.fwd.size(); i++) {
        int k = i == 0 && lt ? 1 : i + 1 == q.fwd.size() && rt ? 2 : 0;
        if (lane0 && i + 1 == q.fwd.size()) continue;
        stencil(at(s, q.fwd[i]), d, k ? 1.35f : .75f, 3.4f, tArrow[k], false);
      }
      if (!ave) stencil(at(s0 + 12, 0), d, .75f, 3.2f, tArrow[0], true);
    }
    // the planted median on Park Avenue, short of the crossings so that turning cars clear it (Twelfth has the shore's granite trough)
    if (av == APARK) {
      vec3 c = at((s0 + s1) * .5f, 0);
      if (mine(c)) median(c, (s1 - s0) * .5f - 6.5f, 1.7f);
    }
    if (farView) continue;  // wear and tear
    for (int i = 0; i < 4; i++) {
      float s = rg.r(s0, s1), o = rg.r(-q.hw + 1.6f, q.hw - 1.6f);
      vec3 c = at(s, o);
      if (!mine(c)) continue;
      if (i < 2) {
        manhole(c.x, c.z, i == 0 && rg.chance(.14f));
        continue;
      }
      float hl = rg.r(.8f, 4), hw = rg.r(.5f, 1.1f);
      m.st = S(rgb(0x3a3a3c) * rg.r(.55f, 1.3f), M_ASPHALT, .95f);
      vec3 e = d * hl, n = r * hw;
      c.y = .004f;
      m.quad(c - e + n, c + e + n, c + e - n, c - e - n);
      m.st = white;
    }
    {
      float s = lerp(s0, s1, .5f), o = q.hw - .5f;
      for (float k : {-1.f, 1.f}) {
        vec3 c = at(s + k * 20, k * o);
        if (!mine(c)) continue;
        m.st = S(0x1c1d1e, M_METAL, .7f);
        m.bbox({c.x - .45f, .001f, c.z - .45f}, {c.x + .45f, .008f, c.z + .45f}, 4);
        m.st = S(0x3e4042, M_METAL, .6f, 0, .4f);
        for (int j = 0; j < 6; j++) m.bbox({c.x - .4f, .008f, c.z - .38f + j * .14f}, {c.x + .4f, .014f, c.z - .32f + j * .14f}, 4);
        m.st = white;
      }
    }
  }
}

void Kit::median(vec3 c, float hl, float w) {
  vec3 lo{c.x - w, 0, c.z - hl}, hi{c.x + w, .42f, c.z + hl};
  if (farView) {
    MB m = mb();
    m.st = S(0x9a948a, M_STONE, .8f, 0, 1);
    m.bbox(lo, hi, 4 | 8);
    m.st = S(0x4c5e2c, M_GRASS, .95f);
    m.quad({lo.x, hi.y, hi.z}, {hi.x, hi.y, hi.z}, {hi.x, hi.y, lo.z}, {lo.x, hi.y, lo.z});
    return;
  }
  ledge(lo, hi, S(0x9a948a, M_STONE, .8f, 0, 1), SF_CONCRETE, "Park Avenue Median", S(0xaaa49a, M_STONE, .7f, 0, 1), false);
  MB m = mb();
  m.st = S(0x55682e, M_GRASS, .95f);
  m.quad({lo.x + .25f, hi.y + .01f, hi.z - .25f}, {hi.x - .25f, hi.y + .01f, hi.z - .25f}, {hi.x - .25f, hi.y + .01f, lo.z + .25f},
         {lo.x + .25f, hi.y + .01f, lo.z + .25f});
  Rng r((int)(c.x + c.z * 3));
  for (float z = lo.z + 4; z < hi.z - 3; z += 8.5f) {
    prop(PR_TREE_A + r.i(3), {c.x, hi.y, z}, r.r(0, 6));
    m.st = S(0x3f5a26, M_LEAF, .8f);
    foliage(m, {c.x, hi.y + .22f, z + 4.2f}, {.75f, .22f, 2.0f}, 230, r, .075f, .08f);
    for (int i = 0; i < 130; i++) {
      vec3 p{c.x + r.r(-1.35f, 1.35f), hi.y + r.r(.10f, .30f), z + 4.2f + r.r(-2.1f, 2.1f)}, n = norm(r.dir() + vec3{0, .9f, 0}), u = norm(cross(n, r.dir())),
                                                                                             v = cross(n, u);
      float s = r.r(.050f, .085f);
      static const unsigned fc[] = {0xe0b020, 0xc84a2a, 0xd8d0c0, 0x55702c};
      m.st = S(fc[r.i(4)], M_LEAF);
      m.quadUV(p - u * s - v * s, p + u * s - v * s, p + u * s + v * s, p - u * s + v * s, {0, 0, 1, 1});
    }
  }
}

// ---- the block party's own block: what surrounds the old street, and how it looks from far away ----
std::vector<Kit::Lot> Kit::skateOld(int n) {
  std::vector<Lot> o;
  int k = 0;
  auto add = [&](float x0, float x1, float z0, float z1, unsigned wall, unsigned trim, int floors, int style, bool north) {
    if (north != (n == 47)) return;
    Lot l;
    l.p = {{x0, z1}, {x1, z1}, {x1, z0}, {x0, z0}};
    l.face = {(uint8_t)(z1 < 60 && z1 > 50 ? FC_REAR : z0 > 0 && z1 < 46 ? FC_PARTY : FC_STREET), FC_PARTY, (uint8_t)(z0 > 0 ? FC_STREET : FC_REAR), FC_PARTY};
    l.use = US_RETAIL;
    l.floors = floors;
    l.seed = 7 + k++;
    l.style = style;
    l.G = 4.3f;
    l.F = 3.3f;
    l.H = 4.3f + floors * 3.3f;
    l.wall = wall;
    l.trim = trim;
    l.mat = M_FACADE;
    l.corner = false;
    l.main = false;
    Tier t;
    t.p = l.p;
    t.face = l.face;
    t.y0 = 0;
    t.y1 = l.H;
    l.tier.push_back(t);
    o.push_back(l);
  };
  struct R {
    float w;
    unsigned c, t;
    int f, s;
  };
  float x = -75;
  for (R r : {R{14, 0x8a4632, 0xb8a88c, 4, 0}, R{12, 0x5a3a30, 0xc8bca4, 5, 0}, R{16, 0xb9ae98, 0xd4cab4, 5, 1}, R{15, 0x3f5a58, 0x7a9a94, 4, 6},
              R{13, 0x9c5238, 0xcabfa4, 5, 0}, R{14, 0xc7a27a, 0xe0d2b4, 4, 0}, R{14, 0x74382c, 0xb0a08a, 6, 0}, R{13, 0xcfc8b8, 0xe8e2d2, 4, 6},
              R{14, 0x6a4438, 0x8c7c6a, 4, 6}, R{13, 0x935040, 0xc4b69c, 5, 0}, R{12, 0xa89a84, 0xcabea6, 6, 1}}) {
    add(x, x + r.w, -27.5f, -11.5f, r.c, r.t, r.f, r.s, true);
    x += r.w;
  }
  x = 44;
  for (R r : {R{15, 0x7c4030, 0xb0a08a, 2, 0}, R{14, 0xb09a7c, 0xd0c4a8, 3, 0}, R{15, 0x5c3830, 0x9a8a76, 2, 6}, R{14, 0x94543c, 0xc4b69c, 3, 0},
              R{16, 0x8a8276, 0xb4ac9c, 2, 1}, R{14, 0x6e3a2e, 0xb0a08a, 3, 0}}) {
    add(x - r.w, x, 45, 59, r.c, r.t, r.f, r.s, false);
    x -= r.w;
  }
  add(-60, -44, 11, 45, 0x8a4a36, 0xc4b69c, 3, 0, false);
  add(-75, -60, 11, 45, 0xb4a68c, 0xd8ccb0, 4, 1, false);
  add(60, 75, 11, 45, 0x6a3c30, 0xb8a88c, 3, 0, false);
  add(44, 60, 11, 45, 0x9c8a70, 0xc8bca4, 3, 0, false);
  return o;
}

std::vector<Kit::Lot> Kit::skateLots(int n) {
  std::vector<Lot> o;
  Rng r(n * 11 + 3);
  Poly all = {{-75, n == 47 ? -64.5f : 11.f}, {75, n == 47 ? -64.5f : 11.f}, {75, n == 47 ? -11.5f : 64.5f}, {-75, n == 47 ? -11.5f : 64.5f}};
  std::vector<Side> yard;
  for (auto &s : sides(all))
    if (!(s.st >= 0 && s.st == 47) && !(n == 47 && s.n.y > .9f) && !(n == 46 && s.n.y < -.9f)) yard.push_back(s);
  auto put = [&](float x0, float x1, float z0, float z1, int use) { o.push_back(makeLot({{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}, use, yard, r)); };
  auto row = [&](float x0, float x1, float z0, float z1, const char *mix) {
    float x = x0;
    while (x < x1 - .1f) {
      int u = useOf(mix[r.i((int)strlen(mix))]);
      float w = usual(u) * r.r(.9f, 1.15f), e = x + w;
      if (x1 - e < 6) e = x1;
      put(x, e, z0, z1, u);
      x = e;
    }
  };
  if (n == 47) {
    for (float s : {-1.f, 1.f}) {
      float a = s < 0 ? -75.f : 51.f;
      put(a, a + 24, -40.6f, -27.6f, US_TENEMENT);
      put(a, a + 24, -48.6f, -40.6f, US_TENEMENT);
      put(a, a + 24, -64.5f, -48.6f, s < 0 ? US_LOFT : US_TENEMENT);
    }
    row(-51, 51, -64.5f, -47.5f, "TTTTWTL");
  } else {
    row(-44, 44, 59.1f, 64.5f, "T");
    for (float s : {-1.f, 1.f}) {
      float a = s < 0 ? -75.f : 44.f;
      put(a, a + 31, 45.1f, 54, US_TENEMENT);
      put(a, a + 31, 54, 64.5f, US_TENEMENT);
    }
  }
  expose(o);
  return o;
}

std::vector<Kit::Spot> Kit::skateCars() {
  std::vector<Spot> o;
  for (float x : {-60.f, -50.f, -39.f, -32.5f, 27.f, 35.f, 56.f}) o.push_back({{x, 0, -4.85f}, PI, x == -50 || x == 35 ? 2 : 0});
  for (float x : {-64.f, -54.f, 49.f, 57.f, 64.f}) o.push_back({{x, 0, 4.85f}, 0, x == -64 ? 2 : 0});
  return o;
}

void Kit::dress(vec3 o, vec3 r, float w, float H, unsigned wall, unsigned trim, int style, int seed) {
  Lot l;
  l.wall = wall;
  l.trim = trim;
  l.style = style;
  l.mat = M_FACADE;
  l.G = 4.3f;
  l.F = 3.3f;
  l.H = H;
  l.seed = seed;
  l.floors = (int)((H - 4.3f) / 3.3f);
  l.use = US_TENEMENT;
  l.corner = false;
  l.main = true;
  vec3 n = cross(r, vec3{0, 1, 0});
  vec3 a = o + n * .04f, b = a + r * w;
  l.p = {{a.x, a.z}, {b.x, b.z}, {b.x - n.x * 4, b.z - n.z * 4}, {a.x - n.x * 4, a.z - n.z * 4}};
  l.face = {FC_AVENUE, FC_PARTY, FC_PARTY, FC_PARTY};
  MB m = facade(a, r, n);
  if (farView) {
    m.st = wallOf(l);
    flatWall(m, 0, w, 0, l.G);
  }
  auto mods = modules(l, 0, seed);
  for (size_t k = 0; k < mods.size(); k++) module(m, l, mods[k], seed * 31 + (int)k, WALK_AV);
  windows(m, l, w * 1.5f, 0, w, l.G, H);
  if (farView) return;
  m.st = S(trim, M_STONE, .7f, 0, 1);
  m.bbox({0, l.G - .08f, 0}, {w, l.G + .16f, .2f}, 16);
  if (w > 12) escapeLite(m, w * .5f - 2, 4, l.G, l.floors, l.F, seed);
}

void Kit::skateEdges(int n) {
  const vec3 W_{0, 0, 1}, E_{0, 0, -1};
  if (n == 47) {
    dress({-75, CURB, -27.5f}, W_, 16, 17.5f, 0x8a4632, 0xb8a88c, 0, 3);
    dress({75, CURB, -11.5f}, E_, 16, 24.1f, 0xa89a84, 0xcabea6, 1, 5);
  } else {
    dress({-75, CURB, 11}, W_, 34, 17.5f, 0xb4a68c, 0xd8ccb0, 1, 8);
    dress({75, CURB, 45}, E_, 34, 14.2f, 0x6a3c30, 0xb8a88c, 0, 12);
  }
  MB m = mb();
  m.st = S(0xd8d6cc, M_PAINT, .7f);
  if (n == 46)
    for (float s : {-1.f, 1.f})
      for (int i = 0; i < 10; i++) {
        float z = lerp(-5.4f, 5.4f, (i + .5f) / 10), y = farView ? .045f : .012f;
        m.quad({s * 77.6f - 1.4f, y, z + .28f}, {s * 77.6f + 1.4f, y, z + .28f}, {s * 77.6f + 1.4f, y, z - .28f}, {s * 77.6f - 1.4f, y, z - .28f});
      }
}

void Kit::keepHalf(bool north) {
  for (Mesh *q : {&mesh, &glass}) {
    std::vector<uint32_t> idx, map(q->v.size(), ~0u);
    std::vector<Vtx> v;
    for (size_t i = 0; i + 2 < q->i.size(); i += 3) {
      float z = (q->v[q->i[i]].p.z + q->v[q->i[i + 1]].p.z + q->v[q->i[i + 2]].p.z) / 3;
      if ((z < 0) != north || (fabsf(q->v[q->i[i]].p.x) > 74.7f && fabsf(q->v[q->i[i]].p.x) < 75.35f &&
                               fabsf(q->v[q->i[i]].p.x - q->v[q->i[i + 1]].p.x) + fabsf(q->v[q->i[i]].p.x - q->v[q->i[i + 2]].p.x) < .01f &&
                               q->v[q->i[i]].p.y > .1f && fabsf(z) > 9))
        continue;
      for (int k = 0; k < 3; k++) {
        uint32_t a = q->i[i + k];
        if (map[a] == ~0u) {
          map[a] = (uint32_t)v.size();
          v.push_back(q->v[a]);
        }
        idx.push_back(map[a]);
      }
    }
    q->v = std::move(v);
    q->i = std::move(idx);
  }
  auto drop = [&](auto &v, auto z) { v.erase(std::remove_if(v.begin(), v.end(), [&](const auto &e) { return (z(e) < 0) != north; }), v.end()); };
  drop(sol, [](const Solid &s) { return s.cz; });
  drop(rails, [](const Rail &r) { return (r.p[0].z + r.p.back().z) * .5f; });
  drop(emit, [](const Emitter &e) { return e.p.z; });
  drop(props, [](const Prop &p) { return p.p.z; });
}

void Kit::skateNear(const Block &b) {
  ground_();
  plaza();
  park();
  street();
  city();
  keepHalf(b.n == 47);
  roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  skateEdges(b.n);
  for (auto &l : skateLots(b.n)) raise(l, b.id);
  sidewalkLife(b, skateLots(b.n));
}

void Kit::skateFar(const Block &b) {
  roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  for (auto &p : b.pad) pavement(p, {}, 0, false);
  skateEdges(b.n);
  for (auto &l : skateLots(b.n)) raise(l, b.id);
  for (auto &l : skateOld(b.n)) {
    raise(l, b.id);
  }
  if (b.n == 47) return;
  MB m = mb();
  const float y = CURB + .03f;
  m.st = S(0x8a8078, M_PAVER, .85f);
  m.quad({-44, y, 45}, {0, y, 45}, {0, y, 11}, {-44, y, 11});
  m.st = S(0x3a3a3c, M_ASPHALT);
  m.quad({0, y, 45}, {44, y, 45}, {44, y, 11}, {0, y, 11});
  m.st = S(0x7d7a74, M_PAVER, .85f);
  m.bbox({-44, CURB, 31}, {-6, 1.4f, 45}, 4);
  m.st = S(0x8a3f2c, M_BRICK, .9f);
  m.quad({-27, CURB, 27.4f}, {-10, CURB, 27.4f}, {-10, 1.42f, 31}, {-27, 1.42f, 31});
  m.st = S(0xb08a5a, M_PLY, .5f);
  m.bbox({15.4f, CURB, 22.4f}, {28.4f, 1, 27.6f}, 4);
  m.st = S(0x9d978e, M_STONE, .8f, 0, .6f);
  m.cyl({fountain.x, CURB, fountain.z}, {fountain.x, CURB + .46f, fountain.z}, fountainR, fountainR, 14);
  m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
  m.cyl({fountain.x, CURB + .46f, fountain.z}, {fountain.x, CURB + .47f, fountain.z}, fountainR - .4f, fountainR - .4f, 14);
  static const unsigned lf[] = {0xd99a1e, 0xc8761c, 0xb7a52a, 0xa8451c};
  int k = 0;
  for (vec2 t : {vec2{-41.6f, 12.8f}, vec2{-38, 12.8f}, vec2{-7.8f, 12.8f}, vec2{-4.4f, 12.8f}, vec2{-42, 42.8f}, vec2{-33, 43}, vec2{-24, 42.8f},
                 vec2{-16, 43}, vec2{-9, 42.6f}, vec2{12, 41.5f}, vec2{18, 41.8f}, vec2{37, 41.8f}})
    farTree({t.x, t.y > 40 && t.x < 0 ? 1.4f : CURB, t.y}, lf[k++ % 4]);
}

void Kit::protoProp(int k) {
  const float y0 = CURB;
  bool shift = true;
  switch (k) {  // the old block's fixtures were drawn standing on its sidewalk
    case PR_LAMP:
      lamp(0, 0, 0);
      break;
    case PR_HYDRANT:
      hydrant(0, 0, 0);
      break;
    case PR_MAILBOX:
      mailbox(0, 0, 0);
      break;
    case PR_NEWSBOX:
      newsbox(0, 0, 0, 1);
      break;
    case PR_NEWS2:
    case PR_NEWS3:
    case PR_NEWS4:
      newsbox(0, 0, 0, k == PR_NEWS2 ? 0 : k - PR_NEWS2 + 1);
      break;
    case PR_TRASH:
      trash(0, 0);
      break;
    case PR_PHONE:
      payphone(0, 0, 0);
      break;
    case PR_METER:
      meter(0, 0, 0);
      break;
    case PR_SHELTER:
      busShelter(0, 0, 0);
      break;
    case PR_BIKERACK:
      bikeRack(0, 0, 0, 2);
      break;
    case PR_HOTDOG:
      hotdog(0, 0, 0);
      break;
    case PR_AFRAME:
      aFrame(0, 0, 0, tPosters[5]);
      break;
    default:
      shift = false;
      break;
  }
  if (shift) {
    for (auto &v : mesh.v) v.p.y -= y0;
    for (auto &v : glass.v) v.p.y -= y0;
    for (auto &s : sol) {
      s.y0 -= y0;
      s.ya -= y0;
      s.yb -= y0;
    }
    for (auto &r : rails)
      for (auto &p : r.p) p.y -= y0;
    for (auto &e : emit) e.p.y -= y0;
    return;
  }
  switch (k) {
    case PR_SIGNAL:
      mastArm(false);
      break;
    case PR_SIGNAL_B:
      mastArm(true);
      break;
    case PR_SIGPOLE:
      shortSignal();
      break;
    case PR_CONE:
      cone(0, 0);
      solid(SOL_CYL, {0, 0, 0}, {.13f, 0, .13f}, 0, 0, .62f, .62f, SF_WOOD, true);
      break;
    case PR_SAWHORSE:
      sawhorse(0, 0, 0);
      break;
    case PR_BENCH:
      bench(0, 0, 0);
      break;
    case PR_TREE_A:
      tree(0, 0, 7.5f, 0xb7a52a, 31, true, 430);
      break;
    case PR_TREE_B:
      tree(0, 0, 7, 0xd99a1e, 32, true, 430);
      break;
    case PR_TREE_C:
      tree(0, 0, 8.2f, 0xc8761c, 33, true, 430);
      break;
    case PR_DUMPSTER:
      dumpster(0, 0, 0, 0x24553a, 1);
      break;
    case PR_JERSEY:
      jersey(0, 0, 0, 4, 0xb8b2a6, 0);
      break;
    case PR_GARBAGE:
      garbage(0, 0, 8, 4);
      break;
    case PR_SIGNPOST:
      signPost();
      break;
    case PR_SHED:
      shedBay();
      break;
    case PR_NEWSSTAND:
      newsstand();
      break;
    case PR_CART:
      foodCart();
      break;
    case PR_PLANTER:
      roundPlanter();
      break;
    case PR_TOLLARM:
      tollArm();
      break;
    default:
      break;
  }
}

void Kit::farTree(vec3 p, unsigned leaf) {
  MB m = mb();
  m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
  m.cyl(p, p + vec3{0, 4.6f, 0}, .13f, .08f, 3, false);
  m.crown(p + vec3{0, 5.4f, 0}, {1.75f, 2.0f, 1.75f}, rgb(leaf), p.x + p.z);
}

void Kit::sidewalkLife(const Block &b, const std::vector<Lot> &lots) {
  Street st = furnish(b, lots);
  static const unsigned lf[] = {0xb7a52a, 0xd99a1e, 0xc8761c};
  if (farView) {
    for (auto &i : st.item)
      if (i.kind >= PR_TREE_A && i.kind <= PR_TREE_C) farTree(i.p, lf[i.kind - PR_TREE_A]);
    return;
  }
  if (b.special == BK_CITY) {
    size_t k = 0;
    for (auto &p : b.pad) {
      pavement(p, st.cut, k, true);
      k += sides(p).size();
    }
  }
  for (auto &i : st.item) {
    if (i.kind < PR_COUNT)
      prop(i.kind, i.p, i.yaw);
    else if (i.kind == IT_SUBWAY)
      station(i.p, i.yaw);
    else if (i.kind == IT_VENT)
      vent(i.p, i.yaw);
    else if (i.kind == IT_STEAM)
      steamStack(i.p.x, i.p.z);
  }
  posts(b);
}

void Kit::posts(const Block &b) {
  for (auto &c : corners(b)) {
    if (b.special == BK_BRYANT && (c.p.z < stZ(b.n + 1) || c.p.z > stZ(b.n))) continue; /* its other half does that corner */
    if (c.kind >= 1 && c.kind <= 3)
      prop(c.kind == 1 ? PR_SIGNAL : c.kind == 2 ? PR_SIGNAL_B : PR_SIGPOLE, c.p, c.yaw);
    else if (c.kind == 4)
      cornerLamp(c);
  }
}

void Kit::openGround(const Lot &l, int salt) {
  if (l.use == US_PARKING)
    parkingLot(l, salt);
  else if (l.use == US_POCKET)
    pocket(l);
  else if (l.use == US_SITE)
    site(l);
}

void Kit::cityBlock(const Block &b) {
  roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  auto lots = plan(b);
  if (farView)
    for (auto &p : b.pad) pavement(p, {}, 0, false);
  sidewalkLife(b, lots);
  for (auto &l : lots) {
    if (l.tier.empty())
      openGround(l, b.id);
    else
      raise(l, b.id);
  }
  if (!farView) yards(b, lots);
}

void Kit::yards(const Block &b, const std::vector<Lot> &lots) {
  Rng r(b.id + 7);
  for (auto &p : b.pad) {
    Poly in = insetPoly(p, [](vec2 n) { return walkDepth(n) + .5f; });
    if (in.size() >= 3) padPoly(in, CURB + .006f, S(0x7c766c, M_STONE, .95f, 0, .5f), Finish(), 0);
  }
  int hung = 0;
  for (auto &l : lots)
    for (size_t i = 0; i < l.p.size(); i++)
      if (l.face[i] == FC_REAR && (l.use == US_TENEMENT || l.use == US_BROWNSTONE) && r.chance(.8f)) {
        vec2 a = l.p[i], e = l.p[(i + 1) % l.p.size()], d = norm(e - a), n{-d.y, d.x};
        vec2 q = a + n * 6.f;
        bool hit = false;
        for (auto &o : lots)
          if (inside(o.p, q) || inside(o.p, a + n * 3.f)) hit = true;
        if (hit || fabsf(d.x) < .9f) continue;
        MB m = mb();
        m.st = S(0x6a5a46, M_WOOD, .9f);
        vec3 A{a.x, CURB, a.y}, B{q.x, CURB, q.y};
        float yf = atan2f(B.z - A.z, B.x - A.x);
        m.X = mAt((A + B) * .5f, yf);
        m.box({0, .95f, 0}, {len(B - A) * .5f, .95f, .03f}, 4);
        m.X = mat4();
        solid(SOL_BOX, (A + B) * .5f, {len(B - A) * .5f, 0, .05f}, yf, 0, CURB + 1.9f, CURB + 1.9f, SF_WOOD, true);
        if (r.chance(.25f)) {
          vec2 t = (a + e) * .5f + n * 4.f;
          prop(PR_TREE_A + r.i(3), {t.x, CURB, t.y}, r.r(0, 6));
        }
        if (hung < 3 && len(e - a) > 6 && r.chance(.3f)) {
          hung++;
          vec2 f = e - d * .5f, g = f + n * 7.f;
          laundry({f.x, 9, f.y}, {g.x, 9.2f, g.y}, r.i(99));
        }
      }
}

void Kit::blockNear(const Block &b) {
  if (b.special == BK_SKATE) {
    skateNear(b);
    return;
  }
  if (specialNear(b)) {
    posts(b);
    return;
  }
  cityBlock(b);
}

void Kit::blockFar(const Block &b) {
  farView = true;
  if (b.special == BK_SKATE) {
    skateFar(b);
    return;
  }
  if (specialFar(b)) return;
  cityBlock(b);
}

// ---- where the map ends: one more row of blocks beyond 33rd and 60th Street, then the skyline ----
Block Kit::beyond(bool north, int i) {
  Block b;
  b.id = 900 + (north ? 40 : 0) + i;
  b.i = i;
  b.n = north ? ST_HI : ST_LO - 1;
  b.special = BK_CITY;
  b.x0 = avX(i) + avHW(i);
  b.x1 = avX(i + 1) - avHW(i + 1);
  b.z0 = stZ(b.n + 1) + 6;
  b.z1 = stZ(b.n) - 6;
  b.pad = {{{b.x0, b.z0}, {b.x1, b.z0}, {b.x1, b.z1}, {b.x0, b.z1}}};
  return b;
}

void Kit::riverEnd(bool west, float x0, float x1, float z0, float z1) {
  const float a = west ? x0 : avX(A1) + 8, b = west ? avX(A12) - 13 : x1, q = west ? x0 : x1, s = west ? 1.f : -1.f;
  MB m = mb();
  Rng r((int)(x0 + z0));
  padPoly({{a, z0}, {b, z0}, {b, z1}, {a, z1}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
  if (!farView) solidBox({a, -.5f, z0}, {b, CURB, z1}, SF_CONCRETE);
  lawn(std::min(q + s * 5, west ? b - 3.4f : a + 3.4f), std::max(q + s * 5, west ? b - 3.4f : a + 3.4f), z0, z1, CURB + .02f);
  m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
  if (west)
    m.quad({q, RIVERBED, z0}, {q, RIVERBED, z1}, {q, CURB, z1}, {q, CURB, z0});
  else
    m.quad({q, RIVERBED, z1}, {q, RIVERBED, z0}, {q, CURB, z0}, {q, CURB, z1});
  for (float z = z0 + 6; z < z1 - 4; z += 9)
    grove(r.r(std::min(q + s * 8, west ? b - 6 : a + 6), std::max(q + s * 8, west ? b - 6 : a + 6)), CURB, z + r.r(-2, 2), r.r(7, 11), fall(r),
          (int)(z + x0) & 1023, !farView);
  const float x = q + s * .4f;
  m.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
  for (float y : {.4f, .72f, 1.03f}) strut(m, {x, CURB + y, z0}, {x, CURB + y, z1}, .08f, .06f);
  if (farView) return;
  for (float z = z0; z < z1; z += 2.5f) m.box({x, CURB + .5f, z}, {.04f, .5f, .04f}, 12);
  solidBox({x - .05f, 0, z0}, {x + .05f, CURB + 1.06f, z1}, SF_METAL, true);
  for (float z = z0 + 12; z < z1 - 24; z += 26) {
    prop(PR_LAMP, {q + s * 4.4f, CURB, z}, west ? PI : 0);
    prop(PR_BENCH, {q + s * 1.7f, CURB, z + 8}, west ? -PI / 2 : PI / 2);
  }
}

void Kit::edge(bool north, int i, float x0, float x1, float z0, float z1) {
  roads(x0, x1, z0, z1);
  const float road = north ? stZ(ST_HI) : stZ(ST_LO);
  MB m = mb();
  Block b = beyond(north, i);
  if (i < 0 || i + 1 >= AV_N)
    riverEnd(i < 0, x0, x1, z0, z1);
  else {
    auto lots = plan(b);
    if (farView) pavement(b.pad[0], {}, 0, false);
    sidewalkLife(b, lots);
    for (auto &l : lots) {
      if (l.tier.empty())
        openGround(l, b.id);
      else
        raise(l, b.id);
    }
  }
  Rng r(b.id * 3);
  float zb = north ? z0 : z1 - 22;
  const float sw = (x1 - x0) / roundf((x1 - x0) / 22), bw = sw - 1;
  for (float x = x0; x < x1 - 1; x += sw) {
    float h = 14 + r.r(0, 24) + centre(x, road) * 70;
    m.st = S(rgb(0x8a7c6a) * r.r(.7f, 1.2f), M_FACADE, .9f, 0, r.i(5) / 8.f);
    for (float q : {zb, zb + 22}) {
      MB w = facade({q > zb ? x : x + bw, 0, q}, {q > zb ? 1.f : -1.f, 0, 0}, {0, 0, q > zb ? 1.f : -1.f});
      w.st = m.st;
      float u = r.i(60) * 64.f;
      w.quadUV({0, 0, 0}, {bw, 0, 0}, {bw, h, 0}, {0, h, 0}, {u, 3.4f, u + bw + 1.4f, h + 3.4f});
    }
    m.bbox({x, 0, zb}, {x + bw, h, zb + 22}, 48 | 4 | 8);
    m.st = S(0x5e5850, M_ROOF, .95f);
    m.quad({x, h, zb + 22}, {x + bw, h, zb + 22}, {x + bw, h, zb}, {x, h, zb});
  }
  if (!farView) solidBox({x0, 0, north ? z0 : z1 - 22}, {x1, 60, north ? z0 + 22 : z1}, SF_CONCRETE);
}

void Kit::edgeFar(bool north, int i, float x0, float x1, float z0, float z1) {
  farView = true;
  edge(north, i, x0, x1, z0, z1);
}
