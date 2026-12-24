// Cars, trucks, motorcycles and bicycles share one description, one state and one pool.
// Bodies are soft: a lattice of nodes bends when they hit.
#pragma once

#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"

enum VehKind {
  VK_CAB,
  VK_SEDAN,
  VK_COMPACT,
  VK_SPORT,
  VK_MUSCLE,
  VK_SUV,
  VK_LIMO,
  VK_POLICE,
  VK_VAN,
  VK_TRUCK,
  VK_BUS,
  VK_SPORTBIKE,
  VK_CHOPPER,
  VK_SCOOTER,
  VK_BMX,
  VK_N
};
enum VehClass { VC_CAR, VC_MOTO, VC_BICYCLE };
struct VehSpec {
  const char *name;
  VehClass cls;
  vec3 half;
  float cy;                               // half: length, height, width halves of the body box; cy: height of its middle above the road
  float wheelR, wheelW, axF, axR, track;  // axle positions along x, half track
  float mass, power, vmax, grip, brake, steer, cgY,
      drive;  // kg, kW, m/s, tyre friction, brake g, max steer angle, centre of gravity, share of drive on the front axle
  int seats;
  vec3 seat, door;
  int value;  // seat: driver's hips; door: where a person stands to get in (left side is -z). value in dollars
};
inline const VehSpec VEH[VK_N] = {
    {"Yellow Cab",      VC_CAR, {2.64f, .62f, .97f}, .80f, .33f, .22f, 1.56f, -1.42f, .80f, 1780, 157, 47, 1.00f, .95f, .60f, .52f, 0, 5, {.10f, .62f, -.38f},
     {.25f, 0, -1.55f}, 9000},
    {"Senator",         VC_CAR, {2.64f, .62f, .97f}, .80f, .33f, .22f, 1.56f, -1.42f, .80f, 1650, 150, 52, 1.02f, .95f, .60f, .50f, 0, 5, {.10f, .62f, -.38f},
     {.25f, 0, -1.55f}, 14000},
    {"Pico",           VC_CAR, {1.95f, .66f, .84f}, .80f, .29f, .18f, 1.22f, -1.20f, .72f, 980, 72, 44, .98f, .92f, .66f, .50f, 1, 4, {.05f, .58f, -.33f},
     {.15f, 0, -1.4f}, 6500},
    {"Vesper GT",
     VC_CAR,
     {2.22f, .50f, .95f},
     .64f,
     .33f,
     .27f,
     1.36f,
     -1.24f,
     .81f,
     1420,
     360,
     82,
     1.28f,
     1.20f,
     .62f,
     .40f,
     .1f,
     2,
     {-.10f, .44f, -.37f},
     {.05f, 0, -1.55f},
     92000},
    {"Bandit 427",      VC_CAR, {2.46f, .56f, .97f}, .74f, .34f, .26f, 1.44f, -1.36f, .80f, 1610, 300, 71, 1.06f, .98f, .60f, .46f, 0, 4, {-.15f, .54f, -.38f},
     {.05f, 0, -1.55f}, 38000},
    {"Tamarack XL",
     VC_CAR,
     {2.52f, .82f, 1.02f},
     1.06f,
     .40f,
     .26f,
     1.52f,
     -1.50f,
     .86f,
     2550,
     230,
     49,
     .96f,
     .88f,
     .56f,
     .74f,
     .5f,
     7,
     {.25f, .92f, -.42f},
     {.40f, 0, -1.65f},
     41000},
    {"Regent Limousine", VC_CAR, {4.05f, .62f, .97f}, .80f, .34f, .23f, 2.95f, -2.75f, .80f, 2700, 190, 46, .98f, .85f, .56f, .52f, 0, 8, {1.75f, .62f, -.38f},
     {1.9f, 0, -1.55f},  60000},
    {"Police Interceptor",
     VC_CAR,
     {2.64f, .62f, .97f},
     .80f,
     .33f,
     .22f,
     1.56f,
     -1.42f,
     .80f,
     1850,
     235,
     62,
     1.12f,
     1.08f,
     .62f,
     .48f,
     0,
     5,
     {.10f, .62f, -.38f},
     {.25f, 0, -1.55f},
     22000},
    {"Workhorse",       VC_CAR, {2.72f, .98f, 1.0f}, 1.18f, .36f, .22f, 1.74f, -1.62f, .84f, 2350, 130, 40, .92f, .85f, .58f, .78f, 0, 3, {1.05f, .92f, -.42f},
     {1.2f, 0, -1.65f}, 16000},
    {"Hauler",
     VC_CAR,
     {3.75f, 1.45f, 1.14f},
     1.75f,
     .44f,
     .28f,
     2.30f,
     -2.20f,
     .95f,
     5200,
     165,
     33,
     .86f,
     .78f,
     .54f,
     1.05f,
     0,
     3,
     {1.95f, 1.20f, -.48f},
     {2.1f, 0, -1.85f},
     30000},
    {"City Bus", VC_CAR, {5.65f, 1.42f, 1.27f}, 1.68f,           .48f, .30f, 4.15f, -2.90f, 1.10f, 12500, 210, 27, .84f, .72f, .62f, 1.05f,
     0,          40,     {4.75f, 1.30f, -.62f}, {4.9f, 0, 2.0f}, 90000},
    {"Shuriken 900R",  VC_MOTO, {1.02f, .46f, .33f}, .62f, .31f, .16f, .70f, -.72f, 0, 285, 98, 78, 1.18f, 1.15f, .55f, .55f, 0, 2, {-.12f, .82f, 0},
     {-.1f, 0, -.75f}, 11000},
    {"Night Shift",   VC_MOTO, {1.22f, .50f, .42f}, .62f, .33f, .17f, .95f, -.72f, 0, 390, 62, 54, 1.02f, .90f, .50f, .48f, 0, 2, {-.30f, .70f, 0},
     {-.2f, 0, -.8f}, 17000},
    {"Ciao 125", VC_MOTO,          {.88f, .48f, .32f}, .58f, .23f, .12f, .62f, -.60f, 0, 185, 9, 29, 1.0f, .85f, .60f, .48f, 0,
     2,          {-.22f, .76f, 0}, {-.15f, 0, -.7f},   2400},
    {"BMX", VC_BICYCLE,       {.80f, .40f, .30f}, .52f, .25f, .05f, .48f, -.46f, 0, 92, 1.1f, 13.5f, 1.05f, .85f, .75f, .85f, 0,
     1,     {-.18f, .78f, 0}, {-.1f, 0, -.65f},   300}};

