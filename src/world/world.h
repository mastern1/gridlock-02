// The World keeps the tiles around the player loaded and answers every question about the ground and the walls. Also gEvents, the news of the last tick, with
// which the parts of the game tell each other things.
#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

#include "core/math.h"
#include "render/environment.h"
#include "render/gpu.h"
#include "world/kit.h"
#include "world/world_types.h"

enum TileKind { TK_BLOCK, TK_SHORE, TK_EAST, TK_PARK, TK_EDGE_N, TK_EDGE_S, TK_BRIDGE, TK_JERSEY, TK_WATER };
// Flat things drawn a little above the ground of the collisions (paving, paint, mats, lawns): their triangles, sorted into squares of 4 m.
struct Overlay {
  static constexpr float G = 4, HIGH = .07f;  // side of a square; what lies higher than this is not an overlay any more
  int nx = 0, nz = 0;
  float x0 = 0, z0 = 0;
  std::vector<uint32_t> first;  // where the list of each square starts
  std::vector<vec3> tri;        // three corners each
  void build(const Kit &k, float ax, float bx, float az, float bz);
  float top(float x, float z, float y) const;  // highest one over (x, z) from y to y + HIGH, or y
};
struct Tile {
  enum State { EMPTY, QUEUED, BUILT, LIVE };
  int id = 0;
  TileKind kind = TK_BLOCK;
  int a = 0, b = 0;
  float x0 = 0, x1 = 0, z0 = 0, z1 = 0;
  std::atomic<int> state{EMPTY};  // a, b: which block, street or cell of its kind
  GpuMesh mesh, glass, far;
  Kit *kit = nullptr;
  Cooked cm, cg;
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0, prop0 = 0, nprop = 0;
  Overlay overlay;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  vec4 fountain{0, 0, 0, 0};
  float d = 0, swap = -9;
  bool going = false;  // swap: when its near and far looks last changed places; going: on the way back to the far one
  float dist(vec3 p) const;
};
// Hands out runs of consecutive slots, so indices into the shared arrays stay valid while a tile is loaded.
struct Slots {
  std::vector<std::pair<int, int>> gap;
  int top = 0;
  int take(int n);
  void give(int a, int n);
};

