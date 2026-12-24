// The jobs: who gives them, where, for how much; and what their scripts are written with.
//
// Twelve jobs that lead into one another, and the machinery they share: the cast, talking scenes, mission cars, computer rivals and races.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "characters/person.h"
#include "core/math.h"
#include "game/snap.h"
#include "missions/cast.h"
#include "places/places.h"
#include "render/environment.h"
#include "render/mesh.h"
#include "ui/dash.h"
#include "vehicles/garage.h"
#include "vehicles/vehicle.h"

// ---- the jobs: who gives them, where he stands, what must be done before ----
inline const Def DEF[] = {
    {"BLOCK PARTY", C_MINA, {-38, 1, 8.4f}, -PI / 2, {-1, -1, -1}, 100, true, nullptr},
    {"MURRAY'S BIG YELLOW HEART",
     C_MURRAY,
     {-77.2f, 1, 20},
     PI,
     {0, -1, -1},
     400,
     false,
     "Dex, a cabbie named Murray is crying on Tenth Avenue. It is scaring the pigeons. Go see what he wants."},
    {"TENDER LOVING CHROME",
     C_LORRAINE,
     {-78.1f, 1, -27.7f},
     0,
     {1, -1, -1},
     2500,
     true,
     "This is a friend of Murray's. Do not talk. There is a pay phone on Tenth by 48th Street. Be next to it, hon."},
    {"ZOOM ZOOM",
     C_MO,
     {253.5f, 1, 200},
     0,
     {1, -1, -1},
     700,
     false,
     "Yo, Dex? Mo, Zoom Zoom Couriers. Six guys called in sick, and I have four guys. Eighth Avenue and 44th. Bring legs."},
    {"NO PARKING ANY TIME",
     C_MO,
     {429.5f, 1, 126},
     0,
     {3, -1, -1},
     2000,
     false,
     "It's Mo. The Boot Boys clamped my bikes. My BICYCLES, Dex. Meet me in Times Square. We settle this on the road."},
    {"THUNDER AVENUE 3",
     C_VIC,
     {-280.5f, 1, 953.4f},
     0,
     {2, -1, -1},
     3000,
     false,
     "Dex? Vic Lazlo. Director. I saw you drive and I wept. 34th and Eleventh. Bring insurance, or do not mention insurance."},
    {"BUMPER CROP",
     C_LORRAINE,
     {-1646, 41, 161},
     PI,
     {2, -1, -1},
     4000,
     false,
     "Lorraine again, hon. That parking man, Lott, moved in next to my mother in Palisade Heights. Come see. I borrowed a bus."},
    {"THE WEDNESDAY BRIDGE CLUB",
     C_BEA,
     {98.6f, 1, -560},
     PI,
     {6, -1, -1},
     5000,
     false,
     "Hello dear, is this the driver? Three ladies need a lift to the bank and, a little later, very quickly, from it. Ninth and 54th."},
    {"NINE TONS OF QUARTERS",
     C_MURRAY,
     {-77.2f, 1, 20},
     PI,
     {4, 7, -1},
     8000,
     false,
     "Kid, it's Murray. Every quarter from every meter in Manhattan is driving around in ONE van. I need you to sit down before I say the rest."},
    {"CROSSTOWN",
     C_CHIP,
     {1800, 1, -771.6f},
     PI / 2,
     {4, -1, -1},
     5000,
     false,
     "This is Chip. Of the Boot Boys. Rematch. Real cars, First Avenue to the river. Loser writes the other guy's tickets."},
    {"WATER LANDING",
     C_VIC,
     {-480, 1, 21.6f},
     -PI / 2,
     {5, -1, -1},
     6000,
     false,
     "Vic here. The studio wants a bigger ending. I have a sports car, an aircraft carrier, and a permit for a picnic. Pier 86."},
    {"THE LOT",
     C_MINA,
     {-38, 1, 8.4f},
     -PI / 2,
     {8, 9, 10},
     25000,
     false,
     "Dex, it's Mina. Lott has papers. Bulldozers on Monday: our block is a nine-floor garage. Everyone is here. Come home."},
};
inline const int DEF_N = sizeof DEF / sizeof *DEF;
// Places the jobs use.
inline const vec3 AT_POUND{-184, 1, 121}, AT_MURRAY{-82.6f, 1, 26}, AT_GT{301, 1, -299.3f}, AT_COINS{-174.5f, 1, 124}, AT_OFFICE{1131, 1, -90},
    AT_BINGO{-101.5f, 1, -300}, AT_LIMO{136, 1, 117}, AT_BUS{-1651, 41, 172}, DECK_END{-698, 19, 46}, AT_TURN{-1560, 41, -440}, AT_CLIFF{-1384, 44, -440},
    AT_RIVER{-1250, 3, -440};
