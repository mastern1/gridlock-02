#include "save/saves.h"

#include <fcntl.h>
#include <pwd.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>

#include "audio/audio.h"
#include "audio/ears.h"
#include "camera/cameras.h"
#include "core/math.h"
#include "missions/cast.h"
#include "player/player.h"
#include "police/police.h"
#include "render/environment.h"
#include "replay/replay.h"
#include "skate/skater.h"
#include "ui/dash.h"
#include "ui/front.h"
#include "ui/ink.h"
#include "vehicles/garage.h"
#include "world/world.h"

void SaveData::mend() {
  guns |= 1;
  for (int i = 0; i < WP_N; i++)
    if (!(guns >> i & 1)) ammo[i] = 0;
  if (!(guns >> weapon & 1)) weapon = WP_FISTS;
  if (pick >= (int)rides.size()) pick = 0;
}

static_assert(TAPE_N <= 64 && JUMP_N <= 64, "a set has 64 places");

struct SaveOut {
  std::string s;
  void put(const char *k, const std::string &v) {
    s += k;
    s += v;
    s += '\n';
  }
  static std::string say(double v) { return fmt(v == floor(v) && fabs(v) < 1e15 ? "%.0f" : "%.7g", v); }
  static std::string say(float v) { return fmt("%.6g", v); }
  static std::string say(long v) { return std::to_string(v); }
  static std::string say(int v) { return std::to_string(v); }
  static std::string say(bool v) { return v ? "1" : "0"; }
  void set(const char *k, uint64_t &v, int n) {
    std::string o;
    for (int i = 0; i < n; i++)
      if (v >> i & 1) o += " " + std::to_string(i);
    put(k, o);
  }
  template <class T>
  void num(const char *k, T &v, double, double) {
    put(k, " " + say(v));
  }
  template <class T>
  void row(const char *k, T *v, int n, double, double) {
    std::string o;
    for (int i = 0; i < n; i++) o += " " + say(v[i]);
    put(k, o);
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v) {
    std::string o;
    for (auto &q : v) o += fmt(" %d 0x%06x", q.first, q.second);
    put(k, o);
  }
  void names(const char *k, std::vector<std::string> &v) {
    for (auto &q : v) put(k, " " + q);
  }
};
// One line of the file. Only the field with its name looks at it.
struct SaveIn {
  std::string key;
  const char *p;
  bool hit = false;
  bool mine(const char *k) { return key == k && (hit = true); }
  bool next(double &v) {
    char *e;
    v = strtod(p, &e);
    if (e == p || (*e && !isspace((unsigned char)*e)) || !(fabs(v) < 1e300)) return false;
    p = e;
    return true;
  }
  void set(const char *k, uint64_t &v, int n) {
    if (!mine(k)) return;
    v = 0;
    for (double q; next(q);)
      if (q >= 0 && q < n && q == floor(q)) v |= 1ull << (int)q;
  }
  template <class T>
  void num(const char *k, T &v, double lo, double hi) {
    double q;
    if (mine(k) && next(q)) v = (T)std::max(lo, std::min(hi, q));
  }
  template <class T>
  void row(const char *k, T *v, int n, double lo, double hi) {
    if (!mine(k)) return;
    double q;
    for (int i = 0; i < n && next(q); i++) v[i] = (T)std::max(lo, std::min(hi, q));
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v) {
    if (!mine(k)) return;
    v.clear();
    for (double a, b; v.size() < 32 && next(a) && next(b);)
      if (a >= 0 && a < VK_N && b >= 0 && b <= 0xffffff) v.push_back({(int)a, (unsigned)b});
  }
  void names(const char *k, std::vector<std::string> &v) {
    if (!mine(k)) return;
    std::string o;
    while (*p && (*p <= 32 || *p == 127)) p++;
    for (; *p && o.size() < 48; p++)
      if (*p >= 32 && *p < 127) o += *p;
    if (!o.empty() && v.size() < 200 && std::find(v.begin(), v.end(), o) == v.end()) v.push_back(o);
  }
};
std::string Saves::folder() {
  const char *x = getenv("XDG_DATA_HOME"), *h = getenv("HOME");
  if (x && *x == '/') return std::string(x) + "/gridlock-02";
  if (!h || *h != '/') {
    const passwd *w = getpwuid(getuid());
    h = w ? w->pw_dir : nullptr;
  }
  return h && *h == '/' ? std::string(h) + "/.local/share/gridlock-02" : "";
}

