// Things to find and places to go: beacons, shops, tapes, jumps.
//
// Pick-ups, lost tapes, stunt jumps, the spray shops, the surplus stall and the safehouse, and the light that marks a spot in the street.
#pragma once

#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

#include "core/math.h"
#include "game/snap.h"
#include "map/map.h"
#include "render/environment.h"
#include "render/gpu.h"
#include "render/mesh.h"
#include "vehicles/vehicle.h"
#include "world/world.h"
#include "world/world_types.h"

struct Keys {
  bool act = false, retry = false, ok = false;
};  // E, T and Return, pressed since the last tick
inline Keys gKeys;
inline float len2(vec3 a) { return dot(a, a); }
inline bool near2(vec3 a, vec3 b, float r, float h = 3) { return len2(flat(a - b)) < r * r && fabsf(a.y - b.y) < h; }
inline vec3 onLand(vec3 p) {
  p.y = W.ground(p.x, p.z, p.y + .02f).y;
  return p;
}  // p.y comes in as the highest ground to stand on

// ---- a column of light over a ring on the ground, and an arrow that can be seen from far away ----
struct Beacon {
  vec3 p;
  float r;
  vec3 col;
  bool arrow;
};
struct Beacons {
  static constexpr float TAG = 777;
  std::vector<Beacon> list;
  void add(vec3 p, float r, unsigned col, bool arrow = true) { list.push_back({p, r, rgb(col), arrow}); }  // emptied before every tick
  // The light itself is additive, so it goes through the particles: put in for one frame, taken out at the start of the next.
  void clear() const;
  void draw(MB &b, const View &v, float t) const;
};
inline Beacons beacons;
void paintPlaces();

// ---- what lies about ----
enum PickKind { PU_TAPE, PU_FOOD, PU_ARMOR, PU_BAT, PU_PISTOL, PU_SMG, PU_BRIBE, PU_CASH, PU_N };
struct Pick {
  int kind;
  vec3 p;
  long price;
};  // price 0: free, comes back after a while. p.y: highest ground
// ---- where everything is ----
// y is always the highest ground a thing may stand on: it is put down on whatever lies below that.
inline const Pick PICKS[] = {
    {PU_FOOD, {30, 1, 40}, 0},
    {PU_ARMOR, {-291, 1, -62}, 0},
    {PU_BRIBE, {-43.4f, 1, 272.4f}, 0},
    {PU_BAT, {-62, 1, 7.6f}, 0},
    {PU_BRIBE, {-172, 1, 126}, 0},
    {PU_PISTOL, {-600, 10, -262}, 0},
    {PU_BRIBE, {-650, 10, -284}, 0},
    {PU_ARMOR, {-1212, 3, 580}, 0},
    {PU_SMG, {-1262, 3, 690}, 0},
    {PU_FOOD, {-1392, 41, -556}, 0},
    {PU_BRIBE, {-1700, 41, -800}, 0},
    {PU_BRIBE, {-1690, 41, 82}, 0},
    {PU_BAT, {-1588, 41, -330}, 0},
    {PU_ARMOR, {-1222, 3, -878}, 0},
    {PU_BRIBE, {-1293, 3, -1006}, 0},
    {PU_FOOD, {532, 1, -1040}, 0},
    {PU_PISTOL, {500, 2, -985}, 0},
    {PU_BRIBE, {556, 3, -1180}, 0},
    {PU_ARMOR, {319, 1, 655}, 0},
    {PU_BRIBE, {6, 1, 116}, 0},
    {PU_BRIBE, {-20, 1, -178}, 0},
    {PU_BRIBE, {978, 1, 392}, 0},
    {PU_BRIBE, {1861, 1, 30}, 0},
    {PU_FOOD, {1868, 1, 380}, 0},
    {PU_SMG, {1900, 1, -1000}, 0},
    {PU_BRIBE, {-870, 43, -748.6f}, 0},
    {PU_BRIBE, {440, 1, 200}, 0},
    // on the tables of the surplus stalls
    {PU_SMG, {-78.6f, 1, 40.4f}, 1500},
    {PU_BAT, {-78.6f, 1, 41.2f}, 40},
    {PU_PISTOL, {-78.6f, 1, 42}, 220},
    {PU_ARMOR, {-78.6f, 1, 42.8f}, 250},
};
inline const int PICK_N = sizeof PICKS / sizeof *PICKS;

