// What a crash does to a car, and one step of every vehicle.
#pragma once

#include <vector>

#include "physics/contacts.h"

struct Crash {
  std::vector<Shell> sh;
  std::vector<int> act;
  Contacts con;
};
inline Crash crash;
