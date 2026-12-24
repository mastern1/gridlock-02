// What is written on vehicles: plates, taxi and police lettering, ads.
#pragma once

#include <string>

#include "core/math.h"

// ---- printing for vehicles ---------------------------------------------------
// Plates, liveries, badges, dials and cracked glass, painted once into the shared atlas before the meshes are built.
struct CarSigns {
  static const int PLATES = 16;
  inline static vec4 plate[PLATES], cabDoor, cabRoof[2], cabMedal, cabAd[3], copDoor, copRear, copRoof, truck[4], truckRear, van[4], busAd[4], busDest[3],
      busNum, dials, radio, crack, shard, badge[8];
  static std::string serial(Rng &r, const char *f);
  static void paint();
};
// ---- printing for the police: the helicopter, the armoured trucks, the barriers ----
struct LawSigns {
  inline static vec4 side, tail;
  static void paint();
};