struct Booth {
  const char *name;
  vec3 p;
  float yaw;
};  // yaw: the way its front looks
inline const Booth SPRAY[] = {{"NO QUESTIONS AUTO PAINT", {-298.6f, CURB, -52}, 0},
                              {"NO QUESTIONS, SOUTH", {312, CURB, 649.5f}, PI / 2},
                              {"NO QUESTIONS, NEW JERSEY", {-1724.4f, NJ_Y, 177}, 0}};
inline const Booth SAFE{"HOME", {54.6f, 1, -11.2f}, PI / 2}, WANTED{"ADOPTION LIST", {-1221, NJ_LOW, 604}, 0}, MOTORS{"MURRAY'S MOTORS", {-77, 1, 31.5f}, PI};

// Sixty tapes of the skate video Mina shot all summer.
inline const vec3 TAPES[] = {
    {-17, 1, 25},
    {60, 1, 7},
    {-39, 3, 40},
    {42, 1.6f, 25},
    {6, 1, 90},
    {-291, 1, -42},
    {-172, 1, 120},
    {-20, 1, -170},
    {-517.3f, 1, 22.5f},
    {-600, 9.6f, -262},
    {-650, 15.6f, 50},
    {-692, 1, 14},
    {-531.8f, 1, -899.2f},
    {-544.7f, 1, -130.2f},
    {-599.7f, 1, 633.6f},
    {-552.7f, 1, 828.6f},
    {-596.6f, 1, 1037.6f},
    {-349, 7, 960.9f},
    {-225.5f, 9.2f, -751},
    {-224.6f, 1, 720},
    {-162.7f, 1, 947.7f},
    {-231, 1, -1054.7f},
    {20.3f, 1, -487.5f},
    {-44.5f, 1, -643.1f},
    {47.8f, 1, 264.4f},
    {200, 14, 500},
    {184, 13, 430},
    {211.5f, 4, 1028.1f},
    {126.7f, 1, -335.2f},
    {176.8f, 1, 568},
    {401, 1, 141},
    {355.8f, 1, -857.5f},
    {398.8f, 5.8f, -988.9f},
    {524, 6.2f, -1169.9f},
    {578, 1.5f, -962},
    {685.5f, 0.8f, -1019.6f},
    {550.4f, 1, 41.7f},
    {573.2f, 1, 338.7f},
    {528.3f, 1, 824},
    {719.4f, 2.7f, -193.2f},
    {764, 3.1f, 420.9f},
    {702.8f, 1, -491.9f},
    {821, 2, -265.2f},
    {980.3f, 3.8f, 792.8f},
    {1021.5f, 1.2f, -650.9f},
    {1055.6f, 1, 129.2f},
    {1132.5f, 1, -955.1f},
    {1160, 7, 300},
    {1303.4f, 4.8f, 276.4f},
    {1391, 1.7f, -492.7f},
    {1431.7f, 1.6f, 491.7f},
    {1583.2f, 1, -427.8f},
    {1836.3f, 3.8f, -1027.2f},
    {1903.1f, 1, -295},
    {1883.7f, 1, 759.7f},
    {-1802.3f, 52.3f, -611},
    {-1697.8f, 26.6f, 550.4f},
    {-1583, 41, -345},
    {-1215.3f, 0, -396.3f},
    {-1277.4f, 3.6f, 106.2f},
};
inline const int TAPE_N = sizeof TAPES / sizeof *TAPES;

