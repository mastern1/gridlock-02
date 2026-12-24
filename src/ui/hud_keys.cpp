#include "ui/hud_keys.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <string>

#include "core/math.h"
#include "game/snap.h"
#include "ui/hud.h"
#include "ui/ink.h"
#include "vehicles/garage.h"
#include "vehicles/vehicle.h"

const KeySheet &keySheet(int g) {
  static const KeyGroup GAME = {"GAME",
                                {{"M", "City map"},
                                 {"TAB", "This list"},
                                 {"P", "Pause, options"},
                                 {"Z", "Replay"},
                                 {"C", "Camera"},
                                 {"B", "Music on / off"},
                                 {"F11", "Full screen"}}},
                        DIAL = {"GAME",
                                {{"M", "City map"},
                                 {"TAB", "This list"},
                                 {"P", "Pause, options"},
                                 {"Z", "Replay"},
                                 {"C", "Camera"},
                                 {"B", "Next radio station"},
                                 {"F11", "Full screen"}}};
  static const KeySheet S[GU_N] = {
      {"ON FOOT",
       IC_WALK,
       {{"W A S D", "Move"}, {"SHIFT", "Sprint"}, {"SPACE", "Jump"}, {"F", "Take a ride"}, {"G", "Skateboard"}, {"J", "Punch"}, {"M", "Map"}},
       {{"MOVE",
         {{"W A S D", "Walk"}, {"SHIFT", "Sprint"}, {"SPACE", "Jump, climb, vault"}, {"X", "Crouch, sneak"}, {"MOUSE", "Look around"}, {"V", "Look back"}}},
        {"RIDES, SHOPS", {{"F", "Get in, steal it"}, {"G", "Drop the skateboard"}, {"E", "Buy, answer, go in"}}},
        {"FIGHT",
         {{"J", "Punch, swing, fire"},
          {"K", "Kick"},
          {"Q", "Aim, tap: next target"},
          {"1 2 3 4", "Fists, bat, pistol, SMG"},
          {"CLICK", "Left fires, right aims"}}},
        GAME}},
      {"SKATEBOARD",
       IC_BOARD,
       {{"W", "Push"}, {"A D", "Steer"}, {"SPACE", "Ollie"}, {"J K L", "Flips"}, {"N M", "Grabs"}, {"SHIFT", "Manual"}, {"G", "Step off"}},
       {{"RIDE",
         {{"W", "Push"},
          {"S", "Brake"},
          {"A D", "Steer, spin in the air"},
          {"SPACE", "Hold, let go to ollie"},
          {"SHIFT", "Hold: manual, W S balance"},
          {"A D", "Balance on a rail"},
          {"E", "Grab a car's bumper"}}},
        {"FLIPS IN THE AIR",
         {{"J", "Kickflip"},
          {"K", "Heelflip"},
          {"L", "Shove-it"},
          {"U", "360 flip"},
          {"I", "Hardflip"},
          {"O", "Impossible"},
          {"N", "Hold: indy grab"},
          {"M", "Hold: method grab"}}},
        {"BOARD", {{"G", "Step off"}, {"F", "Take a ride"}, {"R", "Back to the block"}}},
        GAME}},
      {"BMX",
       IC_BMX,
       {{"W", "Pedal"}, {"A D", "Steer"}, {"SPACE", "Hop"}, {"J K L", "Tricks"}, {"SHIFT", "Manual"}, {"F", "Get off"}, {"M", "Map"}},
       {{"RIDE",
         {{"W", "Pedal"},
          {"S", "Brake"},
          {"A D", "Steer, spin in the air"},
          {"SPACE", "Hold, let go: bunny hop"},
          {"SHIFT", "Manual, W S balance"},
          {"SPACE", "Hold at a wall: wall ride"},
          {"A D", "Balance on a rail"}}},
        {"IN THE AIR",
         {{"S", "Backflip"},
          {"W", "Frontflip"},
          {"J", "Barspin"},
          {"K", "Tailwhip"},
          {"L", "Hold: tabletop"},
          {"U", "Hold: superman"},
          {"I", "Hold: can-can"},
          {"O", "Hold: no-hander"},
          {"N", "Hold: x-up"},
          {"M", "Hold: no-footer"}}},
        {"BIKE", {{"F", "Get off"}, {"H", "Bell"}, {"V", "Look back"}}},
        GAME}},
      {"MOTORCYCLE",
       IC_MOTO,
       {{"W", "Gas"}, {"S", "Brake"}, {"A D", "Lean"}, {"SPACE", "Slide"}, {"SHIFT", "Wheelie"}, {"F", "Get off"}, {"B", "Radio"}, {"M", "Map"}},
       {{"RIDE",
         {{"W", "Gas"},
          {"S", "Brake, reverse"},
          {"A D", "Lean into the bend"},
          {"SPACE", "Rear brake: slide"},
          {"W SPACE", "Standing: burnout"},
          {"SHIFT", "Wheelie, W S balance"},
          {"S SHIFT", "Stoppie"}}},
        {"IN THE AIR",
         {{"S", "Backflip"},
          {"W", "Frontflip"},
          {"J", "Hold: heel clicker"},
          {"K", "Hold: nac-nac"},
          {"L", "Hold: whip"},
          {"U", "Hold: superman"},
          {"I", "Hold: can-can"},
          {"O", "Hold: no-hander"},
          {"N", "Hold: cliffhanger"},
          {"M", "Hold: lazyboy"}}},
        {"BIKE", {{"F", "Get off"}, {"H", "Horn"}, {"V", "Look back"}}},
        DIAL}},
      {"CAR",
       IC_CAR,
       {{"W", "Gas"}, {"S", "Brake"}, {"A D", "Steer"}, {"SPACE", "Handbrake"}, {"F", "Get out"}, {"B", "Radio"}, {"M", "Map"}, {"H", "Horn"}},
       {{"DRIVE", {{"W", "Gas"}, {"S", "Brake, reverse"}, {"A D", "Steer"}, {"SPACE", "Handbrake"}, {"V", "Look back"}, {"MOUSE", "Look around"}}},
        {"CAR", {{"F", "Get out, bail at speed"}, {"H", "Horn, siren in a patrol car"}, {"R", "Back on the wheels"}, {"C", "Chase, far, hood view"}}},
        DIAL}},
      {"IN THE WATER",
       IC_SWIM,
       {{"W A S D", "Swim"}, {"SHIFT", "Faster"}, {"SPACE", "Climb out"}, {"M", "Map"}},
       {{"SWIM", {{"W A S D", "Swim"}, {"SHIFT", "Faster"}, {"SPACE", "Climb out at the bank"}}}, GAME}},
      {"REPLAY",
       IC_TAPE,
       {{"Z", "New angles"}, {"SPACE", "Back"}},
       {{"TAPE", {{"Z C", "New camera angles"}, {"SPACE P", "Back to the game"}, {"B", "Music on / off"}, {"TAB", "This list"}}}}}};
  return S[g];
}

