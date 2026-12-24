// How motorcycles and bicycles ride, lean, jump and fall.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

#include "audio/audio.h"
#include "core/math.h"
#include "game/snap.h"
#include "vehicles/bike_art.h"
#include "vehicles/vehicle.h"
#include "world/world_types.h"

// ---- two wheels --------------------------------------------------------------
// Motorcycles and the BMX. On the ground a bike is a sprung body on two rolling wheels that steers by leaning; in the air it is heading, pitch and lean about
// its centre of mass; quarter pipes, rails and walls have their own ways of moving; once it has thrown its rider it is a rigid body like any other.

// Scoring lives with the other tricks in the stunts module, which comes later in the file.
void bikeTrick(const std::string &name, float pts, bool fresh = true);  // adds a trick to the running combo; one that is not fresh adds no multiplier
bool bikeAgain(int rail);
void bikeDown();
void bikeHold(float ptsPerSec, float dt);  // keeps the combo alive and growing: wheelies, grinds, burnouts
void bikeCue(int ev);                      // marks the replay: 0 take-off, 1 trick, 2 grind or wheelie, 3 landing, 5 end of a grind. See TrickRec
void bikeLand(bool clean);
void bikeBail(const char *why);
void bikeNote(const char *s);  // a small message that scores nothing

inline const float BG = 11.2f;  // gravity, the same as the skateboard's
enum BikeMode { BM_ROLL, BM_QUARTER, BM_AIR, BM_GRIND, BM_WALL, BM_TUMBLE };
enum BikePose { BZ_NONE, BZ_SUPERMAN, BZ_CANCAN, BZ_NOHAND, BZ_NOFOOT, BZ_XUP, BZ_HEEL, BZ_NACNAC, BZ_CLIFF, BZ_LAZY, BZ_TABLE, BZ_BARSPIN, BZ_WHIP };
struct BikeTune {
  float lean, leanK, steer, accel, turn, balance, spin, flip, wall, drop;
};  // steepest lean, how fast it leans, steering lock, best acceleration, cornering bonus, wheelie angle, air spin and flip speed, wall and landing speeds that
    // throw the rider
inline const BikeTune BTUNE[4] = {{.98f, 7.5f, .50f, 8.8f, 1.45f, .74f, 2.4f, 5.4f, 9.0f, 14.5f},
                                  {.72f, 5.5f, .46f, 5.6f, 1.30f, .60f, 1.4f, 4.0f, 9.0f, 12.0f},
                                  {.78f, 8.0f, .62f, 3.8f, 1.35f, .66f, 1.9f, 4.8f, 8.0f, 11.5f},
                                  {.60f, 10.0f, .72f, 3.6f, 1.25f, .62f, 7.4f, 8.4f, 6.8f, 13.0f}};

struct Bike {
  uint32_t gen = 0;
  int mode = BM_ROLL, man = 0;
  float yaw = 0, th = 0, ln = 0, yawV = 0, thV = 0, lnV = 0, bank = 0, s = 0, vl = 0, vy = 0, comp[2] = {}, off = 0,
        crouch = 0;  // man: 1 wheelie or manual, -1 stoppie or nose manual. th nose up, ln right side down; s forward and vl rightward speed over the ground
  float mBal = 0, mBalV = 0, mT = 0, dist = 0, airT = 0, tl = .5f, slope = 0, th0 = 0, turn = 0, rev = 0, slip = 0, skidT = 0, burn = 0, scrape = 0, rest = 0,
        restill = 0, landT = 9, slideD = 0;
  bool wOld = false, sOld = false, manKey = false, popped = false,
       slid = false;  // tl: seconds until touchdown; slope: pitch of the ground there; rev: rest of a half turn out of a backward landing
  bool railNear = false, vert = false;
  int vq = -1;
  vec3 vp;
  float psi = 0, psiV = 0, chi = 0, vu = 0;
  quat q0;
  float blend = 1;  // over a quarter pipe: path point, turn about the ramp's normal, flip. q0, blend: eases out of the last pose
  int rail = -1, gType = 0, lastRail = -1;
  float gs = 0, gv = 0, gT = 0, bal = 0, balV = 0, gSide = 1, noGrind = 0;
  vec3 snap;  // on a rail
  vec3 wn;
  float wallT = 0;
  float barGo = 0, whipGo = 0, barAsk = 0, whipAsk = 0, still = 0;
  int barN = 0, whipN = 0, hold = 0;
  float holdT = 0;
  bool named = false;
  float ex[BX_N] = {}, crank = 0;
  int pose = 0;
  vec3 lastP, lastV, lastW, fling;
  int over = -1;
  quat lastQ;  // fling: how fast the rider leaves the bike when he is thrown; he keeps most of his speed when it stops dead. over: the car he goes over, or -1
  float railYaw = 0, railLean = 0, sleep = 0, cam = 0;
};
inline Bike gBikes[VEH_MAX];
inline struct BikeKeys {
  Input in;
  int id = -1;
} gBikeIn;  // the player's keys, for tricks

// Turns the player's keys into controls. Call once per tick for the bike being ridden.
VehCtl bikeCtl(const Input &in, const Vehicle &c);

