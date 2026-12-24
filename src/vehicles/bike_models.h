// BikeArt: the sport bike, the chopper, the scooter and the BMX.
#pragma once

#include "render/environment.h"
#include "vehicles/bike_art.h"
#include "vehicles/vehicle.h"

inline void drawBike(const VehS &o, const View &v, float dist) { bikeArt.draw(o, v, dist); }
