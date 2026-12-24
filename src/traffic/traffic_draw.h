// Traffic: what is drawn of it, and the signals.
#pragma once

#include <vector>

#include "game/snap.h"
#include "render/environment.h"
#include "vehicles/vehicle.h"

const std::vector<VehS> &farTraffic(const Snap &s, const View &v);  // vehicles that are not in the pool: distant traffic and parked cars