struct World {
  static constexpr float GC = 8, PAD = 1.3f, NEAR_R = 150, DROP_R = 230, SWAP = .7f;
  static const int GX = 512, GZ = 340;  // collision cells; NEAR_R: tiles closer than this are built in full, and dropped beyond DROP_R; SWAP: seconds in which
                                        // one look melts into the other
  static constexpr float AC = 64;
  static const int AX = 64, AZ = 43;
  std::vector<std::vector<const Tile *>> about;  // the tiles that touch each square of 64 m
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Prop> props;
  std::vector<Emitter> emit;
  Slots sSol, sRail, sProp;
  std::vector<std::vector<int>> cell, rcell;
  mutable std::vector<uint32_t> mark;
  mutable uint32_t stamp = 0;
  std::vector<std::unique_ptr<Tile>> tile;
  vec3 fountain{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;
  int version = 0;
  GpuMesh propMesh[PR_COUNT], propGlass[PR_COUNT];
  Kit proto[PR_COUNT];
  int live = 0;  // version changes whenever the loaded set does

  // ---- queries. Indices into sol, rails and props stay valid while their tile is loaded ----
  static int cx(float x) { return std::max(0, std::min(GX - 1, (int)floorf((x + 2060) / GC))); }
  static int cz(float z) { return std::max(0, std::min(GZ - 1, (int)floorf((z + 1480) / GC))); }
  // Calls fn(index, solid) for every solid whose footprint may come within r of (x, z); fn returns true to stop.
  template <class F>
  void near(float x, float z, float r, F &&fn) const {
    if (r <= PAD) {
      for (int i : cell[cz(z) * GX + cx(x)])
        if (fn(i, sol[i])) return;
      return;
    }
    stamp++;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : cell[b * GX + a])
          if (mark[i] != stamp) {
            mark[i] = stamp;
            if (fn(i, sol[i])) return;
          }
  }
  template <class F>
  void railsNear(float x, float z, float r, F &&fn) const {  // fn(index, rail)
    std::vector<int> seen;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : rcell[b * GX + a])
          if (std::find(seen.begin(), seen.end(), i) == seen.end()) {
            seen.push_back(i);
            fn(i, rails[i]);
          }
  }
  std::vector<int> list(vec3 p, float r) const;
  std::vector<int> railList(vec3 p, float r) const;
  // The highest surface at (x, z) that is not above yMax; the land itself when nothing stands there.
  Ground ground(float x, float z, float yMax) const;
  // Where feet are seen to stand: y is the height ground() gives, the result the surface drawn over it. For pictures only.
  float drawn(float x, float z, float y) const;
  bool cone(const Solid &s) const {
    return s.prop >= 0 && props[s.prop].kind == PR_CONE;
  }  // only cars feel traffic cones; whoever walks or rolls into one kicks it over
  // Push a vertical capsule out of anything taller than a step. Returns the summed push direction. r up to 1.3 m.
  bool collide(vec3 &p, float r, float step, float height, vec3 &nOut, int ignore = -1, int *who = nullptr) const;
  float ray(vec3 o, vec3 d, float maxT, bool all = false,
            int *who = nullptr) const;  // distance to the first solid along a ray; thin things only when all is set. The land is not included
  // As ray, but the land counts too.
  float sight(vec3 o, vec3 d, float maxT, bool all = false) const;
  bool clear(vec3 a, vec3 b) const;

  // ---- props ----
  // Takes a broken prop out of the world; whoever knocked it down spawns the flying piece.
  void breakProp(int i);
  static void place(const Kit &k, const Prop &q, std::vector<Solid> &so, std::vector<Rail> &ra,
                    std::vector<Emitter> *em);  // a prototype's solids and edges, moved into place

  // ---- tiles ----
  void addTile(TileKind k, int a, int b, float x0, float x1, float z0, float z1);
  void listTiles();
  static void buildNear(const Tile &t, Kit &k);
  static void buildFar(const Tile &t, Kit &k);
  // A finished tile with the solids and edges of its props.
  Kit *assemble(const Tile &t) const;
  // Everything a worker can do for a tile without touching the World.
  void prepare(Tile &t) const;
  void commit(Tile &t);
  template <class F>
  static void eachCellOf(const Rail &r, std::vector<std::vector<int>> &g, F &&f) {
    int last = -1;
    for (float s = 0;; s += GC * .45f) {
      vec3 p = r.at(std::min(s, r.total));
      int c = cz(p.z) * GX + cx(p.x);
      if (c != last) f(g[c]);
      last = c;
      if (s >= r.total) break;
    }
  }
  template <class F>
  void eachCell(const Rail &r, F &&f) {
    eachCellOf(r, rcell, f);
  }
  void drop(Tile &t);
  void relist();

  // ---- workers ----
  bool hold = false;
  std::vector<std::thread> pool;
  std::mutex mx;
  std::condition_variable cv;
  std::deque<Tile *> jobs;
  bool stop = false;
  int workers = 1;
  void run();
  void shut();
  ~World() { shut(); }  // whichever way the program ends
  template <class F>
  static void parallel(int n, F &&f) {
    int k = std::max(1, (int)std::thread::hardware_concurrency());
    std::atomic<int> at{0};
    std::vector<std::thread> v;
    for (int i = 0; i < k; i++)
      v.emplace_back([&] {
        for (int j; (j = at++) < n;) f(j);
      });
    for (auto &t : v) t.join();
  }

  void init(const std::function<void(float)> &show);  // show: told now and then how far it has come
  // Keeps the right tiles loaded around p; v lets it look ahead. Call once per frame. With block set it finishes everything in range before returning.
  void stream(vec3 p, vec3 v, bool block = false);
  // Hands this frame's static geometry and props to the renderer.
  void draw(vec3 eye, vec3 fwd);
};
inline World W;
// ---- what just happened ------------------------------------------------------
// Systems tell each other things through this list. Events raised during one tick can be read by everyone until the end of the next.
enum EvType {
  EV_CRASH,
  EV_PED_HIT,
  EV_PED_SCARED,
  EV_SHOT,
  EV_PUNCH,
  EV_JACK,
  EV_ENTER,
  EV_EXIT,
  EV_HORN,
  EV_PROP,
  EV_WRECKED,
  EV_EXPLODE,
  EV_TRICK,
  EV_BAIL,
  EV_WASTED,
  EV_BUSTED,
  EV_SPLASH,
  EV_NEARMISS,
  EV_AIR,
  EV_CASH,
  EV_COP_HIT
};
struct Event {
  int type;
  vec3 p;
  float mag;
  int who, by;
};  // who: vehicle, pedestrian or prop index; by: 0 the player, -1 nobody in particular, else a DriverKind. mag: closing speed, points, seconds or dollars as
    // fits the type
struct EventBus {
  std::vector<Event> now, last;
  void push(int t, vec3 p, float mag = 0, int who = -1, int by = -1) {
    if (now.size() < 256) now.push_back({t, p, mag, who, by});
  }
  void flip();
};  // read `last`
inline EventBus gEvents;

// After dark: pools of warm light under the lantern posts nearest the camera. The posts are baked into the tiles; each leaves an emitter of kind 5 at its bell.
void lanternLights(vec3 eye);
