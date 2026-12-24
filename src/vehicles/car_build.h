// Builds the cars.
#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/car_skin.h"
#include "vehicles/vehicle.h"

struct CarBuild {
  int kind, q;
  const VehSpec &s;
  BodySkin sh;
  CarModel &o;
  const bool hi;
  const float step;  // q: level of detail, 0 near, 1 middle
  const Finish paint = S(0xffffff, M_CARPAINT, .32f), trim = S(0x17191b, M_PLAIN, .55f), rubber = S(0x0e0f10, M_PLAIN, .75f),
               chrome = S(0xced2d6, M_METAL, .16f, 0, .95f), alu = S(0xa9aeb2, M_METAL, .32f, 0, .85f), dark = S(0x08090a, M_PLAIN, .95f),
               pan = S(0x141516, M_PLAIN, .95f);
  Finish pane = S(0x4c5a56, M_PANE, .08f, 0, .14f);
  CarBuild(int k, int lod, const CarDef &d, CarModel &m) : kind(k), q(lod), s(VEH[k]), sh(d), o(m), hi(lod == 0), step(lod == 0 ? .125f : .42f) {
    if (!hi) pane = S(0x10161a, M_METAL, .07f, 0, .30f);
  }
  int n(int a) const { return hi ? a : std::max(1, (a + 2) / 4); }

  // Builds the right-hand half and mirrors it.
  template <class F>
  void both(Mesh &d, F f) {
    Mesh t;
    Pen k(&t);
    f(k);
    addMesh(d, t);
    addMesh(d, t, true);
  }
  template <class F>
  void pair(Mesh &l, Mesh &r, F f) {
    Mesh t;
    Pen k(&t);
    f(k);
    addMesh(r, t);
    addMesh(l, t, true);
  }
  vec3 F(float t, float w, float dep = 0) const {
    return dep ? sh.skin(t, w, -dep) : sh.tub(t, w);
  }  // nose: t metres round from the middle, dep metres below the skin
  vec3 B(float t, float w, float dep = 0) const { return dep ? sh.skin(sh.L - t, w, -dep) : sh.tub(sh.L - t, w); }  // tail
  mat4 on(float u, float w, float off = 0) const;  // frame on the skin: x to the right of someone facing it, z out
  // A printed panel that follows the skin; side -1 puts it on the left with the text still readable.
  void decal(Mesh &d, float u, float w, float W, float H, vec4 uv, int lr = 1, float em = 0, vec3 tint = {1, 1, 1}, float off = .006f, int nx = 10);
  static void flag(Mesh &d, const mat4 &X, float W, float H, vec4 uv, float em = 0);
  static void flag(MB &m, const mat4 &X, float W, float H, vec4 uv, float em = 0, vec3 tint = {1, 1, 1});  // flat printed quad facing local +z

  // ---- flanks ----
  float archX(float w, bool rear, bool aft) const;
  float low(float x) const;
  Cuts rows() const { return hi ? Cuts{0, .12f, .25f, .38f, .5f, .6f, .7f, .753f, .807f, .86f, 1} : Cuts{0, .35f, .7f, .86f, 1}; }
  float row(float u, float w0, float v) const;
  Cuts cols(float x0, float x1) const;       // columns that hit the arch exactly
  typedef std::function<float(float)> Edge;  // x of a shut line at a height
  static Edge line(float bottom, float top, float y0 = .3f, float y1 = .95f, float bow = 0);
  // Where row v of a panel meets a leaning column: x depends on the height and the height on x (the arch cuts in). Returns the skin coordinates.
  vec2 shut(const Edge &x, float v, float gap) const;
  // The pillar or sill edge you see down a shut line, and what is left when the door is gone.
  void jamb(const Edge &e);
  // Wing or quarter: fixed end x0 at one side, a shut line at the other.
  void wing(Mesh &d, float x0, float x1, const Edge &e, bool atHi);
  void lipAndWell(Mesh &d, bool rear);  // rolled edge of the arch and the liner behind it
  void rocker(Mesh &d, Finish f);
  // A door: outer skin, inner trim and pocket. Left and right go to different parts.
  void door(int f, const Edge &e0, const Edge &e1, Finish inner, float handleX, float handleY);
  void handle(Pen &k, float x, float y);
  Finish handleF = S(0x17191b, M_PLAIN, .45f);
  void moulding(Mesh &d, float xa, float xb, float y, float h, float off, Finish f) {
    both(d, [&](Pen &k) { strip(k, xa, xb, y, h, off, f); });
  }
  void strip(Pen &k, float xa, float xb, float y, float h, float off, Finish f);

  // ---- lid, cowl and deck ----
  // Both lids: a runs from the outer edge (nose or tail) to the screen, b across.
  float edgeX(bool rear, float z) const;
  vec2 lipAt(bool rear, int i) const;
  float lidZ(float x) const;  // half width of the opening at x
  std::function<vec3(float, float)> lid(bool rear, float xCorner, float xBase, float bow, float g) const;

  // ---- glasshouse ----
  float at(Ln l, float h) const { return l.k == 0 ? sh.sA(l.a, h) : l.k == 1 ? sh.sC(l.a, h) : sh.sX(l.a, l.b, h); }
  void glasshouse(const std::vector<Win> &win, float h1, float h2, Finish frame, Finish pillar, bool rearScreen = true, float roofBack = 1);
  void screen(bool rear, Mesh &d, Mesh &gl, float h0 = 0, float mx = .045f, float my0 = .05f, float my1 = .05f);  // glass with a black printed border