// Unique jumps: take-off within r of p while heading along yaw; d: metres to fly. wet: coming down in the river counts.
struct Jump {
  const char *name;
  vec3 p;
  float r, yaw, d;
  bool wet;
};
inline const Jump JUMPS[] = {
    {"34TH ST GAP", {-352, 9, 961}, 14, PI, 40, false},
    {"ROOF TO ROOF", {184, 14, 466}, 12, -PI / 2, 20, false},
    {"THE MAIL RUN", {241, 5, 1027.5f}, 14, 0, 14, false},
    {"UNFINISHED BUSINESS", {1153.4f, 10, 369}, 10, 1.905f, 14, false},
    {"TERRACE LEAP", {546, 6, -1174}, 13, -PI / 2, 15, false},
    {"WHALE ROCK", {513, 4, -958}, 9, 0, 12, false},
    {"CATAPULT", {-698, 20, 45}, 16, PI, 40, true},
    {"TERMINAL SPEED", {-690, 13, -273}, 10, PI, 22, true},
    {"DEAD END FLYOVER", {-1806, 54, -622}, 10, -PI / 2, 30, false},
    {"DUER DILIGENCE", {-1384, 44, -440}, 14, 0, 45, true},
    {"EXPORT QUALITY", {-1182, 5, 700}, 8, PI / 2, 14, true},
    {"END OF THE ROAD", {-1271, 5, -984}, 8, 0, 14, true},
    {"LOOKOUT BELOW", {-1378, 43, -548}, 8, 0, 40, true},
    {"FORTY-SECOND AND OUT", {1913, 3, 380}, 9, 0, 14, true},
    {"SHORT PIER, LONG DRIVE", {-700, 3, 8}, 8, PI, 14, true},
    {"QUARRY LEAP", {-1738, 43, 447}, 8, PI / 2, 40, false},
    {"DUCK, DUCK, DEX", {612, 4, -1020}, 8, 0, 14, true},
    {"PICNIC TABLE", {-47, 1, .8f}, 3, 0, 4.5f, false},
    {"HEIGHTS FUNBOX", {-1510.5f, 42, 170.5f}, 3, 0, 5, false},
    {"EIGHT CARS, ONE DEX", {-1258, 5, 590}, 8, 0, 19, false},
};
inline const int JUMP_N = sizeof JUMPS / sizeof *JUMPS;

struct Places {
  GpuMesh mesh[PU_N], booth, door, stall, board, easel, ramp;
  float back[PICK_N] = {};
  bool tape[TAPE_N] = {};
  int tapes = 0;
  bool jump[JUMP_N] = {};
  int jumps = 0;
  float clock = 0;
  struct Coin {
    vec3 p, v;
    long amt;
    float t;
  };
  std::vector<Coin> coins;
  Rng r{1977};
  // the spray shop at work, and the dip to black that hides what must not be seen
  int spray = -1;
  float sprayT = 0;
  uint32_t sprayed = 0;
  bool freebie = false;
  float dipT = -1;
  std::function<void()> dipDo;
  long spent = 0, earned = 0;
  int hues = 0;
  // the jump he is in the middle of
  int fly = -1;
  float airT = 0, landT = -1;
  vec3 from, camAt;
  bool camOn = false;
  float flyD = 0, flyTop = 0;
  long fly0 = 0;
  bool wasUp = false;
  int flyVeh = -1;
  // breaking things for money
  float rageT = 0;
  int rage = 0;
  long rageSum = 0;

  static void solid(vec3 c, vec3 h, float yaw, bool ramp = false);

  void init();
  void makePicks();
  // Sheets of plywood on scaffold tubes; the skirt goes on into the ground, which is not level everywhere.
  void makeRamp();
  void makeBooth();
  void makeStall();

  // ---- money, and what it says about it ----
  void pay(long d, const char *why = nullptr);
  bool spend(long d);
  void dip(std::function<void()> f);
  float dark() const { return dipT < 0 ? 0 : dipT < .5f ? smooth(0, .4f, dipT) : 1 - smooth(.55f, 1.05f, dipT); }
  bool busy() const { return spray >= 0 || (dipT >= 0 && dipT < .6f); }  // nobody drives just now

  static void mend(Vehicle &c);
  void sprayStep(float dt);
  float shutter() const { return spray < 0 ? 0 : smooth(0, .7f, sprayT) - smooth(2.6f, 3.1f, sprayT); }

  // ---- everything that is walked into ----
  void take(int kind);
  static const char *label(int kind);
  bool full(int kind) const { return kind == PU_FOOD ? hero.hp > .99f : kind == PU_ARMOR ? hero.armor > .99f : kind == PU_BRIBE ? hero.heat <= 0 : false; }
  void step(float dt);
  // Parking meters and pay phones are full of quarters. Breaking a lot in a short time is an art form.
  void breakage(float dt);
  // ---- the unique jumps ----
  static bool airborne();
  void flying(float dt);
  void land();

  // ---- the picture ----
  void draw(MB &b, const Snap &s, const View &v);
  // The television camera beside a unique jump.
  void film(View &v) const;
  static vec3 game_at() { return hero.p + vec3{0, .8f, 0}; }
};
inline Places places;
