// Reading a sound back at any speed, and a mouth that nearly speaks.
#pragma once

#include <cmath>
#include <cstdint>

#include "audio/synth.h"
#include "core/math.h"

// ---- the tape: an original 48-bar beat, sequenced the way a sampler would play it ----
struct Tape {
  static constexpr float SR = 29400, BPM = 90, STEP = 60 / BPM / 4;
  static const int BARS = 48;
  Hiss nz{99};
  Rng r{7};
  Wave out;
  static float hz(float midi) { return 440 * powf(2, (midi - 69) / 12); }
  static void put(Wave &o, const Wave &s, float t, float g, float pitch = 1, float from = 0, float len = 9);
  Wave drum(int k);  // 0 kick 1 snare 2 closed hat 3 open hat 4 shaker 5 ghost snare
  // One bar of "record": electric piano, strings and a little top line, played by a band that never existed.
  Wave record(const float *ch, const float *top);
  void build();
};
// ---- a talking machine -------------------------------------------------------
// Phonemes in, cartoon speech out: one buzzing larynx, four gliding formants and a hiss for the consonants. The street shouts with it, and so do the radio
// announcers.
//   a fAther  A cAt  e bEd  i bEEt  I bIt  o bOAt  O bOUght  u bOOt  U bUt  E thE  r bIRd   w y l R m n N   b d g p t k   s z S(h) C(h) j f v T(h) D(th in the)
//   h   ' stresses the next vowel   : lengthens the last sound   space and comma pause
struct Mouth {
  static constexpr float SR = 44100;
  struct Ph {
    char c;
    float f1, f2, f3, v, n, nf, d;
  };  // three formants, voicing, amount and pitch of noise, seconds
  struct Voice {
    float f0 = 120, size = 1, rate = 1, breath = .04f, swing = 1;
  };
  Hiss nz;
  Rng r;
  explicit Mouth(uint32_t seed = 5) : nz(seed * 7919 + 1), r(seed) {}
  static const Ph *find(char c);
  struct Seg {
    float t0, t1;
    const Ph *p;
    float stress;
    bool burst, pause, breathy;
  };
  // Says s into w from `at` seconds on and returns when it ends. tune: a midi note for every vowel in turn, to sing instead (a negative one holds the note
  // before).
  float say(Wave &w, float at, const char *s, const Voice &q, float amp, const float *tune = nullptr);
};
