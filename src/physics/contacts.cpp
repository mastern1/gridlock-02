#include "physics/contacts.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "map/map.h"
#include "world/world.h"

void Hull::make(int kind) {
  static const float T[VK_N][LX] = {{.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                    {.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                    {.80f, .98f, 1, 1, .84f, .62f, .52f},
                                    {.74f, .82f, .96f, 1, .82f, .62f, .46f},
                                    {.62f, .68f, .95f, 1, .80f, .66f, .56f},
                                    {.94f, 1, 1, 1, .86f, .66f, .60f},
                                    {.60f, .95f, 1, 1, 1, .68f, .54f},
                                    {.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                    {.98f, 1, 1, 1, 1, .82f, .54f},
                                    {1, 1, 1, 1, 1, .84f, .78f},
                                    {1, 1, 1, 1, 1, 1, .98f},
                                    {.8f, .9f, .75f, .8f, .9f, 1, .8f},
                                    {.6f, .7f, .6f, .7f, .8f, 1, .8f},
                                    {.7f, .9f, .8f, .6f, .8f, 1, .8f},
                                    {.6f, .8f, .8f, .7f, .8f, 1, .8f}};
  const VehSpec &s = VEH[kind];
  vec3 h = s.half;
  float sx = 2 * h.x / (LX - 1), sy = 2 * h.y / (LY - 1), sz = 2 * h.z / (LZ - 1);
  bool tall = kind == VK_BUS || kind == VK_TRUCK || kind == VK_VAN, car = s.cls == VC_CAR;
  tuck = !car ? .5f : tall ? .97f : .84f;
  low = s.cy - h.y + (car ? .05f : 0);
  for (int i = 0; i < LX; i++) top[i] = T[kind][i];
  for (int i = 0; i < LX; i++)
    for (int j = 0; j < LY; j++)
      for (int k = 0; k < LZ; k++) {
        int n0 = (i * LY + j) * LZ + k;
        vec3 p = rest[n0] = latticeRest(s, i, j, k);
        int e = std::min(i, LX - 1 - i);
        float ty = s.cy - h.y + 2 * h.y * top[i];
        p.y = j == 0 ? low + (e == 0 && car ? .06f : 0) : lerp(low, ty, j * .5f);
        if (j == 2) p.z *= tuck;
        shape[n0] = p;
        if (e == 0 || j != 1 || k == 0 || k == LZ - 1) skin[n++] = n0;
        float cx = std::min(sx * (e == 0   ? .90f
                                  : e == 1 ? .68f
                                           : .20f),
                            e == 0 ? .95f : .62f),
              cz = k == 0 || k == LZ - 1 ? std::min(sz * .72f, .46f) : .22f, cy = j == 2 ? std::min(sy * .60f, .55f) : .16f;
        lo[n0] = {i < 3 ? -.12f : -cx, -cy, k < 2 ? -.14f : -cz};
        hi[n0] = {i > 3 ? .12f : cx, j == 0 ? .22f : j == 2 && e == 1 && !tall ? .44f : .26f, k < 2 ? cz : .14f};
        give[n0] = e == 0 ? 1 : e == 1 ? .7f : j == 2 ? .5f : .34f;
      }
  vec3 b = h * h;
  float m = s.mass;
  invI = vec3{1 / (m * (b.y + b.z) * .42f), 1 / (m * (b.x + b.z) * .30f), 1 / (m * (b.x + b.y) * .34f)};
  yield = m * 11.5f;
  R = len(h) + .15f;
}

Links::Links() {
  auto id = [](int i, int j, int k) { return (uint8_t)((i * LY + j) * LZ + k); };
  auto in = [](int i, int j, int k) { return i >= 0 && j >= 0 && k >= 0 && i < LX && j < LY && k < LZ; };
  static const int D[9][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0}, {1, -1, 0}, {1, 0, 1}, {1, 0, -1}, {0, 1, 1}, {0, 1, -1}};
  for (auto &d : D)
    for (int i = 0; i < LX; i++)
      for (int j = 0; j < LY; j++)
        for (int k = 0; k < LZ; k++)
          if (in(i + d[0], j + d[1], k + d[2]))
            l.push_back({id(i, j, k), id(i + d[0], j + d[1], k + d[2]), std::abs(d[0]) + std::abs(d[1]) + std::abs(d[2]) == 1 ? .30f : .16f});
}

void Shell::pose(Vehicle &v) {
  c = &v;
  h = &gHull[v.kind];
  X = v.fwd();
  Y = v.up();
  Z = v.right();
  O = v.p;
  G = O + Y * v.s().cgY;
  im = 1 / v.s().mass;
  vec3 d = h->invI;
  i0 = X * (d.x * X.x) + Y * (d.y * Y.x) + Z * (d.z * Z.x);
  i1 = X * (d.x * X.y) + Y * (d.y * Y.y) + Z * (d.z * Z.y);
  i2 = X * (d.x * X.z) + Y * (d.y * Y.z) + Z * (d.z * Z.z);
}

void Shell::fix() {
  im = 0;
  i0 = i1 = i2 = {0, 0, 0};
}

void Shell::set(Vehicle &v) {
  pose(v);
  work = bang = slide = 0;
  foe = -1;
  deep = false;
  v0 = v.v;
  move = {0, 0, 0};
  l0 = {1e9f, 1e9f, 1e9f};
  l1 = l0 * -1.f;
  lo = {1e9f, 1e9f, 1e9f};
  hi = lo * -1.f;
  bool bent = v.dent >= 0 || v.soft;
  for (int k = 0; k < h->n; k++) {
    int n = h->skin[k];
    vec3 p = world(bent ? h->shape[n] + v.d[n] : h->shape[n]);
    P[n] = p;
    lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
    hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
  }
}

float Shell::roof(float x) const {
  const VehSpec &s = c->s();
  const float u = clampf((x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
  const int i = (int)u;
  return s.cy + s.half.y * (2 * lerp(h->top[i], h->top[i + 1], u - i) - 1);
}

void Shell::push(vec3 p, vec3 J) {
  c->v += J * im;
  c->w += spin(cross(p - G, J));
}

float Shell::easy(vec3 p, vec3 n) const {
  vec3 r = cross(p - G, n);
  return im + dot(r, spin(r));
}

bool Shell::inside(vec3 l, vec3 vl, float rad, vec3 &n, float &depth, bool sides, float over, float under) const {
  const VehSpec &s = c->s();
  if (!(fabsf(l.x) <= s.half.x + rad + .15f) || fabsf(l.z) > s.half.z + rad + .15f || l.y < h->low - rad - .1f || l.y > s.cy + s.half.y + rad + .2f)
    return false;
  float u = clampf((l.x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
  int i = (int)u;
  float ty = s.cy - s.half.y + 2 * s.half.y * lerp(h->top[i], h->top[i + 1], u - i), by = h->low,
        hz = s.half.z * lerp(1.f, h->tuck, sat((l.y - s.cy + s.half.y * .3f) / s.half.y)), xf = s.half.x, xr = -s.half.x, zl = -hz, zr = hz;
  if (c->dent >= 0 || c->soft) {
    xf += latticeAt(s, c->d, {s.half.x, l.y, l.z}).x;
    xr += latticeAt(s, c->d, {-s.half.x, l.y, l.z}).x;
    zr += latticeAt(s, c->d, {l.x, l.y, s.half.z}).z;
    zl += latticeAt(s, c->d, {l.x, l.y, -s.half.z}).z;
    ty += latticeAt(s, c->d, {l.x, s.cy + s.half.y, l.z}).y;
  }
  const float D[6] = {xf - l.x + rad, l.x - xr + rad, zr - l.z + rad, l.z - zl + rad, ty - l.y + rad, l.y - by + rad},
              in[6] = {-vl.x, vl.x, -vl.z, vl.z, -vl.y, vl.y};
  static const vec3 N[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}, {0, 1, 0}, {0, -1, 0}};
  float best = 1e9f;
  int b = -1;
  for (int k = 0; k < 6; k++) {
    if (D[k] <= 0) return false;
    if (sides && k > 3) continue;
    float way = k == 4 ? D[k] + over : k == 5 ? D[k] + under : D[k], q = way / (std::max(in[k], 0.f) + .5f);
    if (way > D[k] && way > .16f + .03f * std::max(in[k], 0.f)) q *= 5;
    if (q < best) {
      best = q;
      b = k;
    }
  }
  if (b < 0) return false;
  n = N[b];
  depth = D[b];
  return true;
}

bool Contacts::holds(const Solid &s, vec3 p) {
  float u, v;
  return p.y > s.y0 && s.local(p.x, p.z, u, v) && p.y < s.top(u);
}

bool Contacts::wayOut(int id, vec3 p, vec3 v, vec3 from, vec3 &n, float &depth) const {
  const Solid &s = W.sol[id];
  float u, w;
  if (p.y <= s.y0 || !s.local(p.x, p.z, u, w)) return false;
  float sl, ty = s.top(u, &sl);
  if (p.y >= ty) return false;
  float best = 1e9f;
  bool first = true;
  auto face = [&](vec3 m, float d, bool side) {
    if (d < 0) return;
    float q = d / (std::max(-dot(v, m), 0.f) + .5f);
    if (dot(from - p, m) + .25f < d) q += 20;
    if (side && (d > .02f || !first))
      for (int o : near)
        if (o != id && holds(W.sol[o], p + m * (d + .04f))) {
          q += 10;
          break;
        }
    first = false;
    if (q < best) {
      best = q;
      n = m;
      depth = d;
    }
  };
  vec3 up = sl != 0 ? norm(vec3{-sl * s.cs, 1, -sl * s.sn}) : vec3{0, 1, 0};
  float dt = (ty - p.y) * up.y;
  if (dt < .07f && from.y > ty - .1f) {
    n = up;
    depth = dt;
    return true;
  }
  face(up, dt, false);
  if (s.y0 > .5f) face({0, -1, 0}, p.y - s.y0, false);
  if (s.t == SOL_CYL) {
    float r = sqrtf(u * u + w * w);
    face(r > .01f ? vec3{(u * s.cs - w * s.sn) / r, 0, (u * s.sn + w * s.cs) / r} : norm(flat(from - p)), s.hx - r, true);
  } else if (s.t == SOL_POLY) {
    for (int i = 0; i < s.np; i++) {
      vec2 a = s.pt[i], e = norm(s.pt[(i + 1) % s.np] - a), o{e.y, -e.x};
      face({o.x, 0, o.y}, -((u - a.x) * o.x + (w - a.y) * o.y), true);
    }
  } else {
    face({s.cs, 0, s.sn}, s.hx - u, true);
    if (s.t == SOL_BOX) face({-s.cs, 0, -s.sn}, s.hx + u, true);
    face({-s.sn, 0, s.cs}, s.hz - w, true);
    face({s.sn, 0, -s.cs}, s.hz + w, true);
  }
  return best < 1e9f;
}

void Contacts::add(Shell &a, Shell *b, vec3 p, vec3 n, float depth, int na, int nb, float grip, int sol, float wide) {
  Hit h;
  h.a = &a;
  h.b = b;
  h.p = p;
  h.n = n;
  h.depth = depth;
  h.na = na;
  h.nb = nb;
  h.grip = grip;
  h.sol = sol;
  h.wide = wide;
  hit.push_back(h);
}

void Contacts::world(Shell &s) {
  const Hull &h = *s.h;
  float ground = terrainY(s.G.x, s.G.z);
  if (s.lo.y < ground + .02f || !terrainFlat(s.G.x, s.G.z) || !terrainFlat(s.lo.x, s.lo.z) || !terrainFlat(s.hi.x, s.hi.z))
    for (int k = 0; k < h.n; k++) {
      vec3 p = s.P[h.skin[k]];
      float y = terrainY(p.x, p.z);
      if (p.y >= y) continue;
      vec3 n = terrainN(p.x, p.z);
      float d = (y - p.y) * n.y;
      if (d > .9f && terrainY(s.G.x, s.G.z) < y - .8f) {
        n = norm(flat(s.G - p));
        d = .3f;
      }
      add(s, nullptr, p, n, d, h.skin[k], -1, .42f);
    }
  near.clear();
  float R = h.R;
  vec3 c = (s.lo + s.hi) * .5f;
  W.near(c.x, c.z, R, [&](int i, const Solid &q) {
    if (q.y0 > s.hi.y || std::max(q.ya, q.yb) < s.lo.y) return false;
    vec2 r = q.reach();
    if (q.cx + r.x < s.lo.x || q.cx - r.x > s.hi.x || q.cz + r.y < s.lo.z || q.cz - r.y > s.hi.z) return false;
    near.push_back(i);
    return false;
  });
  for (int id : near) {
    const Solid &q = W.sol[id];
    vec2 r = q.reach();
    int from = (int)hit.size();
    if (q.prop < 0 && (q.thin || q.yb > s.hi.y) && (q.t == SOL_BOX || q.t == SOL_WEDGE) && std::min(q.hx, q.hz) < .2f &&
        std::max(q.hx, q.hz) > .5f) {  // a fence or a thin wall: at speed the nodes would step over it, so whatever is on the far side of it from the middle
                                       // of the body has hit it
      float gu, gv, sg;
      q.local(s.G.x, s.G.z, gu, gv);
      const bool ax = q.hx < q.hz;
      const float hT = ax ? q.hx : q.hz, hL = ax ? q.hz : q.hx, gT = ax ? gu : gv, gL = ax ? gv : gu;
      sg = gT < 0 ? -1.f : 1.f;
      if (fabsf(gT) > hT) {
        const vec3 n = (ax ? vec3{q.cs, 0, q.sn} : vec3{-q.sn, 0, q.cs}) * sg;
        for (int k = 0; k < h.n; k++) {
          vec3 p = s.P[h.skin[k]];
          float u, v;
          q.local(p.x, p.z, u, v);
          float pT = (ax ? u : v) * sg, pL = ax ? v : u, d = hT - pT;
          if (d < 0 || d > 1.1f) continue;
          float f = d / (gT * sg - pT), y = lerp(p.y, s.G.y, f), l = lerp(pL, gL, f);
          if (fabsf(l) < hL && fabsf(pL) < hL + .3f && y > q.y0 && y < q.top(ax ? 0 : l)) add(s, nullptr, p, n, d, h.skin[k], -1, .20f, id);
        }
        if ((int)hit.size() > from) continue;
      }
    }
    for (int k = 0; k < h.n; k++) {
      int nd = h.skin[k];
      vec3 p = s.P[nd];
      if (fabsf(p.x - q.cx) > r.x || fabsf(p.z - q.cz) > r.y) continue;
      vec3 n;
      float d;
      if (!wayOut(id, p, s.vel(p), s.G, n, d)) continue;
      if (n.y < .3f && q.prop < 0 && q.t != SOL_CYL) {
        float lift = q.top(clampf((p.x - q.cx) * q.cs + (p.z - q.cz) * q.sn, -q.hx, q.hx)) - p.y;
        if (lift < .27f && s.G.y + .1f > p.y + lift && dot(n, s.X) * (dot(s.vel(p), s.X) + s.c->in.thr) < 0) {
          n = norm(n * .45f + vec3{0, 1, 0});
          d = lift * n.y;
        }
      }  // the nose rides up over a stair instead of digging in
      add(s, nullptr, p, n, d, nd, -1, n.y > .7f ? .42f : .20f, id);
    }
    // posts and corners slip between the nodes: test the solid's upright edges against the body instead
    float rad = q.t == SOL_CYL ? q.hx : 0;
    if (rad > .6f) continue;
    int ne = q.t == SOL_CYL ? 1 : q.t == SOL_POLY ? q.np : 4;
    for (int e = 0; e < ne; e++) {
      float u = 0, v = 0;
      if (q.t == SOL_POLY) {
        u = q.pt[e].x;
        v = q.pt[e].y;
      } else if (ne == 4) {
        u = e & 1 ? q.hx : -q.hx;
        v = e & 2 ? q.hz : -q.hz;
      }
      float x = q.cx + (q.t == SOL_POLY ? u : u * q.cs - v * q.sn), z = q.cz + (q.t == SOL_POLY ? v : u * q.sn + v * q.cs);
      if (x < s.lo.x - rad || x > s.hi.x + rad || z < s.lo.z - rad || z > s.hi.z + rad) continue;
      float y0 = std::max(q.y0, s.lo.y), y1 = std::min(q.top(clampf(u, -q.hx, q.hx)), s.hi.y);
      if (y1 < y0 + (rad > 0 || q.prop >= 0 ? .03f : .24f)) continue;
      vec3 bn;  // the end of a low median is a kerb, not a post
      float bd = 1e9f, by = 0;
      for (int k = 0; k < 4; k++) {
        vec3 p{x, lerp(y0, y1, .1f + .8f * k / 3), z}, l = s.local(p), n;
        float d;
        if (s.inside(l, s.turnIn(s.vel(p) * -1.f), rad, n, d, s.Y.y > .6f) && d < bd) {
          bd = d;
          bn = n;
          by = p.y;
        }
      }
      if (bd < 1e8f) {
        vec3 n = (s.X * bn.x + s.Y * bn.y + s.Z * bn.z) * -1.f;
        add(s, nullptr, {x, by, z}, n, bd, -1, -1, .22f, id, rad > 0 ? 3.2f : 2.2f);
      }
    }
    if (q.prop >= 0 && (int)hit.size() > from && knock(s, id, from)) hit.resize(from);
  }
}

void Contacts::pair(Shell &a, Shell &b) {
  if (a.lo.x > b.hi.x || b.lo.x > a.hi.x || a.lo.z > b.hi.z || b.lo.z > a.hi.z || a.lo.y > b.hi.y || b.lo.y > a.hi.y) return;
  const bool level = dot(a.Y, b.Y) > .75f && a.c->s().cls == VC_CAR && b.c->s().cls == VC_CAR;
  for (int side = 0; side < 2; side++) {
    Shell &p = side ? b : a, &q = side ? a : b;
    for (int k = 0; k < p.h->n; k++) {
      int nd = p.h->skin[k];
      vec3 w = p.P[nd];
      if (w.x < q.lo.x || w.x > q.hi.x || w.y < q.lo.y || w.y > q.hi.y || w.z < q.lo.z || w.z > q.hi.z) continue;
      vec3 n;
      float d, over = 0, under = 0;
      const vec3 lp = level ? p.local(w) : vec3{0, 0, 0}, lq = q.local(w);
      if (level && !(p.c->s().mass > 2.2f * q.c->s().mass && len(p.c->v - q.c->v) > 15)) {
        over = std::max(0.f, lp.y - p.h->low);
        under = std::max(0.f, p.roof(lp.x) - lp.y);
      }
      if (!q.inside(lq, q.turnIn(p.vel(w) - q.vel(w)), 0, n, d, false, over, under)) continue;
      n = q.X * n.x + q.Y * n.y + q.Z * n.z;
      const bool push = level && fabsf(n.y) < .65f;
      if (push) n = norm(vec3{n.x, 0, n.z});
      if (side)
        add(a, &b, w, -n, d, -1, nd, .25f);
      else
        add(a, &b, w, n, d, nd, -1, .25f);
      if (push)
        hit.back().level = true, hit.back().mid = (std::max(w.y - over, w.y - lq.y + q.h->low) + std::min(w.y + under, w.y - lq.y + q.roof(lq.x))) * .5f;
    }
  }
}
