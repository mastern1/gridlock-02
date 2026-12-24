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

#include "core/math.h"
#include "missions/cast.h"
#include "render/environment.h"
#include "ui/dash.h"
#include "ui/ink.h"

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
