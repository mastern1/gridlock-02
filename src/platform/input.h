// What the window needs besides SDL: which key does what, and when to show the next picture.
#pragma once

#include <SDL3/SDL.h>

#include "core/math.h"

// ---- what the window needs besides SDL, kept apart so that it can be tried without one ----
// Everything that can be held down: keys by their place on the keyboard (SDL scancodes), then the two mouse buttons.
enum { SRC_LEFT = SDL_SCANCODE_COUNT, SRC_RIGHT, SRC_N };
struct Held {
  bool on[SRC_N] = {};
  // An action stays down as long as one of its sources is: letting go of the mouse does not stop the fire that CTRL holds.
  void set(int src, bool d, Input &in);
  void none(Input &in);
};
// The time between two pictures as the game should see it, and how often to show one. The clock is read at odd moments, but pictures appear on the beat of the
// screen, so a step close to a whole number of beats becomes one; what was cut off is paid back little by little, so the game never runs fast or slow. A screen
// with more than 90 beats a second gets a picture as soon as it is ready, as long as that comes to five sixths of the beats or more on average (120 of 144); single slow
// pictures do not count. Below that, every second beat: an even 72 looks better than a 110 that stumbles. After that it is tried again, sooner at first and then less and less often.
struct Pacer {
  double hz = 60, last = 0, owe = 0, flip = 0, off = 0, due = 0;
  int each = 1, rest = 0, pause = 0, slip = 0, kept = 0;  // rest: pictures until every beat may be tried again; pause: how long the last rest was; kept: pictures on every beat
  float mean = 0;                                          // of the work, over about half a second
  bool loose = false;
  int want = 0;  // beats a picture stays, as the player wishes it; 0: decided by how much work there is
  void screen(double h);
  void wish(int n);
  float step(double t);
  // ms: what the slower of processor and graphics needed for the picture.
  void cost(float ms);
  // Seconds to hold a finished picture back so that it goes out on the right beat. Whether handing it over waits for the screen differs from system to system:
  // if it does, flip tells where the beat is, and if not, an even distance to the last one has to do; the hair less lets a delay that crept in wear off.
  double wait(double t);
  // The picture was handed over from a to b. For a window that nobody sees, and on some systems always, the program is not held up then: it would draw hundreds
  // a second and empty the battery. Half a second of that and the clock keeps the beat, until the screen does again.
  void shown(double a, double b);
};