  // ---- lamps ----
  struct Bulb {
    float t, w, r;
  };
  // Headlamp: chrome bowls in a dark housing behind a clear, fluted lens. t runs round from the middle of the nose.
  void headlamp(float t0, float t1, float w0, float w1, float dep, std::initializer_list<Bulb> bulbs, float amber0 = 0, float amber1 = 0,
                Finish house = S(0xb9bfc4, M_METAL, .22f, 0, .9f));
  // Tail lamp segment. c: 0 red (tail and brake), 1 amber (indicator), 2 white (reverse).
  void taillamp(float t0, float t1, float w0, float w1, int c, float ribs = 60, bool low = true);
  // Bumper sweeping from the middle round the corner to the wheel arch. A hole is left for the intake.
  void bumper(bool rear, float yb, float yt, float holeT, float h0, float h1, Finish f, float lipOut = .010f);
  void chin(bool rear, float y0, float y1, Finish f);                                // dark valance under a bumper
  void bumperStrip(bool rear, float w, float h, float off, Finish f, float t0 = 0);  // rubbing strip round a bumper
  // Panel between bumper and lid at nose or tail with rectangular openings cut in it.
  void fascia(Mesh &d, bool rear, float t0, float t1, float w0, std::vector<vec4> holes, Finish f, bool top = true);  // hole: t0 t1 w0 w1
  // Grille in an opening: a dark box with bars. style 0 horizontal bars, 1 egg crate, 2 upright bars, 3 mesh.
  void grille(float t0, float t1, float w0, float w1, int style, int nb, Finish bar, float dep = .06f);
  void surround(Mesh &d, bool rear, float t0, float t1, float w0, float w1, float b, Finish f, float off = .006f);  // bright frame round an opening

  // ---- trim, glass, inside ----
  void mirrors(float x, float y, Finish f, vec3 h = {.055f, .062f, .105f}, bool arm = false);
  void wipers(float x, float len_, float y);
  void seat(Mesh &d, vec3 hip, float w, Finish f, float rec = .30f, float hb = .33f, bool rest = true);
  void bench(Mesh &d, vec3 hip, float w, Finish f, float rec = .36f, float hb = .31f);
  vec3 keepIn(vec3 p) const;  // pulls a point of the interior inside the pillars and side glass
  // Dashboard, wheel, floor and trims in the space between firewall x1 and rear wall x0. yd: top of the dash.
  void cockpit(float x1, float x0, float yd, float zw, Finish f, float yf = .27f, bool consoleOn = true);
  void underside(float yp, float xh, float xt, float w);  // pan, sills, axles, exhaust
  void exhaust(float x, float y, float z, float r, float L = .22f, bool two = false);
  void antenna(vec3 p, float L, vec3 lean);
  // What the hood hides: engine, battery, radiator, braces. Drawn only when the hood is up or gone.
  void engineBay(float x0, float x1, float w, float y0, float yt, int cyl, unsigned cover);
  void boot(float x0, float x1, float w, float y0, float yt);

  // A few hundred vertices: the shape beyond 140 m and what collisions sample.
  void silhouette(Mesh &d);

  // ---- the models ---------------------------------------------------------------
  // Part of CarBuild: each function dresses one shell. Dimensions in metres; axles, wheels and overall size come from VEH[].
  Finish inner = S(0x6a655c, M_CLOTH, .9f), seatF = S(0x3a3c40, M_CLOTH, .8f);
  bool hasLid[2] = {true, true};

  static CarDef defOf(int k);

  // ---- shared assemblies ----
  void side4(const Edge &a, const Edge &b, const Edge &c, const Edge &d_, float xNose, float xTail, Finish rockerF);  // wings, four doors, arches and sills
  void arches(Finish rockerF);
  void hood(float xCorner, float xBase, float bow);                             // front lid and the cowl behind it
  void trunk(float xCorner, float xBase, float bow, float faceT, float faceY);  // boot lid with its rear face
  // Tailgate: the rear screen with its frame, the panel under it, hinged at the roof.
  void tailgate(float faceT, float faceY, float my0 = .06f);
  void seats(std::initializer_list<vec3> rows, float w);
  void shelf(float x0, float y, float w);
  void setHelm(float fwd = .46f, float up = .30f) { o.helm = {s.seat.x + fwd, s.seat.y + up, s.seat.z}; }
  void plates(float yF, float yR, int partR, float offF = .018f, float offR = .012f);
  void badge(Mesh &d, float u, float w, float W, int i);

  // ---- one after the other ----
  void bigSedan(Finish bump, Finish frame, bool cage);
  void doorStrips(float y, float h, float x0, float x1, float x2, float x3, Finish f);
  void cab();
  void roofLamp(vec3 p);
  void police();
  void limo();
  void sedan();
  void compact();
  void sport();
  void roundTail(float t, float w, float r, bool rev);  // round lamp in a dark ring
  void muscle();
  void suv();
  void van();
  void truck();
  void busSide(float q_, const std::vector<vec2> &gaps);  // lower panels and windows of one side, leaving out the doors. q_ = 1 right
  void bus();
  void busCabin();
  void extras(Mesh &d);  // what else the outline shows from far away
  // What sets two of a kind apart: signwriting, adverts, stripes. Drawn over the body, one of up to four per vehicle.
  void sheetSign(Mesh &d, float x0, float x1, float h0, float h1, vec4 uv, int lr);  // a print on the upper side of a van
  float scoopY(float x, float z) const { return .075f * smooth(1.05f, 1.25f, x) * sqrtf(std::max(0.f, 1 - powf(fabsf(z / .24f), 4))); }
  void livery(int i);
  void build();
};