Hud::Fx Hud::ol(float w, unsigned c, float drop) {
  Fx f;
  f.ol = w;
  f.oc = C(c);
  f.drop = drop;
  return f;
}

bool Hud::project(vec3 p, float &x, float &y) const {
  const float *m = VP.m;
  float w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
  if (w < .1f) return false;
  vec3 c = xform(VP, p);
  x = (c.x / w * .5f + .5f) * ink.W;
  y = (.5f - c.y / w * .5f) * ink.H;
  return true;
}

int Hud::guide(int mode, int veh) {
  return mode == PM_BOARD  ? GU_BOARD
         : mode == PM_CAR  ? GU_CAR
         : mode == PM_SWIM ? GU_SWIM
         : mode == PM_BIKE ? (veh >= 0 && cars.v[veh].s().cls == VC_BICYCLE ? GU_BMX : GU_MOTO)
                           : GU_FOOT;
}

// ---- figures that roll like a meter's ----
float Hud::digitW(Face f, float z) {
  float w = 0;
  for (char c = '0'; c <= '9'; c++) w = std::max(w, ink.gl[f][c - 32].adv * z);
  return w;
}

float Hud::roll(Face f, float z, float xr, float y, double v, vec4 c, const Fx &fx, const char *sign) {
  float dw = digitW(f, z), x = xr, h = z * .98f;
  v = std::max(0.0, v);
  int n = 1;
  for (double p = 10; p <= v && n < 9; p *= 10) n++;
  ink.y0 = y - z * .52f;
  ink.y1 = y + z * .52f;
  double p = 1;
  for (int i = 0; i < n; i++, p *= 10) {
    if (i && i % 3 == 0) {
      float w = ink.width(f, z, ",");
      x -= w;
      ink.y1 = y + z;
      ink.text(f, z, x, y, c, ",", -1, fx);
      ink.y1 = y + z * .52f;
    }
    double q = v / p;
    int d = (int)fmod(q, 10);
    float u = (float)(q - floor(q));
    u = i ? std::max(0.f, (u - 1 + (float)(1 / p)) * (float)p) : u;
    x -= dw;
    char a[2] = {(char)('0' + d), 0}, b[2] = {(char)('0' + (d + 1) % 10), 0};
    bool blank = i == n - 1 && d == 0 && n > 1;
    if (!blank) ink.text(f, z, x + dw * .5f, y - h * u, c, a, 0, fx);
    if (u > .004f) ink.text(f, z, x + dw * .5f, y + h * (1 - u), c, b, 0, fx);
  }
  ink.y0 = -1e9f;
  ink.y1 = 1e9f;
  if (*sign) {
    x -= ink.width(f, z, sign) + z * .06f;
    ink.text(f, z, x, y, c, sign, -1, fx);
  }
  return xr - x;
}

