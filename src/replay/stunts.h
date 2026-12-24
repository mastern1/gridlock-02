// What counts as a stunt, and what is worth a replay.
#pragma once

#include <cstdint>
#include <deque>
#include <string>

#include "core/math.h"
#include "game/snap.h"
#include "replay/replay.h"
#include "skate/skater.h"
#include "vehicles/vehicle.h"

void bikeNote(const char *s);  // a small message that scores nothing
void bikeCue(int ev);          // marks the replay: 0 take-off, 1 trick, 2 grind or wheelie, 3 landing, 5 end of a grind. See TrickRec
void bikeTrick(const std::string &name, float pts, bool fresh = true);  // adds a trick to the running combo; one that is not fresh adds no multiplier
bool bikeAgain(int rail);                                               // the same edge twice in one combo
void bikeDown();                                                        // back on the ground after a small drop: nothing gained, but the tape knows
void bikeHold(float ptsPerSec, float dt);                               // keeps the combo alive and growing: wheelies, grinds, burnouts
void bikeLand(bool clean);
void bikeBail(const char *why);
void stuntStep(float dt);

// ---- moments worth a replay --------------------------------------------------
// Watches the player, his car and the news of every tick for jumps, crashes, drifts, near misses, falls, explosions and arrests that went wrong. Things that
// follow each other closely become one moment with several beats; Z shows the best recent one. Style at the wheel scores through the skateboard's combo and
// pays cash.
struct Moments {
  std::deque<Moment> kept;
  Moment now;
  bool open = false;
  int ids = 0, seen = -1;
  long last = 0;
  float cueT = 0;  // now: the one still going on; last: the tick of its newest beat; seen: the last one a hint was given for
  struct Air {
    bool on = false;
    long t0 = 0, topT = 0, land = -1;
    vec3 p0;
    float y0 = 0, top = 0, roll = 0, flip = 0, turn = 0, off = 0, down = 0;
    int veh = -1;
    bool hurt = false;
  } air;
  struct Slide {
    bool on = false;
    long t0 = 0, best = 0;
    float dist = 0, ang = 0, turn = 0, rest = 0;
  } slide;
  struct Pass {
    uint32_t gen = 0;
    float gap = 9;
    long t = 0;
    float rel = 0;
    bool on = false, face = false;
  } pass[VEH_MAX];
  struct Drop {
    bool on = false;
    long t0 = 0;
    float top = 0, y = 0;
  } fall;
  float hitT = 9, health[VEH_MAX] = {}, roll = 0;
  uint32_t hits[8] = {};
  int nhit = 0, misses = 0;
  float missT = 9;
  PMode mode = PM_BOARD;
  long trickT = -1;
  bool trickBail = false;
  TrickRec seenRec;

  static std::string money(long v) { return "$" + commas(v); }
  static std::string a_(int kind);
  void close();
  // Adds one beat, to the moment going on or to a new one.
  void beat(const Beat &q, float worth, const std::string &title, const std::string &tag = "", bool bad = false);
  Beat *lastOf(int kind, long since);
  static void pay(long cash, const std::string &a, const std::string &b, unsigned col = 0xffc020);
  static void style(const std::string &name, float pts);

  // How far apart two vehicles stand on the road, by their boxes; negative when they overlap.
  static float gapOf(const Vehicle &a, const Vehicle &b);

  void news(float dt);
  // Jumps, spins and rolls of a car, and long flights on a motorcycle. A car that lies on its roof or side has landed too.
  void flight(float dt);
  void drift(float dt);
  void near(float dt);
  // Falls on his own two feet, or without them.
  void drop();
  void tricks();  // lines on the board and on bikes are scored elsewhere
  void step(float dt);
  // The one Z should show: recent and worth it. None when nothing that is still on tape was.
  const Moment *best() const;
  // With nothing special on tape, the last few seconds will do, if he went anywhere.
  Moment ride();
};
inline Moments moments;
