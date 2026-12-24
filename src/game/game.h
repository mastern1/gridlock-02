// One step of the whole game and one picture of it.
#pragma once

#include <cmath>
#include <functional>

#include "core/math.h"
#include "game/snap.h"
#include "render/environment.h"
#include "render/gl.h"
#include "replay/replay.h"

struct Game {
  enum Mode { TITLE, PLAY, REPLAY, PAUSE } mode = TITLE;
  Input in;
  double acc = 0;
  Snap prev, cur, shown;
  float liveTime = 0;
  int variant = 0;
  Moment clip;
  float hour0 = 0, rain0 = 0, wet0 = 0, fog0 = 0;
  bool again = false;  // the weather to come back to; again: the same moment is shown once more
  // show is called between the stages with the share of the work that is done, so that the window can say something meanwhile.
  void init(const std::function<void(float)> &show = [](float) {});
  // One small thing of every kind in daylight, at night and in the rain, drawn behind the loading picture: the graphics driver finishes a shader when something
  // is first drawn with it, and nobody should meet that pause in the street.
  void warm(GLuint fb, int pw, int ph, float scale, const std::function<void(float)> &show = [](float) {});
  // A number that is none spreads to everything it touches. A car or a passer-by who has caught one is gone; the player is put back where he was well a moment
  // ago.
  static bool fine(vec3 p) { return fabsf(p.x) + fabsf(p.y) + fabsf(p.z) < 2e4f; }  // false for NaN as well
  void sane();
  // Cars that were the traffic's, a job's, a lot's or a police unit's and are nobody's now. The traffic takes them away once they are out of sight; else every
  // one would stand about for ever in the place of another, and after hours of play the streets are empty.
  void nobodys();
  // One 120 Hz step of the whole world.
  void tick(bool control);
  // Hands the audio thread everything that can be heard from the camera at this moment (audio/ears).
  void mix();
  float wantRep = 0;
  void startReplay();
  void endReplay();
  // Keys that act on the game itself. Returns false when nothing below should see this frame's presses.
  void menu(float dt);
  // Advances the replay or the world by dt and returns the camera for this frame. The test harness calls this too.
  View advance(float dt, bool fixed = false);
  void frame(float dt, GLuint fb, int pw, int ph, float scale);
  void draw(const View &v, float dt, GLuint fb, int pw, int ph, float scale);
};
inline Game game;