inline const vec3 DROPS[] = {{626.5f, 1, 40}, {781.5f, 1, -114}, {978.4f, 1, -118}, {1157, 1, -566}, {870, 1, -771}};
inline const float DROP_T[] = {145, 110, 85, 150, 135};
// What Murray sells, one thing at a time. It waits at the barricade outside home, and there is another one whenever he comes back without it.
inline const struct Ware {
  int kind;
  long price;
  unsigned col;
  const char *line;
} STOCK[] = {
    {VK_SPORTBIKE, 3000, 0x1c5ad8, "Never raced. It says so on the trophy. It's outside your place."},
    {VK_MUSCLE, 7000, 0xe8641a, "It gets nine miles to the gallon. Downhill. It's outside your place."},
    {VK_SPORT, 14000, 0x17181c, "Black, quiet, and the radio only plays the police. It's outside your place."},
    {VK_BUS, 40000, 0xf5b52a, "A bus. You bought a BUS. Kid, I have never been so proud. It's outside your place."},
};
inline const int STOCK_N = sizeof STOCK / sizeof *STOCK;
inline const vec3 FLEET[] = {{-1676, 41, 128}, {-1692, 41, 128}, {-1708, 41, 128}, {-1676, 41, 157}, {-1692, 41, 157}, {-1716, 41, 143}};
inline const std::vector<vec3> RUN_BIKES = {{440, 1, 166},    {440, 1, 330},     {352, 1, 375},     {0, 1, 375},       {-350, 1, 375},
                                            {-434, 1, 260},   {-434, 1, -38},    {-434, 1, -330},   {-499, 22, -600},  {-640, 36, -766},
                                            {-960, 44, -766}, {-1290, 43, -766}, {-1385, 41, -766}, {-1425, 41, -690}, {-1425, 41, -590}};
inline const std::vector<vec3> RUN_CARS = {{1804, 1, -763}, {1584, 1, -765}, {1232, 1, -765}, {880, 1, -765}, {792, 1, -646}, {792, 1, -266}, {792, 1, 38},
                                           {792, 1, 330},   {704, 1, 375},   {352, 1, 375},   {0, 1, 375},    {-350, 1, 375}, {-434, 1, 260}, {-434, 1, 86}};

struct Missions {
  enum { TAXI = 20, VIGIL, STREET, CROSS, TRICKS };
  int cur = -1, st = 0;
  float t = 0, total = 0;
  bool fresh = false, enter = false;
  uint32_t done = 0;
  int failed = -1;
  float failT = 0, restT = 0;
  bool story = false;
  int calls = 0;
  struct Slot {
    int i = -1;
    uint32_t gen = 0;
  };
  Slot car[12];
  CastMember act[8];
  Race race;
  Driver drv[8];
  float num[8] = {}, nurseHp = 0, tipT = 0, stuckT = 0;
  int nurseV = -1, pull = -1;
  std::vector<int> goons;
  vec3 mark[4];
  int cnt = 0;
  Rng r{2002};
  // a talking scene: the player stands still, the camera cuts between the speakers
  struct Beat {
    int who;
    const char *text;
  };
  std::vector<Beat> scene;
  size_t beat = 0;
  float beatT = 0, beatD = 0;
  int with = 0;
  std::function<void()> after;
  bool own = false, rerun = false, face = false;  // rerun: a second try, which skips the opening scene. face: the camera is about to turn to the next goal
  struct Call {
    float t;
    int who;
    const char *text;
  };
  std::vector<Call> call;
  float ring = 0;
  Look dex;

