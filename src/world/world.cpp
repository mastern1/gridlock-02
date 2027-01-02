#include "world/world.h"

#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>

#include "map/map.h"
#include "map/roads.h"
#include "paint/atlas.h"
#include "places/places.h"
#include "render/mesh.h"
#include "render/renderer.h"
#include "vehicles/bike_art.h"
#include "vehicles/car_signs.h"

// ---- the loaded city ---------------------------------------------------------

float Tile::dist(vec3 p) const {
  float dx = std::max({x0 - p.x, 0.f, p.x - x1}), dz = std::max({z0 - p.z, 0.f, p.z - z1});
  return sqrtf(dx * dx + dz * dz);
}

int Slots::take(int n) {
  if (n <= 0) return 0;
  for (auto &g : gap)
    if (g.second >= n) {
      int a = g.first;
      g.first += n;
      g.second -= n;
      return a;
    }
  int a = top;
  top += n;
  return a;
}

void Slots::give(int a, int n) {
  if (n <= 0) return;
  gap.push_back({a, n});
  std::sort(gap.begin(), gap.end());
  std::vector<std::pair<int, int>> o;
  for (auto &g : gap) {
    if (!g.second) continue;
    if (!o.empty() && o.back().first + o.back().second == g.first)
      o.back().second += g.second;
    else
      o.push_back(g);
  }
  if (!o.empty() && o.back().first + o.back().second == top) {
    top = o.back().first;
    o.pop_back();
  }
  gap.swap(o);
}

std::vector<int> World::list(vec3 p, float r) const {
  std::vector<int> o;
  near(p.x, p.z, r, [&](int i, const Solid &) {
    o.push_back(i);
    return false;
  });
  return o;
}

std::vector<int> World::railList(vec3 p, float r) const {
  std::vector<int> o;
  railsNear(p.x, p.z, r, [&](int i, const Rail &) { o.push_back(i); });
  return o;
}

Ground World::ground(float x, float z, float yMax) const {
  Ground g{terrainY(x, z), terrainN(x, z), inPark(x, z) ? Kit::parkSurf(x, z) : terrainFlat(x, z) ? SF_ASPHALT : SF_DIRT, -1};
  for (int i : cell[cz(z) * GX + cx(x)]) {
    const Solid &s = sol[i];
    float u, v;
    if (!s.local(x, z, u, v)) continue;
    float sl, y = s.top(u, &sl);
    if (y <= yMax && y > g.y && !cone(s)) {
      g.y = y;
      g.surf = s.surf;
      g.id = i;
      g.n = sl != 0 ? norm(vec3{-sl * s.cs, 1, -sl * s.sn}) : vec3{0, 1, 0};
    }
  }
  return g;
}

