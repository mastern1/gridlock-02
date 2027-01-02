// The player off the board: walking, swimming, fighting, getting into cars and driving them.
//
// On foot, in the water, climbing, fighting, getting into and out of things, being knocked over. Owns every mode except skating itself, and every change from
// one mode to another.
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>

#include "characters/person.h"
#include "characters/poses.h"
#include "characters/ragdoll.h"
#include "core/math.h"
#include "game/snap.h"
#include "render/environment.h"
#include "render/gpu.h"
#include "render/mesh.h"
#include "vehicles/vehicle.h"
#include "world/world.h"
#include "world/world_types.h"

Look crewOf(const Vehicle &c);  // the person seen at the controls, for when he is pulled out
struct Player {
  // ---- state ----
  enum Act { A_MOVE, A_AIR, A_LAND, A_ROLL, A_CLIMB, A_VAULT, A_FENCE, A_HIT };
  enum Stage { S_WALK, S_SMASH, S_OPEN, S_PULL, S_IN, S_OUT };
  struct Ledge {
    vec3 edge, n, land;
    float h = 0;
    int car = -1;
    bool over = false;
  };
  Look look = skaterLook();
  Skel sk, loc, from;
  float mixT = 1, mixD = 0;
  Rng r{5150};  // sk: this tick's body; loc: the same in the frame of the player; from: what we are blending away from
  Act act = A_MOVE;
  const Clip *clip = nullptr;
  float clock = 0, actT = 0, actD = 0, sinceMode = 0, deckBuf = 0, shake = 0, phase = 0, vy = 0, visY = 0, lift = 0, lean = 0, acc = 0, idleT = 0, footL = 0, footR = 0,
        airT = 0, airTop = 0, windedT = 0, aimW = 0, kick = 0, fireT = 0, holdT = 0, flashT = 0, fadeT = 0, dip = 0, heldT = 0, poleT = 0, poleS = 0;
  vec3 hv, heldP;
  bool ground = true, queued = false, struck = false, board = true, sneaking = false;
  int combo = 0, idleClip = -1, plat = -1;
  uint32_t platGen = 0;
  vec3 platP, slope{0, 1, 0};
  Ledge lg;
  vec3 climb0;
  Ragdoll rag;
  int ignoreCar = -1;
  float ignoreT = 0;
  Stage stage = S_WALK;
  int target = -1;
  float stT = 0, side = 1, wire = 0, sitD = .48f;
  vec3 st0;
  bool jacked = false;
  VehMode oldMode = VM_PARKED;
  struct Alarm {
    int id = -1;
    uint32_t gen = 0;
    float t = 0;
  } alarm;
  int nearVeh = -1;  // nearVeh: something he could get into from here, for the HUD. sitD: how long climbing in takes
  int lockNpc = -1, lockCar = -1;
  vec3 aimDir{1, 0, 0}, aimAt, camEye;
  bool aiming = false, lookBack = false;
  GpuMesh gun[WP_N];
  float turn = 0,
        mouseT = 0;  // aimAt: the point being aimed at; camEye: written by the camera; turn: aiming with the keys alone, left and right turn the camera

  static float axis(const Input &in, Key a, Key b) { return (in.down[a] ? 1.f : 0) - (in.down[b] ? 1.f : 0); }
  vec3 base() const { return hero.p + vec3{0, visY + lift, 0}; }
  Skel world(const Skel &l) const { return moved(l, {0, 0, 0}, 0, base() + slide, hero.yaw); }
  void blend(float d);
  vec3 slide;          // where the body is still seen, relative to where he is
  void shift(vec3 p);  // elsewhere at once, but the body is seen to slide there
  void go(Act a, float d = 0, float b = .12f);
  void mode(PMode m);

  // ---- changing over from one way of getting about to another ----
  void place(vec3 p, float yaw);
  void toFoot(vec3 p, float yaw);
  void toBoard();  // SHIFT still held from the sprint is no manual
  void leaveBoard();
  // Straight into the seat; the harness and missions use it.
  void enter(int i);
  void takeWheel();
  void exit() {
    if (hero.veh >= 0) beginExit();
  }
  // Knocked off his feet, or off whatever he was riding. v: speed of the body in the world.
  void thrown(vec3 v, vec3 spin = {0, 0, 0}, int skip = -1);

  // ---- the world around a standing man ----
  static float floorAt(vec3 p, float yMax) { return std::max(W.ground(p.x, p.z, yMax).y, carsGround(p, yMax, nullptr)); }
  // Room for a man here? Checks walls, vehicles and that the floor is where we think it is.
  static bool roomAt(vec3 p, int skip = -1);
  // Somewhere to stand near p, trying wider and wider rings.
  static vec3 freeNear(vec3 p, float yMax);
  float cast(vec3 o, vec3 d, float best, int *sol, int *car) const;
  // Looks for the top edge of whatever stands in the way: reach metres ahead, no higher than hi above the feet. Fences have holes for the toes and may be
  // higher.
  static bool fence(int sol) {
    return sol >= 0 && W.sol[sol].thin && std::min(W.sol[sol].hx, W.sol[sol].hz) < .1f && std::max(W.sol[sol].hx, W.sol[sol].hz) > 1;
  }
  bool findLedge(vec3 d, float reach, float hi, Ledge &o) const;
  // Up to TALL he gets his hands on the edge straight away; higher things are scrambled up first. Returns how far the pull over the edge is, and in k the
  // scramble, 1 when that is done.
  static constexpr float TALL = 2.6f, SCR = .40f;
  float scr = SCR;  // the share of the climb that is the scramble: more on a long ladder
  float climbT(float &k) const;
  void startClimb(const Ledge &l);
  void climbing(float dt);