  void init() { places.init(); }
  // ---- what the scripts are written with ----
  void next(int s = -1);
  void say(int who, const char *s) { gDash.talk(CAST_NAME[who], s); }
  void phone(int who, const char *s, float in = 0) { call.push_back({in, who, s}); }
  void task(const std::string &s) { gDash.task = s; }
  void goal(vec3 p, const std::string &s, float R = 3, bool light = true);
  static void hint_(const std::string &s, float d = 5) { gDash.hint(s, d); }
  vec3 mine_right() const { return hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].right() : vec3{0, 0, 1}; }
  void noGoal(const std::string &s);
  bool at(vec3 p, float R) const { return near2(p, hero.p, R, 5); }
  bool driving(int kind) const { return hero.riding() && hero.veh >= 0 && cars.v[hero.veh].kind == kind; }
  Vehicle *mine() const { return hero.riding() && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr; }
  Vehicle *veh(int k) const;
  bool lost(int k) const { return car[k].i >= 0 && !veh(k); }
  bool aboard(int k) const { return hero.riding() && hero.veh >= 0 && veh(k) && hero.veh == car[k].i; }
  // Puts a mission car in its place as soon as the streets there are loaded. Null until then.
  Vehicle *need(int k, int kind, vec3 p, float yaw, vec3 col = {-1, 0, 0});
  // A car that has to last: it keeps its wheels, and only share f of any damage counts. `last` remembers its health.
  static void tough(Vehicle *c, float f, float &last);
  // The same for whatever the player drives on a job, so that one bad corner does not cost him the evening.
  void nurse(float f);
  bool dead(int k) const { return car[k].i >= 0 && (!veh(k) || veh(k)->wrecked || veh(k)->health < .1f); }
  static vec3 nearSpray();
  // How hard the player ran into mission car k in this tick, m/s. Ramming hurts these more than it hurts the rest of the city.
  float rammed(int k) const;
  void show(int k, unsigned col, int icon, const char *name = nullptr) {
    if (Vehicle *c = veh(k)) gDash.blip(c->p, col, icon, true, name);
  }
  // Mission car k is where he should be: points him back to it when he is not aboard.
  bool atWheel(int k, const char *what);
  void talk(int slot, std::vector<Beat> b, std::function<void()> then = nullptr);
  bool talking() const { return !scene.empty(); }
  // Sees the keys before the player does. True while his hands are tied.
  bool keys(const Input &in);
  bool reach(int i) const;  // beside car i, and it can be got into

  // The last good moment of a long job: T goes back to it, in the same car.
  struct Save {
    int m = -1, st = 0, kind = 0, cnt = 0;
    vec3 p, col;
    float yaw = 0, heat = 0, health = 1, num[8] = {};
    int slot = 0;
  } save;
  void keep(int slot = 0);
  void resume();
  void begin(int m, bool place, bool again = false);
  int goon(vec3 p, float yaw, float hp = .35f);  // one of Lott's Boot Boys, on guard until roused
  void clean();
  // It is done: the credits roll beside whatever he does next (Front::credits), the limousine comes home, and from now on the block pays rent.
  void finale();
  void park(int kind, unsigned col);  // his from now on, and outside home
  void fetch(size_t i);
  void pass(const char *last = nullptr);
  void fail(const std::string &why);
  bool open(int m) const;

  // ---- races ----
  // Gates of a street race are pulled onto the lane that leads the right way.
  void raceStart(std::vector<vec3> gates, int laps, float R, bool lanes = true);
  void raceFoe(int slot, float top);
  // Off his wheels for too long, or they lie in the river: back to the last gate with another set of the same.
  void regate();
  // 0 on the way, 1 finished; race.place tells how. Rivals wait for a player who falls behind and hurry after one who leads.
  int raceStep(float dt, const char *what);

  // ---- what is on offer while nothing is running ----
  CastMember host[DEF_N];
  uint32_t told = 0;
  float callT = 0, awake = -1, bell = 0, rangT = -9, giftT = 0;
  Slot gift;
  bool giftGone = false;
  int bought = 0, garage = VK_SPORT;
  unsigned garageCol = 0xd8201a;
  std::vector<std::pair<int, unsigned>> owns;
  size_t pick = 0;
  bool pitched = false;
  float roll = -1;
  int dawn = 24;
  std::vector<int> wanted;
  long shift = 0;
  int streak = 0, level = 0;
  float best = 0;
  uint32_t beaten = 0, raced = 0;
  std::string where;
  void script(float dt);
  // the twelve jobs, in the order of DEF (story.cpp)
  void blockParty();
  void yellowHeart();
  void tenderChrome();
  void zoomZoom(float dt);
  void noParking(float dt);
  void thunderAvenue(float dt);
  void bumperCrop(float dt);
  void bridgeClub(float dt);
  void nineTons(float dt);
  void crosstown(float dt);
  void waterLanding(float dt);
  void theLot(float dt);
  void theLotChase(float dt);
  void theLotEnd();
  void side(float dt);
  void offers(float dt);
  void idle(float dt);
  void sideBegin(int kind, int n = 0);
  void quit(const std::string &why);
  vec3 kerb(vec3 c, float r0, float r1);
  void taxi(float dt);
  void vigil(float dt);
  void street(float dt);
  void cross(float dt);
  void tricks(float dt);
  void yard();
  void step(float dt);
  void sceneStep(float dt);
  // After a scene and at the start of a second try he looks down the road he has to take.
  void look(vec3 to);
  vec3 headOf(int who, vec3 *f = nullptr) const;
  static vec3 game_head();
  // Last word on the camera: talking scenes, the jump camera and the dip to black.
  void film(View &v) const;
  void draw(MB &b, const Snap &s, const View &v);
};
inline Missions missions;
inline bool gStory = true;  // gStory: the first call comes by itself