std::string Saves::text(SaveData d) {
  SaveOut o;
  o.s = fmt("GRIDLOCK 02 SAVE %d\n# Written by the game while it runs. Lines it does not know are skipped; without this file it starts from the beginning.\n",
            VERSION);
  d.each(o);
  return o.s + "end\n";
}

bool Saves::parse(const std::string &s, SaveData &d) {
  int known = 0;
  bool end = false;
  for (size_t i = s.compare(0, 3, "\xef\xbb\xbf") ? 0 : 3; i < s.size() && !end;) {
    const size_t e = s.find_first_of("\r\n", i);
    const bool cut = e == std::string::npos;
    const std::string l = s.substr(i, cut ? e : e - i);
    i = cut ? s.size() : e + 1;
    const size_t a = l.find_first_not_of(" \t");
    if (a == std::string::npos || l[a] == '#') continue;
    const size_t b = std::min(l.size(), l.find_first_of(" \t", a));
    SaveIn in{l.substr(a, b - a), l.c_str() + b};
    if (in.key == "end")
      end = true;
    else if (!cut) {
      d.each(in);
      known += in.hit;
    }
  }  // a last line without an end may be half a number
  d.mend();
  return known >= 3;
}

bool Saves::write(const std::string &dir, const char *name, const std::string &s) {
  if (dir.empty()) return false;
  for (size_t i = 1; i <= dir.size(); i++)
    if (i == dir.size() || dir[i] == '/') mkdir(dir.substr(0, i).c_str(), 0755);
  const std::string to = dir + "/" + name, tmp = to + "." + std::to_string(getpid());
  const int f = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (f < 0) return false;
  size_t n = 0;
  while (n < s.size()) {
    const ssize_t k = ::write(f, s.data() + n, s.size() - n);
    if (k > 0)
      n += (size_t)k;
    else if (k == 0 || errno != EINTR)
      break;
  }
  bool ok = n == s.size() && !fsync(f);
  ok = !close(f) && ok && !rename(tmp.c_str(), to.c_str());
  if (!ok) unlink(tmp.c_str());
  return ok;
}

void Saves::open(const std::string &d) {
  off = false;
  dir = d;
  held = SaveData();
  const std::string f = dir + "/save.txt", aside = dir + "/save.bad.txt";
  struct stat st;
  if (!dir.empty() && !stat(f.c_str(), &st)) {
    std::string s;
    bool ok = S_ISREG(st.st_mode) && st.st_size < 1 << 18;
    if (ok) {
      if (FILE *q = fopen(f.c_str(), "rb")) {
        s.resize((size_t)st.st_size);
        s.resize(fread(&s[0], 1, s.size(), q));
        fclose(q);
      } else
        ok = false;
    }
    SaveData q;
    const bool blank = ok && s.find_first_not_of(" \t\r\n") == std::string::npos;
    if (!ok || (!blank && !parse(s, q)))
      rename(f.c_str(), aside.c_str());
    else if (!blank) {
      held = q;
      if (text(q) != s) write(dir, "save.bad.txt", s);
    }
  }
  ours = !held.begun();
  on = lost = told = false;
  due = -1;
  t = 0;
  last = text(held);
  lastIdle.clear();
  options();
}

void Saves::resume() {
  apply(held);
  start(true);
}

