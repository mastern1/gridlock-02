// Bending metal, flying pieces and impulses.
#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

#include "audio/audio.h"
#include "core/math.h"
#include "game/snap.h"
#include "physics/contacts.h"
#include "vehicles/vehicle.h"

// ---- bending -----------------------------------------------------------------
float nodeNoise(uint32_t gen, int n, int ch);  // -1..1, the same for one car every time
inline vec3 clampNode(const Hull &h, int n, vec3 d) {
  return {clampf(d.x, h.lo[n].x, h.hi[n].x), clampf(d.y, h.lo[n].y, h.hi[n].y), clampf(d.z, h.lo[n].z, h.hi[n].z)};
}
// Pushes the skin in by up to depth along m (body frame), at one node or spread around a point. Returns how much the metal took; full is how much of its travel
// is used up.
float dent(Vehicle &c, int node, vec3 at, vec3 m, float depth, float &full);
// One tick of the lattice: springs to its bent shape, links that carry the blow through the body, yield. kick: the body's own change of speed (body frame),
// which the loose metal resists.
void bendStep(Vehicle &c, vec3 kick, float dt);

// ---- noises, wreckage and broken parts ---------------------------------------
inline void noiseAt(int sfx, vec3 p, float vol, float pitch = 1) { snd.at(sfx, p, std::min(vol, 1.2f), pitch); }

// Where a part of a car is, body frame: middle and half size. Used when it comes off.
void partBox(int kind, int part, vec3 &c, vec3 &h);
bool hasPart(int kind, int part);

// Loose pieces on the road: torn-off car parts and knocked-down street furniture.
struct Debris {
  struct Bit {
    bool on = false, still = false;
    int mesh = -1, dent = -1;
    long dentAt = 0;
    vec3 col, c, v, w, h, off;
    quat q;
    float m = 10, t = 0, rest = 0;
  };
  Bit b[DEB_N];
  Rng r{606};  // c: middle, h: half size, off: from the mesh's origin to its middle
  void add(int mesh, vec3 origin, quat q, vec3 off, vec3 h, float m, vec3 v, vec3 w, vec3 col, int dent);
  void prop(int id, vec3 v, vec3 hitAt);  // a fixture leaves the ground at speed v, struck at hitAt
  void step(float dt);
  // A moving car kicks what lies in its way.
  void kick(const Shell &s);
  void write(Snap &s) const;
};
inline Debris debris;
// Takes a part off a vehicle: metal flies away as debris, glass and lamps burst. kick: extra speed, world frame.
void tearOff(Vehicle &c, int part, vec3 kick);

// ---- impulses ----------------------------------------------------------------
// Solves all contacts of a tick together. Soft ones are held to the force the metal yields at, and bend it by their depth.
void resolve(std::vector<Hit> &hits, float dt);

// Speed at which each kind of street furniture gives way to a 1700 kg car; a lighter thing needs more.
bool gives(int kind, float v, float m, float *lim = nullptr);
// A fixture is hit at `at` with closing speed v by something moving at vc, n pointing back at it: it flies off, with its noise, water and glass.
void topple(int pi, vec3 at, vec3 n, float v, vec3 vc, int by);
// Feet, boards and bicycle wheels kick traffic cones over.
void kickCones(vec3 p, vec3 v, int by);
