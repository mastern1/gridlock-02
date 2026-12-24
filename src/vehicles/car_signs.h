// What is written on vehicles: plates, taxi and police lettering, ads.
#pragma once

#include <string>

#include "core/math.h"

struct Atlas;

// ---- printing for vehicles ---------------------------------------------------
// Plates, liveries, badges, dials and cracked glass, painted once into the shared atlas before the meshes are built.
struct CarSigns {
  static const int PLATES = 16;
  inline static vec4 plate[PLATES], cabDoor, cabRoof[2], cabMedal, cabAd[3], copDoor, copRear, copRoof, truck[4], truckRear, van[4], busAd[4], busDest[3],
      busNum, dials, radio, crack, shard, badge[8];
  static std::string serial(Rng &r, const char *f);
  static void paint();
  // Its parts, in the order their pictures go onto the sheet. r: the dice that all of them share.
  static void paintTrucks(Atlas &A, Rng &r);
  static void paintBusAds(Atlas &A);
  static void paintVans(Atlas &A);
  static void paintPlates(Atlas &A, Rng &r);
  static void paintGlass(Atlas &A, Rng &r);  // cracked and broken windows
  static void paintDashboard(Atlas &A);      // dials, radio
  static void paintTaxi(Atlas &A);
  static void paintPolice(Atlas &A);
  static void paintLabels(Atlas &A);  // where the bus goes, the back of a truck, makers' badges
};
// ---- printing for the police: the helicopter, the armoured trucks, the barriers ----
struct LawSigns {
  inline static vec4 side, tail;
  static void paint();
};
