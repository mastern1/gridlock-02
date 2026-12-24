// The list of sounds, filters, and the Foley artist who makes the one-shots while the game starts.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <vector>

#include "core/math.h"

enum Sfx {
  SX_POP,
  SX_LAND,
  SX_CATCH,
  SX_PUSH,
  SX_CLANK,
  SX_SCRAPE,
  SX_BAIL,
  SX_SPLASH,
  SX_CHEER,
  SX_HORN,
  SX_WHOOSH,
  SX_TAPE,
  SX_FLUTTER,
  SX_BANK,
  SX_CURB,
  SX_SHOUT,
  SX_OOH,
  SX_JOINT,
  SX_DROP,
  SX_CRASH,
  SX_THUD,
  SX_SCRAPE_CAR,
  SX_GLASS,
  SX_BOOM,
  SX_SHOT,
  SX_SMG,
  SX_PUNCH,
  SX_SWING,
  SX_DOOR,
  SX_START,
  SX_SHIFT,
  SX_SKID,
  SX_CASH,
  SX_STAR,
  SX_RICO,
  SX_RELOAD,
  SX_BELL,
  SX_CLICK,
  SX_SCREAM,
  SX_STEP,
  SX_STEP_SOFT,
  SX_STEP_METAL,
  SX_STEP_WOOD,
  SX_STEP_WET,
  SX_STROKE,
  SX_DEBRIS,
  SX_AIRBRAKE,
  SX_BACKFIRE,
  SX_WHISTLE,
  SX_TAXI,
  SX_GULL,
  SX_PIGEON,
  SX_BIRD,
  SX_FERRY,
  SX_JACKHAMMER,
  SX_HAMMER,
  SX_SAW,
  SX_THUNDER,
  SX_BARK,
  SX_PAGER,
  SX_PASSED,
  SX_FAILED,
  SX_CHECKPOINT,
  SX_SPRAY,
  SX_BLOWER,
  SX_BLOWOUT,
  SX_CHATTER,
  SX_SHUTTER,
  SX_PHONE,
  SX_N
};

struct Svf {  // state-variable filter, stable while its cutoff moves
  float s1 = 0, s2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
  Svf &set(float f, float q, float sr = 44100);
  float bp(float x);
  float lp(float x);
  float hp(float x);
};
struct Hiss {
  uint32_t s;
  explicit Hiss(uint32_t q = 12345) : s(q) {}
  float operator()();
};
inline float osc(float cycles) {
  float x = cycles - floorf(cycles + .5f);
  float y = x * (8 - 16 * fabsf(x));
  return y * (.775f + .225f * fabsf(y));
}  // sine of a phase in turns
typedef std::vector<float> Wave;

// ---- one-shots, rendered once ----
struct Foley {
  static constexpr float SR = 44100;
  Hiss nz{777};
  Rng r{31};
  static Wave len(float s) { return Wave((size_t)(s * SR), 0.f); }
  static void level(Wave &w, float peak);
  struct Add {  // brings one version of a noise to its level and adds it to the others
    std::vector<Wave> &out;
    void operator()(Wave w, float pk) const;
  };
  void mode(Wave &w, float at, float f, float decay, float amp);
  void burst(Wave &w, float at, float f, float q, float decay, float amp, float attack = .0004f);
  void deck(Wave &w, float at, float amp, float p);  // seven plies of maple, struck
  void ring(Wave &w, float at, float amp, float p, float sus);

  // A person: glottal pulses with breath, pushed through four formants that glide between two or three vowels.
  struct Vowel {
    float f1, f2, f3;
  };
  enum { V_A, V_E, V_I, V_O, V_U, V_AE };
  void voice(Wave &w, float at, float dur, float f0, float f1, std::initializer_list<int> vow, float size, float amp, float breath, float hStart = 0);
  static void room(Wave &w, float amt);

  std::vector<Wave> make(int kind);
  // The families of one-shots: each one adds the versions of `kind` to `out` if it is one of its own.
  void board(int kind, std::vector<Wave> &out);        // what a skateboard does to the ground, and its rider with it
  void street(int kind, std::vector<Wave> &out);       // bystanders and car horns
  void airAndWater(int kind, std::vector<Wave> &out);  // splashes and drops, wind and wings
  void score(int kind, std::vector<Wave> &out);        // picking up a tape, banking a trick
  void drop(Wave &w, float at, float f, float amp);    // a bubble: short sine that glides up
  void crowd(std::vector<Wave> &out, int v, bool happy);
};