void Overlay::build(const Kit &k, float ax, float bx, float az, float bz) {
  x0 = ax, z0 = az;
  nx = std::max(1, (int)ceilf((bx - ax) / G));
  nz = std::max(1, (int)ceilf((bz - az) / G));
  std::vector<std::vector<vec3>> sq((size_t)(nx * nz));
  const Mesh &m = k.mesh;
  std::vector<std::vector<const Solid *>> under(sq.size());  // the solids over each square: asking the kit goes through all of them every time
  for (const Solid &o : k.sol) {
    const vec2 r = o.reach();
    const int i0 = std::max(0, (int)((o.cx - r.x - ax) / G)), i1 = std::min(nx - 1, (int)((o.cx + r.x - ax) / G)),
              j0 = std::max(0, (int)((o.cz - r.y - az) / G)), j1 = std::min(nz - 1, (int)((o.cz + r.y - az) / G));
    for (int j = j0; j <= j1; j++)
      for (int i = i0; i <= i1; i++) under[(size_t)(j * nx + i)].push_back(&o);
  }
  auto low = [&](vec3 p) {
    float g = terrainY(p.x, p.z), u, v;
    const int i = std::min(nx - 1, std::max(0, (int)((p.x - ax) / G))), j = std::min(nz - 1, std::max(0, (int)((p.z - az) / G)));
    for (const Solid *o : under[(size_t)(j * nx + i)])
      if (o->local(p.x, p.z, u, v))
        if (const float y = o->top(u); y <= p.y + .001f && y > g) g = y;
    return p.y - g > .002f && p.y - g < HIGH;
  };
  for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
    const vec3 a = m.v[m.i[i]].p, b = m.v[m.i[i + 1]].p, c = m.v[m.i[i + 2]].p, n = cross(b - a, c - a);
    const float l = len(n);
    if (l < .004f || fabsf(n.y) < .9f * l || m.v[m.i[i]].n.y < .5f) continue;
    const float lx = std::min({a.x, b.x, c.x}), hx = std::max({a.x, b.x, c.x}), lz = std::min({a.z, b.z, c.z}), hz = std::max({a.z, b.z, c.z});
    if (hx < ax || lx > bx || hz < az || lz > bz) continue;
    const vec3 mid = (a + b + c) / 3.f;
    if (!low(mid) && !low(lerp(mid, a, .9f)) && !low(lerp(mid, b, .9f)) && !low(lerp(mid, c, .9f))) continue;
    const int i0 = std::max(0, (int)((lx - ax) / G)), i1 = std::min(nx - 1, (int)((hx - ax) / G)), j0 = std::max(0, (int)((lz - az) / G)),
              j1 = std::min(nz - 1, (int)((hz - az) / G));
    for (int j = j0; j <= j1; j++)
      for (int q = i0; q <= i1; q++) sq[(size_t)(j * nx + q)].insert(sq[(size_t)(j * nx + q)].end(), {a, b, c});
  }
  first.assign(sq.size() + 1, 0);
  tri.clear();
  for (size_t i = 0; i < sq.size(); i++) {
    tri.insert(tri.end(), sq[i].begin(), sq[i].end());
    first[i + 1] = (uint32_t)tri.size();
  }
}

float Overlay::top(float x, float z, float y) const {
  const int i = (int)floorf((x - x0) / G), j = (int)floorf((z - z0) / G);
  float best = y;
  if (first.empty() || i < 0 || j < 0 || i >= nx || j >= nz) return best;
  for (uint32_t k = first[(size_t)(j * nx + i)], e = first[(size_t)(j * nx + i) + 1]; k < e; k += 3) {
    const vec3 a = tri[k], b = tri[k + 1], c = tri[k + 2];
    const float d = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z), u = ((x - a.x) * (c.z - a.z) - (c.x - a.x) * (z - a.z)) / d,
                v = ((b.x - a.x) * (z - a.z) - (x - a.x) * (b.z - a.z)) / d;
    if (u < 0 || v < 0 || u + v > 1) continue;
    const float h = a.y + (b.y - a.y) * u + (c.y - a.y) * v;
    if (h > best && h < y + HIGH) best = h;
  }
  return best;
}

float World::drawn(float x, float z, float y) const {
  float best = y;
  const int a = std::max(0, std::min(AX - 1, (int)floorf((x + 2060) / AC))), b = std::max(0, std::min(AZ - 1, (int)floorf((z + 1480) / AC)));
  for (const Tile *t : about[(size_t)(b * AX + a)])
    if (t->state == Tile::LIVE && x >= t->x0 && x <= t->x1 && z >= t->z0 && z <= t->z1) best = std::max(best, t->overlay.top(x, z, y));
  return best;
}

bool World::collide(vec3 &p, float r, float step, float height, vec3 &nOut, int ignore, int *who) const {
  bool hit = false;
  nOut = {0, 0, 0};
  for (int i : cell[cz(p.z) * GX + cx(p.x)]) {
    const Solid &s = sol[i];
    if (i == ignore || s.y0 > p.y + height || cone(s)) continue;
    float u, v;
    if (!s.local(p.x, p.z, u, v, r) || s.top(clampf(u, -s.hx, s.hx)) <= p.y + step) continue;
    vec2 w;
    if (!s.push(p.x, p.z, r, w)) continue;
    vec3 q{w.x, 0, w.y};
    p += q;
    nOut += q;
    hit = true;
    if (who) *who = i;
  }
  if (hit) nOut = norm(nOut);
  return hit;
}