  // ---- moving about on foot ----
  void fall();
  void landed(float imp);
  // Vehicles push him about, and knock him down when they come fast enough. Returns true when he went flying.
  bool meetCars();
  void walkOn(float dt);  // one step of the body through the world: walls, floors, kerbs, drops
  // Speed and heading from what is asked for. want: direction on the ground, length 0..1; top: speed to reach.
  void steerBody(vec3 want, float top, float dt, bool strafe);
  vec3 wish(const Input &in) const;
  void onFoot(const Input &in, float dt);
  const Clip &idler() const;
  void step_(float v);  // a footfall every half cycle

  // ---- in the water ----
  void swim0();
  void swimming(const Input &in, float dt);
  // Up a bank, a pier, a ladder or the river wall. The land's own edge has no solid, so it is found by its height.
  bool climbOut(vec3 d);

  // ---- fists, bat and guns ----
  float lungeV = 0, stow = 0, stowT = 0;  // stow: the board is under his arm at 0 and on his back at 1
  vec3 chestOf(int i) const;
  bool gunOut() const { return hero.weapon >= WP_PISTOL; }
  // The person or vehicle nearest to a direction, preferring people. Returns false when there is nobody.
  bool pick(vec3 o, vec3 d, float range, float cone, int &npc, int &car) const;
  vec3 muzzle() const;
  void arms(const Input &in, float dt);
  float clipHit = 0;
  void swing(bool leg);
  void blow();  // the moment a fist, boot or bat arrives
  void shoot();

  // What a bullet of his finds on a car besides sheet metal: a tyre, or the tank behind the back wheels, which does not take many.
  void softSpot(int i, vec3 at, vec3 d);

  // One bullet from anybody's gun. by is a DriverKind (0 the player), self the pedestrian who fired it, or -1. Returns how far it went.
  // Goes past people on the shooter's own side, who know to keep out of the line of fire.
  float bullet(vec3 o, vec3 d, float range, float dmg, int by, int self);

  // ---- getting in and out ----
  vec3 stallP;
  float stallT = 0;
  bool swapped = false;  // where he last made headway on his way to a door
  static bool twoWheels(const Vehicle &c) { return c.s().cls != VC_CAR; }
  float homeSide(const Vehicle &c) const { return c.s().door.z < 0 ? -1.f : 1.f; }
  vec3 doorLocal(const Vehicle &c, float sd) const;
  vec3 doorSpot(const Vehicle &c, float sd) const;
  int canEnter() const;  // the vehicle F would take: close, right way up, not racing past
  void beginEnter(int i);
  void stopEnter();
  void giveUp();
  // Out of the seat over the wheel, the legs trailing. Launched sitting, his feet would swing down to the road and stand him up.
  static Skel headFirst(Skel k, vec3 right);
  Skel seated(const Vehicle &c, const Look &look) const;
  static PoseKey mirrored(PoseKey k);
  vec3 handle(const Vehicle &c, float open) const;
  // Halfway in: bent under the roof with the inner leg already inside, or a leg over the saddle.
  Skel ducking(const Vehicle &c, float yaw) const;
  void entering(const Input &in, float dt);
  // Whoever else was on board does not stay for the ride: the fare of a cab, some of the people on a bus.
  void emptyOut(const Vehicle &c, float sd);
  void stopEnterOf(int i);
  // Which side is clear to step out on: 0 when neither.
  float exitSide(const Vehicle &c) const;
  void beginExit();
  void leaving();
  float closeT = 0;
  int closing = -1;
  void bailOut();  // out of a moving car: hits the road at the speed it was doing

  // ---- at the wheel ----
  void driving(const Input &in, float dt);

  // ---- knocked about ----
  void limp(const Input &in, float dt);
  // The end of the road: hospital or police station.
  struct Refuge {
    vec3 p;
    float yaw;
    const char *name;
  };
  static const Refuge &refuge(vec3 p, bool law);
  float black() const { return fadeT; }  // 0 clear .. 1 black, for the camera
  void ending(float dt);
  void events();
  void aboard(const Input &in);  // while skating: watch for the keys that end it, and for traffic
  void offBail();

  void step(const Input &in, float dt);

  // ---- the picture of him ----
  BodyIn standing(float dt);  // everything he does on his own two feet, in the world
  BodyIn swimmer() const;     // crawl when he is going somewhere, treading water when he is not
  void pose(float dt);
  Skel doorway(const Vehicle &c) const;  // reaching for the handle, pulling the driver out, sliding in, climbing out
  void hold(BodyIn &b) const;            // the board rides under the left arm
  // Where the carried skateboard is: under the arm, or across the back when both hands are busy.
  mutable bool put = false;  // the board is with the car or strapped to the bike, and stays there when he is thrown off
  bool carried(vec3 &p, quat &q) const;

  // ---- drawing, from the snapshot only ----
  void makeGuns();
  void drawItem(const Skel &k, int item, vec3 aim = {0, 0, 0});  // whatever anyone holds in the right fist: Weapon in the low bits, 16 for the muzzle flash.
                                                                 // aim: where a gun points, else along the forearm. Police use it too
  void draw(MB &b, const Snap &s, const View &v);
  // Cross hairs, or brackets round whoever is locked on. Drawn over the finished picture.
  void sight(const View &v, float a = 1) const;
  void write(Snap &s) const;
};
inline Player player;
