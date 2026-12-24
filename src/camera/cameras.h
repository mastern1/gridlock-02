// The cameras behind the skater, the walker and the car.
#pragma once

#include "core/math.h"
#include "game/snap.h"
#include "render/environment.h"
#include "skate/skater.h"

// ---- the live camera ----
struct ChaseCam {
  float yaw = 0, yawV = 0, dist = 4.4f, height = 1.7f, fov = 1.05f;
  vec3 tgt, eye;
  int mode = 0;
  bool init = false;
  float titleT = 0, blend = 0, boom = 9, lift = 0, dodge = 0, dodgeTo = 0, hid = 0, clear = 0;
  void snapTo(const Snap &s);
  // Is something slim (lamp post, trunk, phone booth) standing between two points?
  static bool post(vec3 a, vec3 b);
  // Slides the lens around trunks and posts instead of through them. b: the way it looks, rt: its right.
  static void aside(vec3 &e, vec3 b, vec3 rt);
  // How far one can see from o towards d before a vehicle is in the way.
  static float traffic(vec3 o, vec3 d, float L, float pad, int skip = -1);
  // How far along a..b (0..1) the first fence panel stands.
  static float fence(vec3 a, vec3 b);
  View update(const Snap &s, const Skater &k, float dt, bool title);
};
inline ChaseCam cam;
// ---- cameras on foot, in the water, at the wheel and at the end ------------------
// Everything hangs on a pivot near the body or the roof of the car. The mouse turns the camera around it; left alone, it swings in behind by itself.
struct ModeCam {
  float climb = 0, tightT = 0, dodge = 0, dodgeTo = 0, hid = 0, yaw = 0, pitch = .14f, dist = 4, fov = 1.05f, freeT = 0, roll = 0, side = .34f, revT = 0,
        back = 0, over = 0, lift = 0, blend = 1, clock = 0;
  vec3 eye, piv, oldEye, oldAt, relEye, relAt;
  float oldFov = 1, seat = 0, seen = 0, spin = 0, hd0 = 0, clear = 0;
  bool init = false;
  bool through = false;
  int mode = 0, was = -1;  // mode: C key, 0 normal 1 far 2 close. lift: looking down on him when his back is to a wall. climb: looking over the car behind his.
                           // dodge: a step sideways when something slim hides him. over: seconds since it all ended
  void look(float mx, float my);
  // How far the camera may stand from o towards d: feelers to the four sides keep the near plane out of walls, and samples along the way out of quays.
  static float room(vec3 o, vec3 d, float L);
  float parked(vec3 o, vec3 d, float L, int skip) const;
  View update(const Snap &s, float dt);
};
inline ModeCam mcam;