struct WheelHit {
  float lift;
  vec3 n;
  int id, surf;
};  // lift: how far the wheel has to rise to clear the ground, negative in the air
WheelHit wheelProbe(vec3 hub, vec3 f, float R);                            // a wheel is round, so kerbs and stairs lift it before the axle gets there
inline bool bikeNear(const Vehicle &c) { return len(c.p - hero.p) < 70; }  // close enough to hear and to see smoke
inline void bikeSfx(const Vehicle &c, int s, float vol, float pitch = 1) { snd.at(s, c.p, vol, pitch); }
inline float trackYaw(const Bike &b, vec3 v) { return len(flat(v)) > .6f ? atan2f(v.z, v.x) : b.yaw; }
struct RailAt {
  int i;
  float s;
  vec3 p, d;
};  // a place on a rail: which one, how far along, where, and which way it runs
struct BikeSim {  // one tick of one bike
  Vehicle &c;
  Bike &b;
  const VehSpec &s;
  const BikeGeo &g;
  const BikeTune &t;
  const int k;
  const bool bmx, me;
  const float dt;
  float lost = 0;
  int over = -1;  // lost: speed that knocking things over cost this tick; over: the vehicle it hit hardest
  BikeSim(Vehicle &v, Bike &bb, float d)
      : c(v), b(bb), s(v.s()), g(BIKE[bikeIdx(v.kind)]), t(BTUNE[bikeIdx(v.kind)]), k(bikeIdx(v.kind)), bmx(k == 3), me(v.driver == DR_PLAYER), dt(d) {}
  bool hit(int key) const { return me && gBikeIn.id == c.id && gBikeIn.in.hit[key]; }
  bool down(int key) const { return me && gBikeIn.id == c.id && gBikeIn.in.down[key]; }
  vec3 F() const { return yawDir(b.yaw); }
  vec3 Rt() const { return {-sinf(b.yaw), 0, cosf(b.yaw)}; }
  float L() const { return s.axF - s.axR; }
  quat rot(float roll) const { return qmul(qmul(qaxis({0, 1, 0}, -b.yaw), qaxis({0, 0, 1}, b.th)), qaxis({1, 0, 0}, roll)); }
  void pose();
  void ease();

  // ---- the rider comes off ----
  void thrown(float mag, const char *why, vec3 kick, vec3 spin);
  void fall(float mag, const char *why);

  // Pushes the bike out of walls and other vehicles. Returns the speed it met them with, and the way out in n.
  float walls(vec3 &n, bool &jam);
  // A glancing blow is steered along, and he holds on through a harder one of those; a square one stops the bike or throws the rider.
  bool bump(vec3 &vel);

  // ---- taking off ----
  void toAir(bool pop);
  void hop(float ch);
  void predict();  // where and when the wheels come down

  // ---- both wheels (or one) on the road ----
  void roll();
  void balance(float &sp, const bool *on);
  void rollExtras(bool burn, bool lock2, int surf, const bool *on);

  // ---- quarter pipes: the wheels follow the curve ----
  void quarterEntry(const WheelHit *w);
  static float quarterTop(const Solid &q, vec3 p);
  // Walks along the surface from p; past the coping it carries on straight. d is updated to the final direction.
  vec3 along(const Solid &q, vec3 p, vec3 &d, float dist) const;
  void quarter();
  void lip(const Solid &q, vec3 vel, vec3 o);
  void vertAir();

  // ---- in the air ----
  void flips(float ang, float level);  // W and S turn the bike over; let go and it settles at the nearest level it can reach
  bool trickOpen() const { return fabsf(b.barGo - b.ex[BX_BARS]) > .7f || fabsf(b.whipGo - b.ex[BX_WHIP]) > .7f; }
  void airTricks();
  void spinUp(float &a, float goal, float rate, int &n, const char *name, float pts);
  void air();
  void touchdown(const WheelHit &w, float lift);
  void landed(bool clean, float imp, int halves, int flip, bool back, bool vert);

  // ---- pegs on metal and stone ----
  bool findRail(vec3 at, float rad, float lo, float hi, RailAt &o) const;  // the nearest edge under the pegs
  bool seekRail();
  void grindOn(const RailAt &q);
  void landedTurns();
  void grind();
  void offRail(float up, vec3 side, bool pop);

  // ---- riding along a wall ----
  bool wallRide(vec3 v0);
  void wall();

  // ---- on its own: a rigid body on a dozen contact points ----
  void tumble();

  // ---- everything the drawing needs that is not physics ----
  void dress();

  void run();
  void water();
};
void bikeStep(Vehicle &c, float dt);
int bikeFlags(const Vehicle &c);  // Snap::flags for whoever rides it
void bikeWrite(const Vehicle &c, VehS &o);
// The whole snapshot entry of a bike, for whoever needs its rider before the garage writes its own.
VehS bikeSnap(const Vehicle &c);
inline vec3 bikePos(const Vehicle &c) {
  const Bike &b = gBikes[c.id];
  return b.gen == c.gen && b.mode == BM_AIR ? c.cg() - vec3{0, c.s().cgY, 0} : c.p;
}  // and where: the wheels swing round the middle in a flip
inline float bikeHeading(const Vehicle &c) {
  return gBikes[c.id].gen == c.gen ? gBikes[c.id].cam : c.yaw();
}  // where a camera should look: steady through spins and flips