// ---- the soft body: LX x LY x LZ nodes spread over the body box; d is how far each has moved, in the body frame ----
struct Dent {
  vec3 d[LN];
};  // stored in a ring so that replays show the exact shape at any moment
struct DentPool {
  static const int N = 6000;
  std::vector<Dent> d;
  int at = 0;
  long puts = 0;
  void init() { d.resize(N); }
  int put(const vec3 *s);
};
inline DentPool gDents;
inline vec3 latticeRest(const VehSpec &s, int i, int j, int k) {
  return {lerp(-s.half.x, s.half.x, (float)i / (LX - 1)), s.cy + lerp(-s.half.y, s.half.y, (float)j / (LY - 1)),
          lerp(-s.half.z, s.half.z, (float)k / (LZ - 1))};
}
vec3 latticeAt(const VehSpec &s, const vec3 *d, vec3 p);  // displacement at a point of the undeformed body; the vertex shader does the same

// Where a wheel sits. susp is 0 with the wheel hanging, SUSP_REST standing still and 1 at the bump stop; d is the lattice (or null). Physics and drawing both
// use this, so a bent axle looks and steers alike.
inline const float SUSP_REST = .42f;
inline float suspTravel(int kind) {
  static const float t[VK_N] = {.25f, .23f, .20f, .13f, .20f, .29f, .27f, .20f, .27f, .29f, .30f, .13f, .13f, .11f, .06f};
  return t[kind];
}
vec3 wheelHub(int kind, int w, float susp, const vec3 *d);
void wheelBend(int kind, int w, const vec3 *d, float &toe,
               float &camber);  // toe turns the wheel about its upright (positive to the right), camber leans its top towards +z