double Hud::chase(double v, double to, float dt, double least) {
  double d = to - v, k = std::max(least, fabs(d) * 5) * dt;
  return fabs(d) <= k ? to : v + (d > 0 ? k : -k);
}

void Hud::segments(float x, float y, float w, float h, float v, int n, vec4 on, vec4 off) {
  float s = w / n, g = 2.6f, k = h * .42f;
  for (int i = 0; i < n; i++) {
    float a = x + i * s, u = sat(v * n - i);
    auto part = [&](float p, float q, vec4 c) {
      float l = lerp(a, a + s - g, p), r = lerp(a, a + s - g, q);
      ink.poly({{l + k, y}, {r + k, y}, {r, y + h}, {l, y + h}}, c);
    };
    if (u < 1) part(u, 1, off);
    if (u > .02f) part(0, u, on);
  }
}

// ---- text with keycaps in it: "Press F to get in", or [SPACE] anywhere ----
bool Hud::isKey(const std::string &w, const std::string &before) {
  static const char *big[] = {"SPACE", "SHIFT", "TAB", "ENTER", "ESC", "WASD", "CTRL"};
  for (auto k : big)
    if (w == k) return true;
  if (w.size() != 1 || !(isupper((unsigned char)w[0]) || isdigit((unsigned char)w[0]))) return false;
  static const char *cue[] = {"press", "hold", "tap", "hit", "or", "and", "use", "with", "then"};
  std::string b;
  for (char c : before)
    if (isalpha((unsigned char)c)) b += (char)tolower(c);
  for (auto k : cue)
    if (b == k) return true;
  return before.size() == 1 && isKey(before, "press") && !isdigit((unsigned char)w[0]);
}

std::vector<std::vector<Hud::Tok>> Hud::set(float z, const std::string &s, float room) {
  std::vector<std::vector<Tok>> o(1);
  std::string w, before;
  float x = 0;
  auto put = [&] {
    if (w.empty()) return;
    bool br = w.size() > 2 && w[0] == '[' && w.find(']') != std::string::npos;
    std::string tail, k = w;
    if (before.empty() && w.size() == 2 && w[1] == ':' && isupper((unsigned char)w[0])) {
      k = w.substr(0, 1);
      br = true;
    } else if (br) {
      size_t e = w.find(']');
      tail = w.substr(e + 1);
      k = w.substr(1, e - 1);
    } else
      while (!k.empty() && strchr(".,:;!?)", k.back())) {
        tail = k.back() + tail;
        k.pop_back();
      }
    bool key = br || isKey(k, before);
    Tok q{key ? k : w, key, key ? ink.keyW(k, z * .74f) + z * .1f : ink.width(FN_BODY, z, w)};
    if (x > 0 && x + q.w > room) {
      o.push_back({});
      x = 0;
    }
    o.back().push_back(q);
    x += q.w + z * .26f;
    if (key && !tail.empty()) {
      o.back().push_back({tail, false, ink.width(FN_BODY, z, tail)});
      x += o.back().back().w;
    }
    before = k;
    w.clear();
  };
  for (size_t i = 0; i < s.size(); i++) {
    const char c = i == 3 && s[1] == ':' ? (char)toupper(s[3]) : s[i];
    if (c == ' ')
      put();
    else
      w += c;
  }
  put();
  return o;
}

