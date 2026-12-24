// People in seats and saddles, helmets, and drawing all vehicles.
#pragma once

#include <vector>

#include "characters/person.h"
#include "core/math.h"
#include "game/snap.h"
#include "render/environment.h"
#include "render/gpu.h"
#include "render/mesh.h"
#include "render/renderer.h"
#include "vehicles/garage.h"
#include "vehicles/vehicle.h"

// Joints of someone riding o. effort 0..1 leans the rider into it: pedalling hard, tucking down.
Skel bikeSkel(const VehS &o, const Look &L, float effort);
// Joints of whoever drives or rides o; passengerSkel for anyone else on board.
inline Skel riderSkel(const VehS &o, const Look &L, float effort) { return VEH[o.kind].cls == VC_CAR ? driverSkel(o) : bikeSkel(o, L, effort); }

// ---- helmets, and the riders of traffic --------------------------------------
struct HelmetArt {
  GpuMesh shell[2];
  void init();
};
inline HelmetArt helmetArt;
inline void drawHelmet(const Skel &s, vec3 col, bool far) {
  vec3 up = norm(s.j[J_HEAD] - s.j[J_NECK]), f = norm(s.j[J_LOOK] - s.j[J_HEAD]);
  R.inst(&helmetArt.shell[far], mTrans(s.j[J_HEAD] + up * .010f) * mQuat(qbasis(norm(projPlane(f, up) + up * .02f), up)), {col.x, col.y, col.z, 1});
}
// Who is at the controls of a vehicle: the same person for as long as it exists.
Look driverLook(const VehS &o);
// Draws everybody on two wheels except the player. b is the frame's dynamic mesh.
void drawRiders(MB &b, const Snap &s, const View &v);

const std::vector<VehS> &farTraffic(const Snap &s,
                                    const View &v);  // vehicles that are not in the pool: distant traffic and parked cars, from the traffic module
