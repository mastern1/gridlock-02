// Simple text and shapes on the screen: cross hairs, billboard lettering. The menus and the HUD are drawn with ui/ink.
#pragma once

#include <string>
#include <vector>

#include "core/math.h"
#include "render/device.h"

// ---- HUD text and shapes, in a virtual 720-high canvas ----------------------
enum Font { T_COND, T_MARK, T_VCR, T_COUNT };
struct UI {
  struct V {
    float x, y, u, v, r, g, b, a;
  };
  struct Glyph {
    float u0, v0, u1, v1, w, h, ox, oy, adv;
  };
  std::vector<V> vb;
  Glyph gl[T_COUNT][96];
  float cap[T_COUNT];
  float W = 1280, H = 720;
  static constexpr float BAKE = 88;
  void init();
  // Lettering for the animated screens: four long lines that scroll, then words of 512 x 128 pixels. The order is the one the screen shader asks for.
  static void words();
  void quad(vec2 a, vec2 b, vec2 c, vec2 d, vec4 t, vec4 ca, vec4 cb);  // a b top edge, d c bottom edge
  void rect(float x, float y, float w, float h, vec4 c) { quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, {-1, -1, -1, -1}, c, c); }
  void grad(float x, float y, float w, float h, vec4 a, vec4 b) { quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, {-1, -1, -1, -1}, a, b); }
  void line(vec2 a, vec2 b, float t, vec4 c);
  float width(Font f, float sz, const std::string &s, float track = 0);
  // y is the vertical centre of the capitals. align -1/0/1.
  void text(Font f, float sz, float x, float y, vec4 col, const std::string &s, int align = -1, float slant = 0, float track = 0);
  void outlined(Font f, float sz, float x, float y, vec4 col, const std::string &s, int align = -1, float slant = 0, float t = 2,
                vec4 oc = {.05f, .04f, .06f, 1});
  void begin(int pw, int ph);
  void flush(const dev::Surface &out);
};
inline UI ui;