float World::ray(vec3 o, vec3 d, float maxT, bool all, int *who) const {
  float best = maxT;
  stamp++;
  float hx = fabsf(d.x) > 1e-6f ? GC / fabsf(d.x) : 1e9f, hz = fabsf(d.z) > 1e-6f ? GC / fabsf(d.z) : 1e9f;
  int a = cx(o.x), b = cz(o.z);
  float gx = (o.x + 2060) / GC, gz = (o.z + 1480) / GC, tx = d.x > 0 ? (floorf(gx) + 1 - gx) * hx : (gx - floorf(gx)) * hx,
        tz = d.z > 0 ? (floorf(gz) + 1 - gz) * hz : (gz - floorf(gz)) * hz, t = 0;
  for (int guard = 0; guard < 1200; guard++) {
    for (int i : cell[b * GX + a])
      if (mark[i] != stamp) {
        mark[i] = stamp;
        const Solid &s = sol[i];
        if ((s.thin && !all) || s.yb < s.y0) continue;
        float h = s.hit(o, d, best);
        if (h < best) {
          best = h;
          if (who) *who = i;
        }
      }
    t = std::min(tx, tz);
    if (t > best) break;
    if (tx < tz) {
      a += d.x > 0 ? 1 : -1;
      tx += hx;
    } else {
      b += d.z > 0 ? 1 : -1;
      tz += hz;
    }
    if (a < 0 || b < 0 || a >= GX || b >= GZ) break;
  }
  return best;
}

float World::sight(vec3 o, vec3 d, float maxT, bool all) const {
  float t = ray(o, d, maxT, all);
  if (d.y > -.02f && terrainFlat(o.x, o.z) && terrainFlat(o.x + d.x * t, o.z + d.z * t)) return t;
  for (float s = 0; s < t; s += std::max(.5f, t / 40)) {
    vec3 p = o + d * s;
    if (p.y < terrainY(p.x, p.z)) return s;
  }
  return t;
}

bool World::clear(vec3 a, vec3 b) const {
  vec3 e = b - a;
  float L = len(e);
  return L < .01f || ray(a, e / L, L) >= L - .02f;
}

// ---- props ----
void World::breakProp(int i) {
  Prop &q = props[i];
  if (q.broken) return;
  q.broken = true;
  q.brokenAt = gTime;
  for (int k = 0; k < q.nsol; k++) {
    Solid &s = sol[q.sol0 + k];
    s.y0 = 1e6f;
    s.ya = s.yb = -1e6f;
  }
  for (int k = 0; k < q.nrail; k++)
    for (auto &p : rails[q.rail0 + k].p) p.y = -1e6f;
}

void World::place(const Kit &k, const Prop &q, std::vector<Solid> &so, std::vector<Rail> &ra, std::vector<Emitter> *em) {
  float c = cosf(q.yaw), s = sinf(q.yaw);
  for (Solid o : k.sol) {
    float x = o.cx * c - o.cz * s, z = o.cx * s + o.cz * c, cs = o.cs * c - o.sn * s, sn = o.sn * c + o.cs * s;
    o.cx = x + q.p.x;
    o.cz = z + q.p.z;
    o.cs = cs;
    o.sn = sn;
    o.y0 += q.p.y;
    o.ya += q.p.y;
    o.yb += q.p.y;
    so.push_back(o);
  }
  for (Rail r : k.rails) {
    for (auto &p : r.p) p = q.p + vec3{p.x * c - p.z * s, p.y, p.x * s + p.z * c};
    ra.push_back(r);
  }
  if (em)
    for (Emitter e : k.emit) {
      e.p = q.p + vec3{e.p.x * c - e.p.z * s, e.p.y, e.p.x * s + e.p.z * c};
      em->push_back(e);
    }
}