enum VehPart {
  VP_BUMP_F,
  VP_BUMP_R,
  VP_HOOD,
  VP_TRUNK,
  VP_DOOR_FL,
  VP_DOOR_FR,
  VP_DOOR_RL,
  VP_DOOR_RR,
  VP_GLASS_F,
  VP_GLASS_R,
  VP_GLASS_L,
  VP_GLASS_RT,
  VP_WHEEL_FL,
  VP_WHEEL_FR,
  VP_WHEEL_RL,
  VP_WHEEL_RR,
  VP_LAMP_L,
  VP_LAMP_R,
  VP_N
};  // *_FL: front, left (-z)
enum VehMode { VM_PARKED, VM_RAIL, VM_SIM };  // asleep at the kerb; placed by the traffic system along a lane; full physics
enum VehLight { VL_HEAD = 1, VL_BRAKE = 2, VL_LEFT = 4, VL_RIGHT = 8, VL_REVERSE = 16, VL_SIREN = 32, VL_HORN = 64, VL_FIRE = 128, VL_TAXI = 256 };
struct VehCtl {
  float thr = 0, brk = 0, steer = 0, lean = 0;
  bool hand = false, horn = false, jump = false;
};  // thr -1..1 (negative reverses), steer -1..1 (positive turns right), lean -1..1 forward/back on two wheels
enum DriverKind { DR_NONE = -1, DR_PLAYER = 0, DR_CIVIL = 1, DR_COP = 2, DR_RACER = 3, DR_GANG = 4 };
struct Vehicle {  // PARKED and RAIL cars turn into SIM ones when something hits them, and a driverless SIM car that has come to rest goes back to PARKED
  bool on = false;
  int kind = 0, id = 0;
  VehMode mode = VM_PARKED;
  uint32_t gen = 0;
  vec3 p, v, w;
  quat q;
  VehCtl in;
  vec3 col{.5f, .1f, .1f};  // p: the point on the road under the middle of the body box; q turns body axes (+x nose, +y up, +z right) into the world; v, w:
                            // velocity and spin of the centre of mass, world frame
  float steer = 0, rpm = 900, thr = 0, spin[4] = {}, susp[4] = {SUSP_REST, SUSP_REST, SUSP_REST, SUSP_REST}, slip[4] = {};
  bool contact[4] = {};
  int gear = 1;
  float lean = 0;  // spin: wheel angle in radians; susp: 0 hanging .. 1 bottomed out
  float health = 1, fuel = 1, burn = 0, hitT = 9;
  uint32_t broken = 0, loose = 0;
  int lights = 0;
  bool engine = false, siren = false, wrecked = false, locked = false, stolen = false, mission = false;  // broken: bit per VehPart gone; loose: hanging on
  vec3 d[LN], dv[LN], set[LN];
  bool soft = false;
  int dent = -1;
  long dentAt = 0;
  int driver = -1;
  int lane = -1;
  float laneS = 0, door = 0;
  float idle = 0;  // driver: -1 nobody, 0 the player, else a DriverKind; set: how far each node has bent for good; dent: newest shape in gDents, -1 when
                   // undamaged; door: driver's door, 0 shut .. 1 wide open, below 0 the same on the passenger side; idle: seconds at rest
  float wv[4] = {}, toe[4] = {}, hitV = 0, crushT = 0, shiftT = 0, flipT = 0, fireT = 0, wetT = 0, sndT[3] = {}, exh = 0;
  vec3 mark[4];
  int marking = 0, blame = DR_NONE;
  uint8_t pin[LN] = {};  // wv: wheel spin, rad/s; toe: bent axles; hitV: closing speed of the last hit and hitT the seconds since; fireT: seconds in flames;
                         // pin: nodes something is pressing on this tick; blame: the kind of driver who last hurt it
  float boil = 0,
        stuck = 0;  // boil: seconds of steam left in a burst radiator, below 0 once it is empty; stuck: seconds a horn goes on by itself after a crash
  const VehSpec &s() const { return VEH[kind]; }
  vec3 dir(vec3 a) const { return qrot(q, a); }
  vec3 at(vec3 a) const { return p + qrot(q, a); }
  vec3 fwd() const { return qrot(q, {1, 0, 0}); }
  vec3 up() const { return qrot(q, {0, 1, 0}); }
  vec3 right() const { return qrot(q, {0, 0, 1}); }
  vec3 local(vec3 a) const { return qrot(qconj(q), a - p); }
  float yaw() const;
  float speed() const { return dot(v, fwd()); }
  vec3 cg() const { return at({0, s().cgY, 0}); }
};
inline const int VEH_MAX = 72, PED_HERO = 1000;  // PED_HERO: `who` of an EV_PED_HIT that struck the player; anyone else is an index into Snap::npc

// What the replay needs to redraw a vehicle.
struct VehS {
  vec3 p;
  quat q;
  vec3 col;
  float steer = 0, spinF = 0, spinR = 0, susp[4] = {}, lean = 0, rpm = 0, burn = 0, slide = 0, door = 0,
        ex[10] = {};  // burn: 0 clean .. 1 burnt out (flames show while VL_FIRE is lit); slide: tyres sliding, 0..1
  float thr = 0;
  int8_t gear = 0;
  bool engine = false;  // for the ears: thr -1..1, gear -1 when the car runs on rails and has none
  int16_t kind = -1, dent = -1, pose = 0;
  uint32_t gen = 0, broken = 0, loose = 0;
  int lights = 0;
  int8_t driver = -1;
};
struct DebS {
  vec3 p;
  quat q;
  int16_t mesh = -1, dent = -1;
  vec3 col;
};  // a flying piece: mesh >= 0 is a PropKind, 100 + kind * VP_N + part is a car part. p, q place the mesh as it is modelled: a prop by its foot, a car part in
    // the body frame of its car. dent: the shape a car part was torn off in, for inst()
inline const int DEB_N = 40;
