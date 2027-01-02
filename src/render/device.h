// The drawing layer: everything the game asks of the graphics card. No name of OpenGL appears here, so that another one (Vulkan) can stand behind it one day.
// device_gl.cpp does it with OpenGL. All of it is for the main thread only.
#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

#include "core/math.h"

namespace dev {
// ---- textures ----------------------------------------------------------------
enum Format : uint8_t { R8, RG8, RGBA8, SRGBA8, RGBA16, RG16F, RGBA16F, R32F, RGBA32F, RGBA16UI, R11G11B10F, DEPTH24, DEPTH32F };
struct Texture {
  uint32_t id = 0;
  Format fmt = RGBA8;
  bool drawOnly = false;  // drawOnly: can be painted on and copied from, but not read by a shader
};
struct TexInfo {
  int w, h;
  Format fmt;
  int layers = 0;  // 0: a plain texture, otherwise an array of so many
  int levels = 1;  // sizes, each half of the one before; ALL: down to one pixel
  bool smooth = true, repeat = false, compare = false;  // compare: a shadow map, which answers whether something is nearer
  float sharp = 1;                                      // samples taken along surfaces seen at a shallow angle
  int samples = 1;
  bool drawOnly = false;
};
inline const int ALL = 99;
Texture makeTexture(const TexInfo &t, const void *px = nullptr);  // px: the first level, laid out as the format says (RGBA16F and larger: floats)
void writeTexture(const Texture &t, int w, int h, const void *px, int level = 0, int layer = -1, bool bgra = false);
void makeLevels(const Texture &t);  // works the smaller sizes out from the first
void freeTexture(Texture &t);
void texture(int unit, const Texture &t);  // what the shaders read at this place from now on
void noTexture(int unit);

// ---- buffers and what is in them ---------------------------------------------
struct Buffer {
  uint32_t id = 0;
  size_t room = 0;
};
void writeBuffer(Buffer &b, const void *p, size_t bytes, bool often);  // makes it when it is new. New contents: whatever was drawn before keeps the old ones
void freeBuffer(Buffer &b);
void reserve(Buffer &b, size_t bytes);  // room for what a compute shader writes; what was in it is gone when it has to grow
void uniforms(const Buffer &b);  // the block "Frame" of the shaders
enum Kind : uint8_t { F32, U8, S10 };  // floats; bytes as 0 .. 1; four numbers -1 .. 1 in 10, 10, 10 and 2 bits
struct Attr {
  uint8_t at, n;
  Kind kind;
  uint16_t off;
  bool perInstance = false;
};
struct Layout {
  uint32_t id = 0;
  int stride = 0, each = 0;
};
// stride: bytes from one corner to the next; each: from one instance to the next.
Layout makeLayout(std::initializer_list<Attr> a, int stride, int each = 0);

// ---- shaders -------------------------------------------------------------------
struct Prog {
  uint32_t id = 0;
  std::vector<std::pair<std::string, int>> loc;
  int u(const char *n);
  void use() const;
  void f(const char *n, float a);
  void i(const char *n, int a);
  void v2(const char *n, float a, float b);
  void v3(const char *n, vec3 a);
  void v4(const char *n, const vec4 *a, int count);
  void m(const char *n, const mat4 &a);
};
// The parts are put one behind the other. unit: which sampler reads which texture place. Ends the program with a message if the driver refuses.
Prog makeProg(const char *name, const std::vector<const char *> &vs, const std::vector<const char *> &fs, const std::vector<std::pair<const char *, int>> &unit);

// Work without drawing: a compute shader run in so many groups, on the buffers given to storage().
Prog makeCompute(const char *name, const std::vector<const char *> &cs);
void storage(int place, const Buffer &b);
void compute(int groups);
void computed();   // what follows sees all that was written, as corners and triangles
void computing();  // whatever still reads the buffers that are written next comes first

// ---- where to draw ---------------------------------------------------------------
struct Surface {
  uint32_t id = 0;
  int w = 0, h = 0;
};  // id 0: the window
Surface makeSurface(int w, int h, const Texture *colour, const Texture *depth, int layer = -1);
void freeSurface(Surface &s);
void onto(const Surface &s);  // draws there from now on, on all of it
void clear(bool colour, bool depth, float far = 0);  // far: the depth of nothing at all, 0 in a picture (see mPersp), 1 in a shadow map
void copy(const Surface &from, const Surface &to, bool depth);  // also makes one sample of several
void window(int x, int y, int w, int h);                        // draws and clears inside this rectangle only, counted from below, until anywhere()
void anywhere();

// ---- how to draw -----------------------------------------------------------------
enum Blend : uint8_t {
  SOLID,   // covers
  CUT,     // covers, and leaves alpha 0
  LAYER,   // colour already times alpha, alpha adds up
  GLASS,   // colour times alpha; dims the alpha below
  SMOKE,   // colour already times alpha; dims the alpha below
  MIRROR,  // adds colour times the alpha below, which stays
  LIGHT,   // adds; alpha stays
  EASE,    // colour times alpha; alpha stays
  GLOW,    // adds, alpha too
  INK,     // colour times alpha, alpha too
  PLAN     // colour times alpha, alpha adds up
};
struct State {
  Blend blend = SOLID;
  bool depth = false, write = false;                                      // hidden by what is nearer (the larger depth, for a caster the smaller); hides what comes later
  enum Sides : uint8_t { BOTH, FRONT, FRONT_MIRRORED } sides = BOTH;      // which sides of a triangle are drawn
  bool caster = false, clip = false, alphaCover = false;                  // caster: pushed back a little, for shadow maps; clip: gl_ClipDistance[0]
  uint8_t samples = 15;                                                   // which of a pixel's four samples are drawn
};
void state(const State &s);  // all of it, every time: nothing is left over from whoever drew before
void vertices(const Layout &l, const Buffer &v, const Buffer *index = nullptr, const Buffer *instances = nullptr);
void draw(int first, int n);
void drawMany(const int *first, const int *n, int k);
void drawIndexed(uint32_t first, int n, int instances = 1, int from = 0);  // from: the first instance
void drawBare(int n);                                                      // corners without any data: the shader knows them by number
void readOwn();  // before a pass that reads the very pixels it paints on

// ---- the rest ----------------------------------------------------------------------
void flush();
void finish();  // waits until all is drawn
// How long the card needs for what lies between start and stop. The answer comes some pictures later.
struct Stopwatch {
  uint32_t id = 0;
  bool runs = false;
  void start();
  void stop();
  bool read(float &ms);  // false: not known yet
};
}  // namespace dev
using dev::Prog;
