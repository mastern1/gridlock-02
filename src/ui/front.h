// Title, pause menu, options, controls and credits.
//
// The title over a flight through the city, the pause menu with its pages, the options and the count of what the player has been up to. Everything works from
// the keyboard and with the mouse.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "audio/audio.h"
#include "audio/synth.h"
#include "core/math.h"
#include "game/snap.h"
#include "render/environment.h"
#include "render/gl.h"
#include "ui/hud_keys.h"
#include "ui/ink.h"

struct Tally {  // since the game was started
  double way[4] = {};
  int stolen = 0, crashes = 0, wrecks = 0, busts = 0, wipes = 0;
  float air = 0, top = 0;
  long earned = 0, cashWas = 40;
  double secs = 0;
  float airT = 0;
  vec3 last;
  bool seeded = false;
  float hitT = 9;
  int takenVeh = -1;
  uint32_t takenGen = 0;  // way: metres on foot, on the board, at the wheel, on two wheels
  void step(float dt);
};

struct Front {
  enum Page { HOME, KEYS, OPTIONS, STATS, CHART } page = HOME;
  int sel = 0, opt = 0, tab = GU_FOOT;
  float t = 0, pageT = 0;
  bool quit = false, title = true, direct = false, asked = false;
  Tally tally;  // asked: QUIT in the middle of a game wants a second press. direct: the map was opened from the game and closes back into it
  bool shake = true, invert = false;
  int gain = 2, sky = 0;
  float startHour = 17.1f;  // options
  vec2 mouse{-1, -1};
  bool moved = false, press = false, click = false;
  float wheel = 0;  // from the window, in canvas units
  // The picture. full: full screen, the window follows; beats: how many beats of the screen a picture stays, 0: as the work allows; sharp: 0 as the work allows,
  // or a fixed share of the screen's points; mirrors: wet ground and water show what is on the screen; meter: the display of speed.
  bool full = false, mirrors = true, meter = false;
  int beats = 0, sharp = 0;
  float hz = 60;  // of the screen, from the window
  struct Speed {
    float fps = 0, cpu = 0, gpu = 0;
  } speed;  // pictures a second and milliseconds for one, from the window
  static bool beatsFit(int n, float hz) { return !n || hz / n > 28; }
  static float sharpOf(int i);
  void showSpeed() const;
  static float gainOf(int i);
  void tick_(float p = 1.6f) { snd.play(SX_CLICK, .30f, 0, p); }
  void point(float x, float y);  // x and y as shares of the picture

  // ---- a flight over the city ----
  struct Leg {
    vec3 e0, e1, a0, a1;
    float fov, hour, len;
  };
  int leg = -1;
  float legT = 0;
  vec3 focus{-33, 0, -1};
  static const std::vector<Leg> &legs();
  // Called once per frame on the title. Cuts happen in the dark, where a moment's wait for the new surroundings does not show.
  View fly(float dt);
  void leave();  // from the title into the game

  // ---- what the options do ----
  void apply(float dt);
  static int dayPart(float h);
  void option(int i, int d);
  static const int OPT_N = 11, OPT_GAME = 6;  // the first ones are about the game, the rest about the picture, on a sheet of its own
  int optFrom() const { return opt < OPT_GAME ? 0 : OPT_GAME; }
  int optTo() const { return opt < OPT_GAME ? OPT_GAME : OPT_N; }
  std::string optValue(int i) const;

  // ---- handling. Returns what the game should do ----
  enum Act { NOTHING, RESUME };
  struct Spot {
    float x, y, w, h;
    int id;
  };
  std::vector<Spot> spots;  // spots: what the mouse can hit, as drawn last
  std::vector<std::pair<const char *, int>> items() const;
  // The small print under an entry of the column.
  std::string note(int id) const;
  void go(Page p);
  void openPause();
  void openMap(bool fromGame);
  int over() const;
  Act steer(Input &in, float dt);
  float valueX = 0;

  // ---- how it looks ----
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static void foot(const std::vector<KeyRow> &r);
  void logo(float x, float y, float z, float in);  // the name of the game
  void column(float x, float y, float a);
  void header(const char *s, float x, float y);
  void draw(const Snap &s, float dt);
  void keys(float x, float y, float w, float h);
  void options(float x, float y, float w);
  static std::string miles(double m) { return m * 6.2137e-4 < 10 ? fmt("%.2f mi", m * 6.2137e-4) : fmt("%.1f mi", m * 6.2137e-4); }
  std::vector<std::pair<const char *, std::string>> figures() const;
  void summary(float x, float y, float w);
  void stats(float x, float y, float w);

  // ---- the end of the story: names, numbers and what is left, rolling past on the right while the game goes on ----
  void credits(float t);

  // The picture that stands while the city is being put up; k: how much of it is done. The name is where the title will have it.
  void loading(float k, GLuint fb, int pw, int ph);

  // ---- everything flat, once per frame ----
  void paint(bool play, bool tape, const Snap &s, const View &v, float dt, GLuint fb, int pw, int ph);
};
inline Front front;
