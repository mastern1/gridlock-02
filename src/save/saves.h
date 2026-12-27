// Saved progress.
//
// What a player would hate to lose, in one small text file a person can read. The text is put together between two pictures, which takes microseconds, and a
// thread of its own takes it to the disk: first under another name, then moved into place, so that there is always a whole one. Whatever a file says, every
// number is brought back into its range on the way in, and what makes no sense is left out.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "game/snap.h"
#include "missions/missions.h"
#include "missions/side.h"
#include "places/places.h"
#include "ui/hud.h"
#include "vehicles/vehicle.h"

struct SaveData {
  uint64_t jobs = 0, guns = 1, tapes = 0, jumps = 0, races = 0, spots = 0, list = 0, known = 0;
  long cash = 40, earned = 0, score = 0, combo = 0;  // sets of small numbers, a bit for each. list: what Lorraine still wants; known: lessons he needs no more
  int weapon = 0, ammo[WP_N] = {}, pick = 0, bought = 0, stolen = 0, crashes = 0, wrecks = 0, busts = 0, wipes = 0, told[Hud::L_N] = {}, coach[3] = {};
  std::vector<std::pair<int, unsigned>> rides;
  std::vector<std::string>
      skated;  // rides: kind and colour of what is his; skated: rails and ledges that have counted as new; coach: how far the first steps on the board are
  float armor = 0, hour = 17.1f, lap = 0, air = 0, top = 0, pin[2] = {};
  double secs = 0, way[4] = {};
  bool gone = false, asked = false, pinned = false;  // gone: the Vesper at the barricade has been taken; asked: Murray has rung about his cars
  bool music = true, shake = true, invert = false, mute = false;
  bool full = false, mirrors = true, meter = false;
  int beats = 0, sharp = 0;  // the picture, see Front
  int gain = 2, sky = 0, view[2] = {};  // the options, which outlive a game. mute: car radios stay off; view: the cameras
  bool begun() const { return jobs || secs >= 1; }
  // Every line of the file: written, read and compared through this one list, what matters most first.
  template <class V>
  void each(V &v) {
    v.set("jobs", jobs, DEF_N);
    v.num("cash", cash, 0, 999999999);
    v.num("seconds", secs, 0, 1e9);
    v.cars("rides", rides);
    v.num("ride", pick, 0, 31);
    v.num("murray", bought, 0, STOCK_N);
    v.num("vesper_gone", gone, 0, 1);
    v.num("murray_rang", asked, 0, 1);
    v.set("guns", guns, WP_N);
    v.row("ammo", ammo, WP_N, 0, 999);
    v.num("weapon", weapon, 0, WP_N - 1);
    v.num("armor", armor, 0, 1);
    v.set("tapes", tapes, TAPE_N);
    v.set("jumps", jumps, JUMP_N);
    v.set("races", races, RACE_N);
    v.set("spots", spots, SPOT_N);
    v.num("lap", lap, 0, 3600);
    v.set("wanted", list, VK_N);
    v.num("hour", hour, 0, 23.999);
    v.num("score", score, 0, 1e12);
    v.num("combo", combo, 0, 1e12);
    v.num("earned", earned, 0, 1e12);
    v.row("meters", way, 4, 0, 1e10);
    v.num("air", air, 0, 999);
    v.num("top", top, 0, 999);
    v.num("stolen", stolen, 0, 9999999);
    v.num("crashes", crashes, 0, 9999999);
    v.num("wrecks", wrecks, 0, 9999999);
    v.num("busted", busts, 0, 9999999);
    v.num("wiped_out", wipes, 0, 9999999);
    v.names("skated", skated);
    v.set("lessons", known, Hud::L_N);
    v.row("told", told, Hud::L_N, 0, 9);
    v.row("coach", coach, 3, 0, 99);
    v.num("pinned", pinned, 0, 1);
    v.row("pin", pin, 2, -9999, 9999);
    v.num("music", music, 0, 1);
    v.num("shake", shake, 0, 1);
    v.num("invert", invert, 0, 1);
    v.num("mouse", gain, 0, 4);
    v.num("weather", sky, 0, 3);
    v.num("radio_off", mute, 0, 1);
    v.row("camera", view, 2, 0, 2);
    v.num("full_screen", full, 0, 1);
    v.num("beats", beats, 0, 3);
    v.num("sharp", sharp, 0, 3);
    v.num("reflections", mirrors, 0, 1);
    v.num("speed_shown", meter, 0, 1);
  }
  // What fits by itself but not together.
  void mend();
};

struct Saves {
  static const int VERSION = 1;
  bool off = true, on = false, ours = false, lost = false, told = false, loud = false;
  std::string dir, last, lastIdle;
  SaveData held;
  float hour = -1, t = 0, due = -1, markT = 9;
  std::array<long, 10> seen{};  // off: nothing is read or written, as in every test that does not ask for it. on: a game is running. held: the last game that
                                // is safe. ours: that is this one, or there was none. lost: the last try to write has failed
  std::thread pen;
  std::atomic<bool> busy{false};
  std::atomic<int> result{0};
  int writes = 0;
  ~Saves() {
    if (pen.joinable()) pen.join();
  }  // result: 1 written, 2 not

  // Where Linux programs keep what belongs to the player: $XDG_DATA_HOME, or ~/.local/share when that is not set.
  static std::string folder();
  static std::string text(SaveData d);
  // False when this is no save at all.
  static bool parse(const std::string &s, SaveData &d);
  static bool write(const std::string &dir, const char *name, const std::string &s);
  // At the start: looks for a game to go on with and takes over its options. A file that is no save is put aside, and of one that does not come back word for
  // word (damaged, edited, from another version) there is a copy.
  void open(const std::string &d);
  SaveData take() const;
  void keep(SaveData &d) const;
  void options() const;
  void apply(const SaveData &d);
  std::array<long, 10> marks() const;
  void resume();
  void anew();
  void start(bool o);

  // Hands a new text to the pen unless nothing has changed; false while the pen is still busy. Time that passes is no change.
  bool put(bool loud_);
  // Once a picture while he plays: anything worth telling is written half a second later, the rest once a minute.
  void step(float dt);
  // The last word, on every way out. A new game that has hardly begun leaves the old one alone.
  void quit();

  // ---- what the player sees of it ----
  static std::string line(const SaveData &d);
  void mark() const;  // a small tape under the bars at the upper right
};
inline Saves saves;