float Hud::lineW(const std::vector<Tok> &l, float z) {
  float w = 0;
  for (auto &q : l) w += q.w + z * .26f;
  return std::max(0.f, w - z * .26f);
}

void Hud::lay(const std::vector<Tok> &l, float x, float y, float z, vec4 c, const Fx &fx) {
  for (auto &q : l) {
    if (q.key)
      ink.key(x, y, q.s, z * .74f);
    else
      ink.text(FN_BODY, z, x, y, c, q.s, -1, fx);
    x += q.w + z * .26f;
  }
}

// ---- the strip of keys, and the whole list ----
float Hud::strip(float cx, float y, float room, const std::vector<KeyRow> &row, float z) {
  const float gap = 15;
  auto wide = [&](const KeyRow &r) { return ink.keysW(r.k, z) + 6 + ink.width(FN_BODY, z * 1.2f, r.d) + gap; };
  const KeyRow last{"TAB", "All keys"};
  float w = wide(last) - gap;
  std::vector<KeyRow> show;
  for (auto &r : row) {
    float q = wide(r);
    if (w + q > room - 28) break;
    w += q;
    show.push_back(r);
  }
  show.push_back(last);
  ink.plate(cx - w * .5f - 14, y - 15, w + 28, 30, .72f, 8);
  take(cx - w * .5f - 14, y - 15, w + 28, 30);
  float x = cx - w * .5f;
  for (auto &r : show) {
    x += ink.keys(x, y, r.k, z) + 6;
    ink.text(FN_BODY, z * 1.2f, x, y, C(Ink::PAPER), r.d);
    x += ink.width(FN_BODY, z * 1.2f, r.d) + gap;
  }
  return w;
}

float Hud::list(int g, float x, float y, float w, float h, float z, bool draw) {
  const KeySheet &k = keySheet(g);
  const float rh = z * 1.5f, hh = z * 1.75f;
  size_t rows = 0;
  for (auto &q : k.all) rows += q.row.size();
  int cols = rows > 11 ? 3 : 2;
  float cw = w / cols, X = x, Y = y, low = y;
  int col = 0;
  float total = 0;
  for (auto &q : k.all) total += hh + q.row.size() * rh + 8;
  float want = total / cols + rh;
  for (auto &q : k.all) {
    float need = hh + q.row.size() * rh;
    if (Y > y && col < cols - 1 && (Y + need * .62f > y + want || Y + need > y + h)) {
      col++;
      X = x + col * cw;
      Y = y;
    }
    if (draw) {
      ink.text(FN_STEN, z * .98f, X, Y + hh * .42f, C(Ink::CAB), q.name);
    }
    Y += hh;
    float kw = 0;
    for (auto &r : q.row) kw = std::max(kw, ink.keysW(r.k, z * .74f));
    kw = std::max(kw, z * 2.6f);
    for (auto &r : q.row) {
      if (draw) {
        ink.keys(X, Y + rh * .42f, r.k, z * .74f);
        ink.fit(FN_BODY, z, X + kw + 10, Y + rh * .42f, C(Ink::PAPER), r.d, cw - kw - 26);
      }
      Y += rh;
    }
    Y += 8;
    low = std::max(low, Y);
  }
  return low - y;
}

void Hud::sheet(int g, float a) {
  if (a < .01f) return;
  Ink::Dim d(ink, a);
  const float w = std::min(ink.W - 64, 900.f), x = (ink.W - w) * .5f, top = 122 + 10 * (1 - a), h = list(g, 0, 0, w - 56, 400, 16, false) + 74;
  const KeySheet &k = keySheet(g);
  ink.plate(x, top, w, h, .92f, 12);
  ink.checkRow(x + 12, top + 54, w - 24, 3.6f, .85f);
  ink.icon(k.icon, x + 40, top + 29, 32, C(Ink::CAB));
  ink.text(FN_STEN, 30, x + 66, top + 29, C(Ink::PAPER), k.name);
  float q = x + w - 26 - ink.width(FN_BODY, 15, "Hide");
  ink.text(FN_BODY, 15, q, top + 29, C(Ink::PAPER, .8f), "Hide");
  ink.key(q - 8 - ink.keyW("TAB", 12), top + 29, "TAB", 12);
  list(g, x + 28, top + 72, w - 56, 400, 16);
  take(x, top, w, h);
}
