// The main character's body, made in Blender (art/hero.py, art/hero_paint.py) instead of being put together from tubes like everybody else.
#pragma once

#include "characters/person.h"

// Draws him in the pose s. False if the model is missing or damaged; then drawPerson makes him the old way.
bool drawHero(MB &m, const Skel &s, int lod);  // lod 0 near, else the light version
