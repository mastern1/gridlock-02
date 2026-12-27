// Wheels, everything the models need on the graphics card, and the garage that owns all vehicles.
#pragma once

#include <cstdint>
#include <cstdio>
#include <functional>
#include <vector>

#include "characters/person.h"
#include "core/math.h"
#include "game/snap.h"
#include "render/environment.h"
#include "render/gpu.h"
#include "render/mesh.h"
#include "vehicles/car_signs.h"
#include "vehicles/car_skin.h"
#include "vehicles/vehicle.h"

struct CarArt {
  static const int CREW = 7;  // seated stand-ins: six civilians and a police officer
  struct Lod {
    GpuMesh whole, glass, body, part[VP_N], pane[VP_N], dpane[4];
  };  // whole and glass: everything in one piece, for cars that are still in one piece
  struct Husk {
    GpuMesh body, guts, wheel, part[VP_N];
  } husk[VK_N];  // burnt out: bare, rusting metal and ash
  Lod lod[VK_N][2];
  GpuMesh far[VK_N], mids[VK_N], guts[VK_N], lit[VK_N][LT_N], wheel[VK_N][3][3], helm, plate[CarSigns::PLATES], livery[VK_N][4], crack[VK_N][8], shard[VK_N][8],
      sitter[2][CREW], crew;
  Mesh shape[VK_N];  // mids: the middle version with glass and wheels baked in, one draw per car. sitter[0] holds a steering wheel, [1] rides along; crack,
                     // shard: windscreen, rear, left, right, then the four door windows
  static const int TOPX = 128, TOPZ = 48;
  std::vector<float> tops[VK_N];  // height of the outside seen from above, in body axes: what one stands on
  void survey(int k, const Mesh &whole);
  float top(int k, float x, float z) const;
  vec3 pivot[VK_N][VP_N], mid[VK_N][VP_N],
      size[VK_N][VP_N];  // hinge, middle and half size of every part, in body axes. A flying piece (DebS) is drawn around its middle
  struct Info {
    vec3 helm, head, tail;
    float helmR, helmTilt, floorY, roofY;
    mat4 plate[2];
    int plateOn[2];
  } info[VK_N];
  int wheels[VK_N] = {};  // wheels: how many designs a kind comes with
  static void wheelsFor(int k, std::vector<int> &w);
  void init();
  static Mesh printed(Mesh a, bool across, vec4 uv);  // a pane as a carrier for printed cracks
  static Mesh burnt(Mesh a);
  static Mesh road(Mesh a, float r);  // grime thrown up along the sills
  // Joints of someone sitting in a car, in body axes. steer: angle of the steering wheel; ride: a passenger, hands in the lap.
  static Skel sit(const Info &f, vec3 hip, float steer, bool ride);
  static Look crewLook(uint32_t gen, int driver);  // who drives this one: nothing that would not fit under a roof
  // Where a wheel hangs: its hub in body axes.
  static vec3 hub(int k, int i, float susp) { return wheelHub(k, i, susp, nullptr); }
};
inline CarArt carArt;
// Joints of a car's driver in the world, from the snapshot alone.
Skel driverSkel(const VehS &o);

struct Garage {
  Vehicle v[VEH_MAX];
  Rng r{808};
  uint32_t gens = 0;
  void init();
  int spawn(int kind, vec3 p, float yaw, VehMode m = VM_PARKED, vec3 col = {-1, 0, 0});  // returns the index, or -1 when the pool is full
  void remove(int i) {
    if (i >= 0) v[i].on = false;
  }
  vec3 paintFor(int kind);
  int nearest(vec3 p, float maxD, const std::function<bool(const Vehicle &)> &ok = nullptr) const;  // by the distance to the body box
  void step(float dt);
  void write(Snap &s) const;
  void solve(float dt);
  void people(float dt);
  void explode(int i, int by = -1);
  void hurt(int i, vec3 p, vec3 dir, float amount, int by = -1);
  void draw(const Snap &s, const View &v);  // in characters/riders.cpp
};
inline Garage cars;
