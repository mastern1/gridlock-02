// Cars made in Blender (art/*.py) instead of by CarBuild. The files in assets/models are built into the program.
#pragma once

#include "vehicles/car_skin.h"

const unsigned char *modelFile(const char *name, size_t &size);  // the bytes of a file in assets/models, null if there is none
// Puts the model of that name in place of what CarBuild made. What the file does not have stays: seats of the people, engine, the far outline.
// near, light: two levels of detail; wheel: near, light, spinning fast. False if there is no such model or it is damaged.
bool loadCar(const char *name, CarModel &near, CarModel &light, Mesh wheel[3]);
