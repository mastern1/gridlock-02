// Short noises of the city.
#pragma once

#include <cmath>
#include <vector>

#include "audio/synth.h"

// ---- the noises of the city, rendered once -----------------------------------
struct Noises : Foley {
  enum { VOX = 10 };  // shouts per kind of voice: low ones first, then high ones
  static void drive(Wave &w, float g) {
    for (float &v : w) v = tanhf(v * g);
  }
  // Sheet metal giving way: n blows within T seconds, each one ringing a few modes of a plate.
  void crumple(Wave &w, float at, float T, int n, float amp, float p);
  // Glass on asphalt: a shower of small bright pieces, some of which bounce.
  void tinkle(Wave &w, float at, float T, int n, float amp);
  void clatter(Wave &w, float at, float amp, float p, int n = 6);
  // Noise through a low-pass that closes: smoke, rubble and air after a bang.
  void roar(Wave &w, float at, float f0, float f1, float close, float decay, float amp, float rough = 0);
  void sweep(Wave &w, float at, float d, float f0, float f1, float bend, float amp, float hiss = 0);
  void whoosh(Wave &w, float at, float d, float f0, float f1, float amp);
  void bell(Wave &w, float at, float f, float d, float a);
  void sing(Wave &w, float at, const char *s, float hz, float size, float amp, float rate = 1, float swing = 1);

  std::vector<Wave> city(int kind);
  // The families of noises: each one adds the versions of `kind` to `out` if it is one of its own.
  void bangs(int kind, std::vector<Wave> &out);      // crashes, glass, debris, explosions, thunder
  void fights(int kind, std::vector<Wave> &out);     // guns and fists
  void carParts(int kind, std::vector<Wave> &out);   // doors, starters, gears, brakes, tires
  void signals(int kind, std::vector<Wave> &out);    // bells, tunes, clicks, phones: what tells the player something
  void people(int kind, std::vector<Wave> &out);     // screams, shouts, whistles, the police radio
  void footsteps(int kind, std::vector<Wave> &out);  // on every kind of ground, and strokes in the water
  void animals(int kind, std::vector<Wave> &out);
  void machines(int kind, std::vector<Wave> &out);  // the ferry's horn, building sites, spray cans, shutters
  // The end of a job, played by a small brass section: up and proud, or down and out. Original tunes.
  void jingle(std::vector<Wave> &out, bool won);
  static float noteHz(int m) { return 440 * powf(2, (m - 69) / 12.f); }
  std::vector<Wave> get(int kind);
};