void Saves::start(bool o) {
  on = true;
  ours = o;
  seen = marks();
  hour = -1;
  due = -1;
  t = 0;
}

bool Saves::put(bool loud_) {
  if (busy) return false;
  const SaveData d = take();
  SaveData i = d;
  i.secs = 0;
  i.hour = 0;
  const std::string s = text(d), idle = text(i);
  if (s == last || (!loud_ && idle == lastIdle)) return true;
  if (pen.joinable()) pen.join();
  last = s;
  lastIdle = idle;
  loud = loud_;
  held = d;
  ours = busy = true;
  writes++;
  pen = std::thread([this, s, to = dir] {
    result = write(to, "save.txt", s) ? 1 : 2;
    busy = false;
  });
  return true;
}

void Saves::step(float dt) {
  if (off) return;
  if (!on) start(ours);
  markT += dt;
  if (const int r = result.exchange(0)) {
    lost = r == 2;
    if (!lost) {
      if (loud) markT = 0;
    } else {
      last.clear();
      lastIdle.clear();
      if (!told) gDash.say("NOT SAVED", "Your progress is not being kept.", 0xff5a4a, 6);
      told = true;
    }
  }
  const float h = hour < 0 ? 0 : fabsf(gEnv.hour - hour);
  hour = gEnv.hour;
  if (const auto m = marks(); m != seen || (h > .5f && h < 23.5f)) {
    seen = m;
    due = .5f;
  }
  if (due > 0) {
    if ((due -= dt) <= 0) due = put(true) ? -1 : .05f;
  } else if ((t += dt) > 60)
    t = put(false) ? 0 : 59;
}

void Saves::quit() {
  if (off) return;
  if (pen.joinable()) pen.join();
  if (result.exchange(0) == 2) last.clear();
  SaveData d = held;
  if (on && (ours || take().secs > 60)) d = take();
  keep(d);
  const std::string s = text(d);
  if (s != last && write(dir, "save.txt", s)) last = s;
  off = true;
}

// ---- what the player sees of it ----
std::string Saves::line(const SaveData &d) {
  int m = 0;
  while (m < DEF_N && d.jobs >> m & 1) m++;
  const int s = (int)d.secs, n = __builtin_popcountll(d.jobs);
  return (m == DEF_N ? std::string("All jobs done") : fmt("Job %d of %d: ", n + 1, DEF_N) + DEF[m].name) + ",  $" + commas(d.cash) +
         (s < 3600 ? fmt(",  %d min", std::max(1, s / 60)) : fmt(",  %d h %d min", s / 3600, s / 60 % 60));
}

void Saves::mark() const {
  if (markT > 1.9f || missions.talking()) return;
  Ink::Dim d(ink, .85f * sat(markT * 6) * sat((1.9f - markT) * 2.5f));
  const float x = ink.W - 28, y = hud.cornerY + 14, w = ink.width(FN_CAPS, 12.5f, "SAVED", .06f);
  Ink::Fx f = Hud::ol(1.8f);
  f.track = .06f;
  ink.text(FN_CAPS, 12.5f, x, y, Ink::C(Ink::PAPER), "SAVED", 1, f);
  ink.icon(IC_TAPE, x - w - 14, y, 16, Ink::C(Ink::PAPER), Hud::ol(1.6f));
  hud.take(x - w - 24, y - 9, w + 24, 18);
}

