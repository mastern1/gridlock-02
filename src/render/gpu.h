// Shader programs, meshes and render targets in graphics memory.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "core/math.h"
#include "render/gl.h"
#include "render/mesh.h"

struct Prog {
  GLuint id = 0;
  std::vector<std::pair<std::string, GLint>> loc;
  GLint u(const char *n);
  void use() { glUseProgram(id); }
  void f(const char *n, float a) { glUniform1f(u(n), a); }
  void i(const char *n, int a) { glUniform1i(u(n), a); }
  void v2(const char *n, float a, float b) { glUniform2f(u(n), a, b); }
  void v3(const char *n, vec3 a) { glUniform3f(u(n), a.x, a.y, a.z); }
  void m(const char *n, const mat4 &a) { glUniformMatrix4fv(u(n), 1, GL_FALSE, a.m); }
};
// Every sampler keeps one texture unit for good, so a pass only binds what changes.
enum Unit { TU_NOISE, TU_ATLAS, TU_REFL, TU_SHADOW, TU_WEAR, TU_LDAT, TU_LIDX, TU_WAVE, TU_WORDS, TU_DEF, TU_A, TU_B, TU_C, TU_D, TU_E, TU_LEAF, TU_METER, TU_SURF, TU_SURFN };
Prog makeProg(const char *name, const char *vs, const char *fs, const std::string &defs = "", bool vsCommon = false, bool fsCommon = true);

// Side planes of a view volume; meshes are skipped chunk by chunk when they fall outside.
struct Cull {
  vec4 p[5];
  int n;
  Cull(const mat4 &a, bool persp);  // shadow volumes only use the four sides (casters may sit nearer the sun)
  bool out(vec3 c, vec3 h) const;
  bool out(vec3 c, float r) const;
};

// What tall walls hide: a small picture of 1 / distance, drawn on the CPU from the big walls nearest the camera. Whatever lies wholly behind it is never sent
// to the GPU.
struct Veil {
  static const int VW = 320, VH = 192, BK = 8;
  std::vector<float> z, lo;
  mat4 M;  // z: per pixel; lo: smallest value of each 8 x 8 block
  void begin(const mat4 &vp);
  vec4 clip(vec3 p) const;
  static vec3 pixel(vec4 c);
  void wall(const vec3 *p);
  void finish();
  bool hides(vec3 c, vec3 h) const;
};

// Families of materials, one shader each. Ground never casts shadows; panes are blended last.
enum Fam : uint8_t { FM_BASE, FM_GROUND, FM_WALL, FM_RICH, FM_CUT, FM_PANE, FM_N };
struct GVtx {
  vec3 p;
  uint32_t n;
  vec2 uv;
  uint8_t c[4], m[4];
};  // what the GPU gets: 32 bytes, normal in 10 bits an axis
inline const int LODS = 4;
inline const float LOD_SIZE[LODS] = {0, .06f, .15f, .4f};  // levels of detail: parts below this size in metres are gone and points closer than it are merged
struct Chunk {
  vec3 c, h;
  uint32_t first[LODS], n[LODS];
  Fam fam;
};  // centre, half size, index range of each level
struct Cooked {
  std::vector<GVtx> v;
  std::vector<uint32_t> i;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  vec3 lo, hi;
};  // a mesh sorted for the GPU, and the corners of its biggest walls; made on any thread
// Sorts triangles by family and cell, turns them to face along their normals, and adds the coarser levels, which use the same vertices. grain: cell size in
// metres, 0 for a single cell; lod: false for meshes that are rebuilt every frame.
Cooked cook(const Mesh &m, float grain, bool lod = true);
struct InstV {
  float m[12];
  float tint[4];
  float def, pad[3];
};  // one instance as the vertex shader reads it
struct GpuMesh {
  GLuint vao = 0, vb = 0, ib = 0;
  mutable GLuint vaoI = 0;
  GLsizei n = 0;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  vec3 c, h;  // vaoI: the same buffers with per-instance attributes; wall: big walls, three corners each; c, h: bounds
  void layout(GLuint &a) const;
  void commit(const Cooked &m, bool dyn = false);  // GL thread only
  void upload(const Mesh &m, bool dyn = false);    // small things that move or repeat; tiles are cooked with a grain
  void free();
  // Draws k instances of one family, whose data starts at byte `at` of the instance buffer.
  void instances(GLuint ivb, size_t at, int k, int fam, int lod) const;
};

struct Target {
  GLuint fb = 0, tex = 0, depth = 0;
  int w = 0, h = 0;
};
GLuint makeTex(int w, int h, GLenum ifmt, GLenum fmt, GLenum type, const void *px, bool lin = true, GLenum wrap = GL_CLAMP_TO_EDGE);
inline void mips() {
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8);
}
