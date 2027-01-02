// Limp bodies, rays that meet vehicles, and the pose of everybody in a Snap (npcSkel).
#pragma once

#include <cmath>

#include "characters/person.h"
#include "core/math.h"
#include "game/snap.h"
#include "vehicles/vehicle.h"

// ---- vehicles as things to bump into, stand on and shoot at ----------------------
// A body is a box with a lower bonnet and boot. All of this works for cars on their side or roof as well.
float bodyTop(int kind, float x);  // height of the outside at x along the body, body frame
inline bool carNear(const Vehicle &c, vec3 p, float r) {
  float R = c.s().half.x + r + .6f;
  vec3 d = c.p - p;
  return c.on && fabsf(d.x) < R && fabsf(d.z) < R && fabsf(d.y) < R + 1;
}
inline vec3 carVel(const Vehicle &c, vec3 at) { return c.v + cross(c.w, at - c.cg()); }
// Pushes a ball out of a body. Returns the depth, 0 when it does not touch; n is the way out in the world.
float carBall(const Vehicle &c, vec3 at, float r, vec3 &n);
float carRay(const Vehicle &c, vec3 o, vec3 d, float best);  // distance along a ray to a body, or best
float carsRay(vec3 o, vec3 d, float best, int *who = nullptr, int skip = -1);
float carsGround(vec3 p, float yMax, int *who, int skip = -1);  // top of the highest body under a point and not above yMax, else far below

// ---- limp bodies -----------------------------------------------------------------
// The joints of a Skel as Verlet particles held together by the length of the bones, with weights, and with bending limits for knees, elbows and hips. For
// everybody who falls, off the skateboard as well.
// start() from whatever pose the body is in; step() until settled(); then rise() and keep stepping until standing().
struct Ragdoll {
  vec3 p[J_N], q[J_N];
  float L[33] = {}, t = 0, still = 0, slam = 0, upT = -1;
  int skip = -1, over = -1;
  bool on = false, front = false, wet = false;
  vec3 foot;
  float yaw = 0;
  float keep = .9992f, limit = 45;  // the share of its speed a joint keeps from step to step; the highest speed, m/s
  Skel lie;  // slam: hardest knock so far, m/s. skip: a vehicle that is ignored for the first moments. foot, yaw: where he stands up
  static const int (*bones())[2];
  void start(const Skel &k, vec3 v, vec3 spin = {0, 0, 0}, int skipVeh = -1, float dt = 1 / 120.f);
  void hit(vec3 at, vec3 dv, float dt = 1 / 120.f);  // a knock at a point: dv is the change of speed right there
  vec3 vel(float dt = 1 / 120.f) const { return ((p[0] - q[0]) + (p[1] - q[1])) * (.5f / dt); }
  bool settled() const { return still > .30f || t > 7; }
  bool standing() const { return upT > 1.30f; }
  void step(float dt);
  void brake();
  void leg(int hip, vec3 up, vec3 right);
  void rise();  // on his back he sits up towards his feet, on his face he pushes himself up
  Skel raw() const;
  Skel skel(const Look &l) const;
};

// ---- the pose of a passer-by, a policeman or anybody else in Snap::npc -----------
// COWER and HANDSUP: a is how far into it, 0..1. RUN: b > 0 throws the arms up in panic. AIM: a pitch of the gun, b recoil 0..1. PUNCH: a seconds into it, b 0
// jab, 1 cross, 2 hook, 3 kick, 4 bat. FALLEN: lying still, a varies it. The phase of anyone faster than a walk advances by speed * dt * TAU / strideOf(speed).
Skel npcSkel(const NpcS &n, const Look &l, const Snap &s);