// ---- between the running game and the file ------------------------------------
// take() reads everything SaveData knows out of the modules, apply() puts it back: he stands outside home, healthy and unknown to the police, and the phone is
// about to ring. What a job was in the middle of is not kept.
void Saves::keep(SaveData &d) const {
  d.music = snd.music;
  d.shake = front.shake;
  d.invert = front.invert;
  d.gain = front.gain;
  d.sky = front.sky;
  d.full = front.full;
  d.beats = front.beats;
  d.sharp = front.sharp;
  d.mirrors = front.mirrors;
  d.meter = front.meter;
  d.mute = ears.mute;
  d.view[0] = cam.mode;
  d.view[1] = mcam.mode;
}
void Saves::options() const {
  const SaveData &d = held;
  snd.music = d.music;
  front.shake = d.shake;
  front.invert = d.invert;
  front.gain = d.gain;
  front.sky = d.sky;
  front.full = d.full;
  front.beats = d.beats;
  front.sharp = d.sharp;
  front.mirrors = d.mirrors;
  front.meter = d.meter;
  ears.mute = d.mute;
  cam.mode = d.view[0];
  mcam.mode = d.view[1];
  front.startHour = d.hour;
  hud.seeded = false;
}
void Saves::anew() {
  if (front.startHour == held.hour) front.startHour = SaveData().hour;
  start(false);
}
std::array<long, 10> Saves::marks() const {
  long w = 0;
  for (int k : missions.wanted) w |= 1L << k;
  return {(long)missions.done,
          missions.bought,
          (long)missions.owns.size(),
          (long)missions.beaten,
          (long)missions.raced,
          (long)(missions.best * 100),
          w,
          places.tapes,
          places.jumps,
          places.spent};
}
SaveData Saves::take() const {
  SaveData d;
  keep(d);
  const Missions &M = missions;
  const Tally &q = front.tally;
  d.jobs = M.done;
  d.cash = hero.cash;
  d.weapon = hero.weapon;
  d.armor = hero.armor;
  d.guns = 0;
  for (int i = 0; i < WP_N; i++) {
    d.guns |= (uint64_t)hero.has[i] << i;
    d.ammo[i] = hero.ammo[i];
  }
  d.rides = M.owns;
  d.pick = (int)M.pick;
  d.bought = M.bought;
  d.gone = M.giftGone;
  d.asked = M.pitched;
  for (int k : M.wanted) d.list |= 1ull << k;
  d.races = M.raced;
  d.spots = M.beaten;
  d.lap = M.best;
  for (int i = 0; i < TAPE_N; i++) d.tapes |= (uint64_t)places.tape[i] << i;
  for (int i = 0; i < JUMP_N; i++) d.jumps |= (uint64_t)places.jump[i] << i;
  d.score = sk8.score;
  d.combo = sk8.best;
  d.skated = sk8.spots;
  d.hour = replay.on && hour >= 0 ? hour : gEnv.hour;
  d.secs = q.secs;
  std::copy(q.way, q.way + 4, d.way);
  d.earned = q.earned;
  d.stolen = q.stolen;
  d.crashes = q.crashes;
  d.wrecks = q.wrecks;
  d.busts = q.busts;
  d.wipes = q.wipes;
  d.air = q.air;
  d.top = q.top;
  for (int i = 0; i < Hud::L_N; i++) {
    d.known |= (uint64_t)hud.book[i].done << i;
    d.told[i] = hud.book[i].told;
  }
  d.coach[0] = hud.hint;
  d.coach[1] = (int)hud.did;
  d.coach[2] = (int)std::min(99.f, hud.prompts);
  d.pinned = gDash.pinOn;
  d.pin[0] = gDash.pin.x;
  d.pin[1] = gDash.pin.z;
  d.mend();
  return d;
}
void Saves::apply(const SaveData &d) {
  Missions &M = missions;
  if (hero.mode == PM_ENTER) player.stopEnter();
  if (hero.veh >= 0) {
    cars.v[hero.veh].driver = DR_NONE;
    cars.v[hero.veh].in = VehCtl();
  }
  M.clean();
  M.cur = -1;
  M.story = M.rerun = M.face = M.fresh = M.enter = false;
  M.after = nullptr;
  M.failed = M.save.m = -1;
  M.failT = M.restT = 0;
  M.call.clear();
  M.callT = 2.5f;
  M.awake = 0;
  M.roll = -1;
  M.dawn = 24;
  for (auto &a : M.act) a.on = false;
  for (auto &a : M.host) a.on = false;
  M.race = Race();
  M.done = M.told = (uint32_t)d.jobs;
  M.bought = d.bought;
  M.pitched = d.asked;
  M.raced = (uint32_t)d.races;
  M.beaten = (uint32_t)d.spots;
  M.best = d.lap;
  M.wanted.clear();
  for (auto &q : LIST)
    if (d.list >> q.kind & 1) M.wanted.push_back(q.kind);
  if (M.gift.i >= 0 && cars.v[M.gift.i].on && cars.v[M.gift.i].gen == M.gift.gen) cars.remove(M.gift.i);
  M.gift = Missions::Slot();
  M.owns = d.rides;
  M.pick = d.rides.empty() ? 0 : (size_t)d.pick;
  M.garage = d.rides.empty() ? (int)VK_SPORT : d.rides[M.pick].first;
  M.garageCol = d.rides.empty() ? 0xd8201a : d.rides[M.pick].second;
  M.giftGone = d.gone && d.rides.empty();
  places.tapes = places.jumps = places.rage = 0;
  for (int i = 0; i < TAPE_N; i++) places.tapes += places.tape[i] = d.tapes >> i & 1;
  for (int i = 0; i < JUMP_N; i++) places.jumps += places.jump[i] = d.jumps >> i & 1;
  for (float &b : places.back) b = 0;
  places.coins.clear();
  places.spray = places.fly = -1;
  places.dipT = places.landT = -1;
  places.dipDo = nullptr;
  places.freebie = places.camOn = places.wasUp = false;
  places.rageT = 0;
  places.rageSum = 0;
  police.clear();
  hero.dead = hero.busted = false;
  hero.deadT = hero.heat = hero.aim = 0;
  hero.hp = hero.stamina = 1;
  hero.cash = d.cash;
  hero.armor = d.armor;
  hero.weapon = d.weapon;
  for (int i = 0; i < WP_N; i++) {
    hero.has[i] = d.guns >> i & 1;
    hero.ammo[i] = d.ammo[i];
  }
  sk8.cb = Combo();
  sk8.score = d.score;
  sk8.best = d.combo;
  sk8.spots = d.skated;
  sk8.recent.clear();
  gEnv.hour = d.hour;
  Tally &q = front.tally;
  q = Tally();
  q.secs = d.secs;
  std::copy(d.way, d.way + 4, q.way);
  q.earned = d.earned;
  q.cashWas = d.cash;
  q.stolen = d.stolen;
  q.crashes = d.crashes;
  q.wrecks = d.wrecks;
  q.busts = d.busts;
  q.wipes = d.wipes;
  q.air = d.air;
  q.top = d.top;
  gDash.big.clear();
  gDash.line.clear();
  gDash.bigT = gDash.lineT = gDash.tipT = 0;
  gDash.pinOn = d.pinned;
  gDash.pin = {d.pin[0], 0, d.pin[1]};
  for (int i = 0; i < Hud::L_N; i++) {
    hud.book[i].done = d.known >> i & 1;
    hud.book[i].told = d.told[i];
    hud.book[i].at = -999;
  }
  hud.lesson = -1;
  hud.hint = d.coach[0];
  hud.did = (unsigned)d.coach[1];
  hud.prompts = d.coach[2];
  hud.hintT = hud.hintDone = 0;
  hud.cash = hud.cashFrom = (double)d.cash;
  hud.gain = 0;
  hud.shown = (double)d.score;
  hud.weapWas = d.weapon;
  hud.starsWas = 0;
  hud.seeded = false;
  const vec3 p = SAFE.p + yawDir(SAFE.yaw) * 2.6f;
  W.stream(p, {0, 0, 0}, true);
  player.fadeT = 0;
  player.toFoot(Player::freeNear(onLand(p), p.y + .5f), 0);
  player.board = true;
  mcam.yaw = cam.yaw = hero.yaw;
}
