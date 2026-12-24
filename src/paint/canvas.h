// Painting with a pen, on Cairo: typefaces (read with FreeType), the Canvas and Paint, the brush of all sign painters.
//
// Cairo paints every shop sign, poster and tag into one atlas at start-up, and bakes the HUD typefaces. FreeType only reads the shapes of letters.
#pragma once

#include <cairo.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include FT_BBOX_H

#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"

// The typefaces travel inside the program: assets/fonts, turned into this by cmake/fonts.cmake.
struct FontFile {
  const char *name;
  const unsigned char *data;
  unsigned size;
};

inline const char *F_COND = "RobotoCondensed-Black", *F_HELV = "Arimo-Bold", *F_MARK = "Boogaloo-Regular", *F_IMPACT = "Anton-Regular",
                  *F_FUTURA = "BarlowCondensed-Black", *F_COPPER = "Cinzel-Bold", *F_BRUSH = "Damion-Regular", *F_ROCK = "Rokkitt-Bold",
                  *F_CHALK = "CabinSketch-Bold", *F_VCR = "DejaVuSansMono-Bold", *F_CBOLD = "RobotoCondensed-Bold", *F_DIN = "SofiaSansExtraCondensed-Bold";

// The letters of one typeface as outlines, y up, in ems. Read once; after that any thread may draw with them.
struct Type {
  struct Seg {
    char op;  // m move, l line, c curve
    vec2 a, b, c;
  };
  struct Letter {
    std::vector<Seg> path;
    float adv = 0, x = 0, y = 0, w = 0, h = 0;
  };  // x, y, w, h: the box around the ink
  Letter g[96];
  std::vector<float> kern;  // how much closer two letters stand, 95 x 95 of them, or nothing. Only signs use it: the HUD sets its letters one by one
  float cap = .7f;
  const Letter &of(int c) const { return g[c < 32 || c > 126 ? '?' - 32 : c - 32]; }
  float width(const char *s) const;
  float pair(const char *s) const { return kern.empty() || *s < 32 || *s > 126 || s[1] < 32 || s[1] > 126 ? 0 : kern[(*s - 32) * 95 + s[1] - 32]; }
  // Sizes in the game were chosen for the typefaces of a Mac. k makes a stand-in as tall as the one it replaces.
  static float scale(const char *name);
  void read(FT_Library lib, const FontFile &f);
  static const Type &get(const char *name);
};

struct Canvas {  // a picture in memory and a pen, y up, pixels. The first row in memory is the top one; colours lie there as blue, green, red, alpha
  cairo_surface_t *s;
  cairo_t *c;
  int W, H;
  // px: memory to paint into, W * H * 4 bytes of zeros; without it the canvas has its own, black and opaque.
  Canvas(int w, int h, uint8_t *px = nullptr);
  ~Canvas();
  Canvas(const Canvas &) = delete;
  Canvas &operator=(const Canvas &) = delete;
  // How bright every pixel is, for pictures in shades of grey.
  std::vector<uint8_t> grey() const;
  void save() { cairo_save(c); }
  void restore() { cairo_restore(c); }
  void move(float x, float y) { cairo_translate(c, x, y); }
  void scale(float x, float y) { cairo_scale(c, x, y); }
  void turn(float a) { cairo_rotate(c, a); }
  void ink(vec3 q, float a = 1) { cairo_set_source_rgba(c, q.x, q.y, q.z, a); }
  void pen(float w) { cairo_set_line_width(c, w); }
  void round();
  void rub() { cairo_set_operator(c, CAIRO_OPERATOR_CLEAR); }  // what is painted now takes paint away
  void clip(float x, float y, float w, float h);
  void rect(float x, float y, float w, float h);
  void oval(float x, float y, float rx, float ry);
  void start(float x, float y);
  void to(float x, float y) { cairo_line_to(c, x, y); }
  void bend(float qx, float qy, float x, float y);  // a curve with one handle
  void close() { cairo_close_path(c); }
  void fill() { cairo_fill(c); }
  void stroke() { cairo_stroke(c); }
  void fillRect(float x, float y, float w, float h);
  // Adds a letter to the path, its foot on the line at x, y.
  void letter(const Type::Letter &l, float size, float x, float y);
};

struct Paint {  // thin drawing helper around a Canvas, y up, pixels
  Canvas *g;
  float w, h;
  void col(vec3 c, float a = 1) { g->ink(c, a); }
  void fill(unsigned c, float x, float y, float W, float H, float a = 1);
  void all(unsigned c) { fill(c, 0, 0, w, h); }
  void frame(unsigned c, float inset, float lw);
  void disc(unsigned c, float x, float y, float rx, float ry = -1, float a = 1);
  void ring(unsigned c, float x, float y, float r, float lw);
  void line(unsigned c, float x0, float y0, float x1, float y1, float lw);
  void poly(unsigned c, std::vector<vec2> p, float a = 1);
  // Centred text, shrunk to fit maxW. align: -1 left, 0 centre, 1 right. outline > 0 draws a stroke behind the fill.
  void text(const char *s, const char *font, float size, float x, float y, unsigned c, float maxW = 1e9f, int align = 0, unsigned oc = 0, float outline = 0,
            float rot = 0);
};
