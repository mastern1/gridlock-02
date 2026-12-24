// Tyres, engine and gearbox.
#pragma once

#include "physics/contacts.h"

// Suspension, tyres, engine and steering of a car for one tick: changes its velocity and spin.
void driveCar(Shell &b, float dt);
