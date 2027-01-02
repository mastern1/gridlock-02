// What the city is made of besides pictures: solids, grindable edges, things that can be knocked over, shops.
#pragma once

#include <cmath>
#include <vector>

#include "core/math.h"

enum Surf { SF_ASPHALT, SF_CONCRETE, SF_WOOD, SF_METAL, SF_BRICK, SF_GRASS, SF_DIRT, SF_WATER };
enum SolidType { SOL_BOX, SOL_WEDGE, SOL_QUARTER, SOL_CYL, SOL_POLY };
struct Solid {
  SolidType t;
  float cx, cz, hx, hz, cs, sn, y0, ya, yb, R;
  int surf;
  bool thin, rungs = false;  // rungs: a ladder, which is climbed however high it is
  int prop = -1, np = 0;
  vec2 pt[6];  // wedge/quarter rise along local +x from ya to yb. poly: convex outline pt[0..np) around (cx, cz), wound so the inside is on the left of each
               // edge in (x, z). prop: index into World::prop, or -1
  float edge(float u, float v,
             vec2 *n = nullptr) const;  // poly only: signed distance to the outline, negative inside, and the outward normal of the nearest side
  bool local(float x, float z, float &u, float &v, float pad = 0) const;
  float top(float u, float *slope = nullptr) const;
  vec2 reach() const {
    return t == SOL_CYL ? vec2{hx, hx} : t == SOL_POLY ? vec2{hx, hz} : vec2{fabsf(cs) * hx + fabsf(sn) * hz, fabsf(sn) * hx + fabsf(cs) * hz};
  }  // half extents on the map
  // Pushes a circle at (x, z) out of the footprint. Returns false when it does not touch.
  bool push(float x, float z, float r, vec2 &w) const;
  // Entry distance of a ray, or best when it misses.
  float hit(vec3 o, vec3 d, float best) const;
};
struct Rail {
  std::vector<vec3> p;
  std::vector<float> d;
  bool closed = false;
  int surf = SF_METAL;
  const char *name = nullptr;
  float total = 0;
  int side = 0;
  float in = .3f;  // side: which side (+1 right of p0->p1) has a top surface; in: how far onto it the edge still catches a board
  void finish();
  vec3 at(float s, vec3 *dir = nullptr) const;
};
struct Ground {
  float y;
  vec3 n;
  int surf;
  int id;
};  // id: solid index, or -1 for the land itself
struct Emitter {
  int kind;
  vec3 p;
};  // 0 hydrant, 1 fountain, 2 steam, 3 food cart smoke, 4 plain fountain plume, 5 lantern, 6 street lamp bulb
struct Shop {
  const char *name, *sub;
  unsigned bg, fg, trim;
  const char *font;
  int awning;
  const char *neon;
  unsigned neonCol;
};

// Street furniture that repeats is drawn as instances and can be knocked flying. The prototypes are built at the origin, facing +x, once at start-up.
enum PropKind {
  PR_LAMP,
  PR_SIGNAL,
  PR_HYDRANT,
  PR_MAILBOX,
  PR_NEWSBOX,
  PR_TRASH,
  PR_PHONE,
  PR_METER,
  PR_CONE,
  PR_SAWHORSE,
  PR_BENCH,
  PR_TREE_A,
  PR_TREE_B,
  PR_TREE_C,
  PR_SHELTER,
  PR_DUMPSTER,
  PR_JERSEY,
  PR_BIKERACK,
  PR_HOTDOG,
  PR_AFRAME,
  PR_GARBAGE,
  PR_SIGNPOST,
  PR_SIGNAL_B,
  PR_SIGPOLE,
  PR_NEWS2,
  PR_NEWS3,
  PR_NEWS4,
  PR_SHED,
  PR_NEWSSTAND,
  PR_CART,
  PR_PLANTER,
  PR_TOLLARM,
  PR_COUNT
};
struct Prop {
  int kind;
  vec3 p;
  float yaw;
  bool broken = false;
  float brokenAt = 0;
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0;
};
struct PropDef {
  const char *name;
  float mass, r, h;
  bool solid;
};  // mass in kg; 0 = will not move. r, h: rough radius and height
inline const PropDef PROPS[PR_COUNT] = {{"LAMP POST", 90, .12f, 7.2f, true}, {"SIGNAL", 120, .14f, 5, true},     {"HYDRANT", 80, .2f, .8f, true},
                                        {"MAILBOX", 70, .3f, 1.3f, true},    {"NEWS BOX", 28, .28f, 1.1f, true}, {"TRASH CAN", 18, .33f, .95f, true},
                                        {"PAY PHONE", 60, .4f, 2.1f, true},  {"METER", 14, .08f, 1.4f, true},    {"CONE", 3, .18f, .7f, true},
                                        {"BARRICADE", 12, .6f, 1.1f, true},  {"BENCH", 55, .9f, .9f, true},      {"TREE", 0, .2f, 7, true},
                                        {"TREE", 0, .2f, 7, true},           {"TREE", 0, .2f, 7, true},          {"BUS SHELTER", 0, 1.8f, 2.6f, true},
                                        {"DUMPSTER", 400, 1.2f, 1.4f, true}, {"BARRIER", 0, 2, .85f, true},      {"BIKE RACK", 40, 1, .9f, true},
                                        {"FOOD CART", 180, 1, 2.2f, true},   {"SIGN BOARD", 9, .4f, 1, true},    {"GARBAGE", 20, .6f, .6f, false},
                                        {"SIGN POST", 16, .06f, 2.6f, true}, {"SIGNAL", 120, .14f, 5, true},     {"SIGNAL", 70, .1f, 3.6f, true},
                                        {"NEWS BOX", 28, .28f, 1.1f, true},  {"NEWS BOX", 28, .28f, 1.1f, true}, {"NEWS BOX", 28, .28f, 1.1f, true},
                                        {"SCAFFOLD", 160, 1.6f, 3.5f, true}, {"NEWSSTAND", 0, 2, 2.6f, true},    {"FOOD CART", 260, 1.2f, 2.3f, true},
                                        {"PLANTER", 90, .5f, 1.1f, true},    {"TOLL ARM", 9, 1.6f, 1.2f, true}};