// ---- tiles ----
void World::addTile(TileKind k, int a, int b, float x0, float x1, float z0, float z1) {
  auto t = std::make_unique<Tile>();
  t->id = (int)tile.size();
  t->kind = k;
  t->a = a;
  t->b = b;
  t->x0 = x0;
  t->x1 = x1;
  t->z0 = z0;
  t->z1 = z1;
  tile.push_back(std::move(t));
}

void World::listTiles() {
  for (auto &b : gMap.block)
    if (b.special != BK_PARK) addTile(TK_BLOCK, b.id, 0, avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  for (int n = ST_LO; n < ST_HI; n++) {
    addTile(TK_SHORE, n, 0, SHORE_W - (n == 50 ? 320 : n == 46 || n == 51 || n == 36 ? 240 : 90), avX(A12), stZ(n + 1), stZ(n));
    addTile(TK_EAST, n, 0, avX(A1), SHORE_E, stZ(n + 1), stZ(n));
  }
  for (int j = 0; j < 4; j++)
    for (int i = 0; i < 4; i++) addTile(TK_PARK, i, j, avX(A8) + 132 * i, avX(A8) + 132 * (i + 1), -912 - 127.f * (4 - j), -912 - 127.f * (3 - j));
  for (int i = -1; i < AV_N; i++) {
    float x0 = i < 0 ? SHORE_W : avX(i), x1 = i + 1 < AV_N ? avX(i + 1) : SHORE_E;
    if (i < A8 || i >= A5) addTile(TK_EDGE_N, i, 0, x0, x1, stZ(ST_HI) - 110, stZ(ST_HI));
    addTile(TK_EDGE_S, i, 0, x0, x1, stZ(ST_LO), stZ(ST_LO) + 110);
  }
  for (int i = 0; i < 13; i++) {
    float x1 = BR_X0 - i * 100.f;
    addTile(TK_BRIDGE, i, 0, std::max(x1 - 100, BR_X2), x1, BR_Z - 40, BR_Z + 40);
  }
  for (int j = 0; j < 20; j++)
    for (int i = 0; i < 4; i++) addTile(TK_JERSEY, i, j, -1960 + 175.f * i, -1960 + 175.f * (i + 1), -1500 + 135.f * j, -1500 + 135.f * (j + 1));
  addTile(TK_WATER, 0, 0, MAP_X0 - 1500, MAP_X1 + 1500, MAP_Z0 - 1500, MAP_Z1 + 1500);
  about.assign((size_t)(AX * AZ), {});
  for (auto &t : tile)
    for (int b = 0; b < AZ; b++)
      for (int a = 0; a < AX; a++) {
        const float x = -2060 + AC * a, z = -1480 + AC * b;  // the outermost squares go on for ever, as places outside the map are looked up there
        if ((a == 0 || t->x1 >= x) && (a == AX - 1 || t->x0 <= x + AC) && (b == 0 || t->z1 >= z) && (b == AZ - 1 || t->z0 <= z + AC)) about[(size_t)(b * AX + a)].push_back(t.get());
      }
}

void World::buildNear(const Tile &t, Kit &k) {
  switch (t.kind) {
    case TK_BLOCK:
      k.blockNear(gMap.block[t.a]);
      break;
    case TK_SHORE:
      k.shoreNear(t.a);
      break;
    case TK_EAST:
      k.eastNear(t.a);
      break;
    case TK_PARK:
      k.parkNear(t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_EDGE_N:
    case TK_EDGE_S:
      k.edgeNear(t.kind == TK_EDGE_N, t.a, t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_BRIDGE:
      k.bridgeNear(t.x0, t.x1);
      break;
    case TK_JERSEY:
      k.jerseyNear(t.x0, t.x1, t.z0, t.z1);
      break;
    default:
      break;
  }
  k.edges();
  k.settle();
}

void World::buildFar(const Tile &t, Kit &k) {
  switch (t.kind) {
    case TK_BLOCK:
      k.blockFar(gMap.block[t.a]);
      break;
    case TK_SHORE:
      k.shoreFar(t.a);
      break;
    case TK_EAST:
      k.eastFar(t.a);
      break;
    case TK_PARK:
      k.parkFar(t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_EDGE_N:
    case TK_EDGE_S:
      k.edgeFar(t.kind == TK_EDGE_N, t.a, t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_BRIDGE:
      k.bridgeFar(t.x0, t.x1);
      break;
    case TK_JERSEY:
      k.jerseyFar(t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_WATER:
      k.waterFar();
      break;
  }
}

Kit *World::assemble(const Tile &t) const {
  Kit *k = new Kit;
  buildNear(t, *k);
  for (auto &q : k->props) {
    q.sol0 = (int)k->sol.size();
    q.rail0 = (int)k->rails.size();
    place(proto[q.kind], q, k->sol, k->rails, &k->emit);
    q.nsol = (int)k->sol.size() - q.sol0;
    q.nrail = (int)k->rails.size() - q.rail0;
    for (int i = 0; i < q.nrail; i++) k->rails[q.rail0 + i].finish();
    int id = (int)(&q - k->props.data());
    for (int i = 0; i < q.nsol; i++) k->sol[q.sol0 + i].prop = id;
  }
  return k;
}

void World::prepare(Tile &t) const {
  Kit *k = assemble(t);
  t.overlay.build(*k, t.x0, t.x1, t.z0, t.z1);
  t.cm = cook(k->mesh, 16);
  t.cg = cook(k->glass, 32);
  k->mesh = Mesh();
  k->glass = Mesh();
  t.kit = k;
  t.state = Tile::BUILT;
}

void World::commit(Tile &t) {
  Kit &k = *t.kit;
  t.nsol = (int)k.sol.size();
  t.sol0 = sSol.take(t.nsol);
  if (sSol.top > (int)sol.size()) sol.resize(sSol.top);
  mark.resize(sol.size(), 0);
  t.nrail = (int)k.rails.size();
  t.rail0 = sRail.take(t.nrail);
  if (sRail.top > (int)rails.size()) rails.resize(sRail.top);
  t.nprop = (int)k.props.size();
  t.prop0 = sProp.take(t.nprop);
  if (sProp.top > (int)props.size()) props.resize(sProp.top);
  for (int i = 0; i < t.nsol; i++) {
    Solid &s = sol[t.sol0 + i] = k.sol[i];
    if (s.prop >= 0) s.prop += t.prop0;
    vec2 r = s.reach();
    int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) cell[b * GX + a].push_back(t.sol0 + i);
  }
  for (int i = 0; i < t.nrail; i++) {
    Rail &r = rails[t.rail0 + i] = k.rails[i];
    eachCell(r, [&](std::vector<int> &c) {
      if (c.empty() || c.back() != t.rail0 + i) c.push_back(t.rail0 + i);
    });
  }
  for (int i = 0; i < t.nprop; i++) {
    Prop &q = props[t.prop0 + i] = k.props[i];
    q.sol0 += t.sol0;
    q.rail0 += t.rail0;
  }
  t.emit = k.emit;
  t.lights = k.lights;
  if (len(vec3{k.fountain.x, 0, k.fountain.z}) > 0) {
  }
  t.mesh.commit(t.cm);
  t.glass.commit(t.cg);
  t.cm = Cooked();
  t.cg = Cooked();
  delete t.kit;
  t.kit = nullptr;
  t.state = Tile::LIVE;
  t.going = false;
  t.swap = -9;
  live++;
  relist();
  version++;
}

void World::drop(Tile &t) {
  for (int i = t.sol0; i < t.sol0 + t.nsol; i++) {
    Solid &s = sol[i];
    vec2 r = s.reach();
    int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) {
        auto &c = cell[b * GX + a];
        c.erase(std::remove_if(c.begin(), c.end(), [&](int q) { return q >= t.sol0 && q < t.sol0 + t.nsol; }), c.end());
      }
  }
  for (int i = t.rail0; i < t.rail0 + t.nrail; i++) {
    eachCell(rails[i], [&](std::vector<int> &c) { c.erase(std::remove(c.begin(), c.end(), i), c.end()); });
    rails[i] = Rail();
  }
  sSol.give(t.sol0, t.nsol);
  sRail.give(t.rail0, t.nrail);
  sProp.give(t.prop0, t.nprop);
  t.nsol = t.nrail = t.nprop = 0;
  t.mesh.free();
  t.glass.free();
  t.overlay = Overlay();
  t.emit.clear();
  t.lights.clear();
  t.state = Tile::EMPTY;
  live--;
  relist();
  version++;
}

void World::relist() {
  emit.clear();
  for (auto &t : tile)
    if (t->state == Tile::LIVE) emit.insert(emit.end(), t->emit.begin(), t->emit.end());
}

// ---- workers ----
void World::run() {
  for (;;) {
    Tile *t;
    {
      std::unique_lock<std::mutex> l(mx);
      cv.wait(l, [&] { return stop || !jobs.empty(); });
      if (stop) return;
      t = jobs.front();
      jobs.pop_front();
    }
    prepare(*t);
  }
}

void World::shut() {
  {
    std::lock_guard<std::mutex> l(mx);
    stop = true;
  }
  cv.notify_all();
  for (auto &t : pool) t.join();
  pool.clear();
}

void World::init(const std::function<void(float)> &show) {
  gMap.build();
  gAtlas.begin();
  {
    Kit k;
    k.paintProps();
    k.paintShops();
    k.paintCity();
    k.paintWest();
    k.paintEast();
    k.paintJersey();
  }
  CarSigns::paint();
  LawSigns::paint();
  paintBikes();
  paintPlaces();
  gAtlas.finish();
  show(.56f);
  cell.resize(GX * GZ);
  rcell.resize(GX * GZ);
  for (int i = 0; i < PR_COUNT; i++) {
    proto[i].protoProp(i);
    proto[i].edges();
    if (!proto[i].mesh.i.empty()) propMesh[i].upload(proto[i].mesh);
    if (!proto[i].glass.i.empty()) propGlass[i].upload(proto[i].glass);
  }
  listTiles();
  const int n = (int)tile.size(), PART = 90;  // a part at a time, so that the next one finds the memory of the last
  for (int a = 0; a < n; a += PART) {
    std::vector<Cooked> far(std::min(PART, n - a));
    parallel((int)far.size(), [&](int i) {
      Kit k;
      buildFar(*tile[a + i], k);
      far[i] = cook(k.mesh, 128);
    });
    for (size_t i = 0; i < far.size(); i++)
      if (!far[i].i.empty()) tile[a + i]->far.commit(far[i]);
    show(.56f + .16f * std::min(n, a + PART) / n);
  }
  workers = std::max(2, std::min(6, (int)std::thread::hardware_concurrency() - 3));
  for (int i = 0; i < workers; i++) pool.emplace_back([this] { run(); });
}

void World::stream(vec3 p, vec3 v, bool block) {
  for (;;) {
    std::vector<Tile *> want;
    int busy = 0;
    vec3 q = p + v * 1.6f;
    for (auto &t : tile) {
      if (t->kind == TK_WATER) continue;
      t->d = std::min(t->dist(p), t->dist(q));
      int s = t->state;
      if (s == Tile::QUEUED) busy++;
      if (s == Tile::LIVE) {
        const bool out = t->d > DROP_R && !hold;
        if (out != t->going) {
          t->going = out;
          t->swap = gTime - std::max(0.f, SWAP - (gTime - t->swap));
        }
        if (out && (block || gTime - t->swap >= SWAP)) drop(*t);
      }
      if (s == Tile::EMPTY && t->d < NEAR_R) want.push_back(t.get());
      if (s == Tile::BUILT || (s == Tile::QUEUED && t->d < 1)) {
      }
    }
    std::sort(want.begin(), want.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
    {
      std::lock_guard<std::mutex> l(mx);
      for (Tile *t : want) {
        if (!block && busy >= workers + 1) break;
        t->state = Tile::QUEUED;
        jobs.push_back(t);
        busy++;
      }
    }
    cv.notify_all();
    int done = 0;
    bool gap = false;
    std::vector<Tile *> ready;
    for (auto &t : tile)
      if (t->state == Tile::BUILT) ready.push_back(t.get());
    std::sort(ready.begin(), ready.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
    for (Tile *t : ready) {
      if (!block && done && t->d > 12) break;
      commit(*t);
      if (!block) t->swap = gTime;
      done++;
    }
    for (auto &t : tile)
      if (t->state != Tile::LIVE && t->kind != TK_WATER) gap |= block ? t->d < NEAR_R : t->d < 1;
    if (!gap) return;
    std::this_thread::sleep_for(std::chrono::milliseconds(1));  // the ground under the player must exist before the next step
  }
}

void World::draw(vec3 eye, vec3 fwd) {
  R.statics.clear();
  R.glassy.clear();
  R.fades.clear();
  for (auto &t : tile) {
    if (t->state == Tile::LIVE) {
      R.statics.push_back(&t->mesh);
      if (float k = (gTime - t->swap) / SWAP; k < 1 && t->far.n) {
        k = t->going ? 1 - sat(k) : sat(k);
        R.fades.push_back({&t->mesh, k, false});
        R.fades.push_back({&t->far, k, true});
      }
      if (t->glass.n) R.glassy.push_back(&t->glass);
    } else if (t->far.n)
      R.statics.push_back(&t->far);
    if (t->state != Tile::LIVE) continue;
    if (gEnv.lamps())
      for (auto &l : t->lights)
        if (len(l.p - eye) < l.r + 160) R.light(l.p, l.c * (gEnv.night() * .5f), l.r, l.d, l.cone);
    for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
      const Prop &q = props[i];
      if (q.broken && gTime >= q.brokenAt) continue;
      vec3 d = q.p - eye;
      float L = len(d);
      if (L > 210 || (PROPS[q.kind].h < 1.6f && L > 110) || (dot(d, fwd) < -30)) continue;
      mat4 X = mAt(q.p, q.yaw);
      if (propMesh[q.kind].n) R.inst(&propMesh[q.kind], X);
      if (propGlass[q.kind].n) R.inst(&propGlass[q.kind], X);
      if (q.kind == PR_LAMP && gEnv.lamps()) R.lamp(xform(X, {2.32f, 7.7f, 0}));
    }
  }
  if (gEnv.lamps())
    for (auto &e : emit)
      if (e.kind == 6) R.lamp(e.p);
  R.statVer = version;
}

void EventBus::flip() {
  last.swap(now);
  now.clear();
}

void lanternLights(vec3 eye) {
  if (!gEnv.lamps()) return;
  std::vector<std::pair<float, vec3>> v;
  for (auto &e : W.emit)
    if (e.kind == 5) {
      float d = len(e.p - eye);
      if (d < 75) v.push_back({d, e.p});
    }
  size_t n = std::min<size_t>(v.size(), 12);
  std::partial_sort(v.begin(), v.begin() + n, v.end(), [](auto &a, auto &b) { return a.first < b.first; });
  for (size_t i = 0; i < n; i++) R.light(v[i].second, vec3{1.f, .80f, .52f} * (2.2f * smooth(75, 55, v[i].first)), 13);
}
