#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "render/device.h"
#include "render/gl.h"

namespace dev {
// ---- textures ----------------------------------------------------------------
struct Gl {
  GLenum store, order, type;
};
static Gl glOf(Format f) {
  switch (f) {
    case R8: return {GL_R8, GL_RED, GL_UNSIGNED_BYTE};
    case RG8: return {GL_RG8, GL_RG, GL_UNSIGNED_BYTE};
    case RGBA8: return {GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE};
    case SRGBA8: return {GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE};
    case RGBA16: return {GL_RGBA16, GL_RGBA, GL_UNSIGNED_SHORT};
    case RG16F: return {GL_RG16F, GL_RG, GL_FLOAT};
    case RGBA16F: return {GL_RGBA16F, GL_RGBA, GL_FLOAT};
    case R32F: return {GL_R32F, GL_RED, GL_FLOAT};
    case RGBA32F: return {GL_RGBA32F, GL_RGBA, GL_FLOAT};
    case RGBA16UI: return {GL_RGBA16UI, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT};
    case R11G11B10F: return {GL_R11F_G11F_B10F, GL_RGB, GL_FLOAT};
    case DEPTH24: return {GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT};
    case DEPTH32F: break;
  }
  return {GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT};
}

Texture makeTexture(const TexInfo &t, const void *px) {
  Texture o;
  o.fmt = t.fmt;
  o.drawOnly = t.drawOnly;
  const GLenum store = glOf(t.fmt).store;
  if (t.drawOnly) {
    glCreateRenderbuffers(1, &o.id);
    glNamedRenderbufferStorageMultisample(o.id, t.samples, store, t.w, t.h);
    return o;
  }
  if (t.samples > 1) {
    glCreateTextures(GL_TEXTURE_2D_MULTISAMPLE, 1, &o.id);
    glTextureStorage2DMultisample(o.id, t.samples, store, t.w, t.h, GL_TRUE);
    return o;
  }
  const int levels = std::min(t.levels, 1 + (int)std::log2((float)std::max(t.w, t.h)));
  glCreateTextures(t.layers ? GL_TEXTURE_2D_ARRAY : GL_TEXTURE_2D, 1, &o.id);
  if (t.layers)
    glTextureStorage3D(o.id, levels, store, t.w, t.h, t.layers);
  else
    glTextureStorage2D(o.id, levels, store, t.w, t.h);
  const GLint far = levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : t.smooth ? GL_LINEAR : GL_NEAREST, wrap = t.repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
  glTextureParameteri(o.id, GL_TEXTURE_MIN_FILTER, far);
  glTextureParameteri(o.id, GL_TEXTURE_MAG_FILTER, t.smooth ? GL_LINEAR : GL_NEAREST);
  glTextureParameteri(o.id, GL_TEXTURE_WRAP_S, wrap);
  glTextureParameteri(o.id, GL_TEXTURE_WRAP_T, wrap);
  if (t.sharp > 1) glTextureParameterf(o.id, GL_TEXTURE_MAX_ANISOTROPY_EXT, t.sharp);
  if (t.compare) {
    glTextureParameteri(o.id, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTextureParameteri(o.id, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
  }
  if (px) writeTexture(o, t.w, t.h, px);
  return o;
}

void writeTexture(const Texture &t, int w, int h, const void *px, int level, int layer, bool bgra) {
  const Gl g = glOf(t.fmt);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  if (layer < 0)
    glTextureSubImage2D(t.id, level, 0, 0, w, h, bgra ? GL_BGRA : g.order, g.type, px);
  else
    glTextureSubImage3D(t.id, level, 0, 0, layer, w, h, 1, bgra ? GL_BGRA : g.order, g.type, px);
}

void makeLevels(const Texture &t) { glGenerateTextureMipmap(t.id); }

void freeTexture(Texture &t) {
  if (t.id && t.drawOnly)
    glDeleteRenderbuffers(1, &t.id);
  else if (t.id)
    glDeleteTextures(1, &t.id);
  t.id = 0;
}

void texture(int unit, const Texture &t) { glBindTextureUnit((GLuint)unit, t.id); }

void noTexture(int unit) { glBindTextureUnit((GLuint)unit, 0); }

// ---- buffers and what is in them ---------------------------------------------
static struct {
  GLuint layout, v, index, inst, prog;
} now_;  // what is bound: asking the driver again costs time

void writeBuffer(Buffer &b, const void *p, size_t bytes, bool often) {
  if (!b.id) glCreateBuffers(1, &b.id);
  glNamedBufferData(b.id, (GLsizeiptr)bytes, p, often ? GL_STREAM_DRAW : GL_STATIC_DRAW);
  b.room = bytes;
}

void reserve(Buffer &b, size_t bytes) {
  if (b.id && b.room >= bytes) return;
  if (!b.id) glCreateBuffers(1, &b.id);
  b.room = bytes + bytes / 2;
  glNamedBufferData(b.id, (GLsizeiptr)b.room, nullptr, GL_DYNAMIC_COPY);
}

void freeBuffer(Buffer &b) {
  if (b.id) glDeleteBuffers(1, &b.id);
  if (now_.v == b.id) now_.v = 0;
  if (now_.index == b.id) now_.index = 0;
  if (now_.inst == b.id) now_.inst = 0;  // the next one may get the same number
  b = Buffer();
}

void uniforms(const Buffer &b) { glBindBufferBase(GL_UNIFORM_BUFFER, 0, b.id); }

Layout makeLayout(std::initializer_list<Attr> a, int stride, int each) {
  Layout l;
  l.stride = stride;
  l.each = each;
  glCreateVertexArrays(1, &l.id);
  for (auto &q : a) {
    glEnableVertexArrayAttrib(l.id, q.at);
    glVertexArrayAttribFormat(l.id, q.at, q.n, q.kind == F32 ? GL_FLOAT : q.kind == U8 ? GL_UNSIGNED_BYTE : GL_INT_2_10_10_10_REV, q.kind != F32, q.off);
    glVertexArrayAttribBinding(l.id, q.at, q.perInstance);
  }
  if (each) glVertexArrayBindingDivisor(l.id, 1, 1);
  return l;
}

// ---- shaders -------------------------------------------------------------------
int Prog::u(const char *n) {
  for (auto &l : loc)
    if (l.first == n) return l.second;
  const int g = glGetUniformLocation(id, n);
  loc.push_back({n, g});
  return g;
}
void Prog::use() const {
  if (now_.prog != id) glUseProgram(now_.prog = id);
}
void Prog::f(const char *n, float a) { glProgramUniform1f(id, u(n), a); }
void Prog::i(const char *n, int a) { glProgramUniform1i(id, u(n), a); }
void Prog::v2(const char *n, float a, float b) { glProgramUniform2f(id, u(n), a, b); }
void Prog::v3(const char *n, vec3 a) { glProgramUniform3f(id, u(n), a.x, a.y, a.z); }
void Prog::v4(const char *n, const vec4 *a, int count) { glProgramUniform4fv(id, u(n), count, &a->x); }
void Prog::m(const char *n, const mat4 &a) { glProgramUniformMatrix4fv(id, u(n), 1, GL_FALSE, a.m); }

static GLuint stage(GLenum t, const char *name, const std::vector<const char *> &part) {
  const GLuint s = glCreateShader(t);
  std::vector<const char *> p{"#version 450 core\n"};
  p.insert(p.end(), part.begin(), part.end());
  glShaderSource(s, (GLsizei)p.size(), p.data(), nullptr);
  glCompileShader(s);
  GLint ok;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetShaderInfoLog(s, sizeof log, nullptr, log);
    fprintf(stderr, "shader %s failed:\n%s\n", name, log);
    exit(1);
  }
  return s;
}

static void link(GLuint p, const char *name) {
  glLinkProgram(p);
  GLint ok;
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (ok) return;
  char log[4096];
  glGetProgramInfoLog(p, sizeof log, nullptr, log);
  fprintf(stderr, "link %s failed:\n%s\n", name, log);
  exit(1);
}

Prog makeProg(const char *name, const std::vector<const char *> &vs, const std::vector<const char *> &fs, const std::vector<std::pair<const char *, int>> &unit) {
  Prog p;
  p.id = glCreateProgram();
  const GLuint a = stage(GL_VERTEX_SHADER, name, vs), b = stage(GL_FRAGMENT_SHADER, name, fs);
  glAttachShader(p.id, a);
  glAttachShader(p.id, b);
  link(p.id, name);
  glDeleteShader(a);
  glDeleteShader(b);
  const GLuint k = glGetUniformBlockIndex(p.id, "Frame");
  if (k != GL_INVALID_INDEX) glUniformBlockBinding(p.id, k, 0);
  for (auto &q : unit)
    if (const GLint l = glGetUniformLocation(p.id, q.first); l >= 0) glProgramUniform1i(p.id, l, q.second);
  return p;
}

Prog makeCompute(const char *name, const std::vector<const char *> &cs) {
  Prog p;
  p.id = glCreateProgram();
  const GLuint a = stage(GL_COMPUTE_SHADER, name, cs);
  glAttachShader(p.id, a);
  link(p.id, name);
  glDeleteShader(a);
  return p;
}

void storage(int place, const Buffer &b) { glBindBufferBase(GL_SHADER_STORAGE_BUFFER, (GLuint)place, b.id); }

void compute(int groups) { glDispatchCompute((GLuint)groups, 1, 1); }

void computed() { glMemoryBarrier(GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT | GL_ELEMENT_ARRAY_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT); }

void computing() { glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT); }

// ---- where to draw ---------------------------------------------------------------
Surface makeSurface(int w, int h, const Texture *colour, const Texture *depth, int layer) {
  Surface s;
  s.w = w;
  s.h = h;
  glCreateFramebuffers(1, &s.id);
  auto put = [&](GLenum where, const Texture *t) {
    if (!t) return;
    if (t->drawOnly)
      glNamedFramebufferRenderbuffer(s.id, where, GL_RENDERBUFFER, t->id);
    else if (layer >= 0)
      glNamedFramebufferTextureLayer(s.id, where, t->id, 0, layer);
    else
      glNamedFramebufferTexture(s.id, where, t->id, 0);
  };
  put(GL_COLOR_ATTACHMENT0, colour);
  put(GL_DEPTH_ATTACHMENT, depth);
  if (!colour) {
    glNamedFramebufferDrawBuffer(s.id, GL_NONE);
    glNamedFramebufferReadBuffer(s.id, GL_NONE);
  }
  return s;
}

void freeSurface(Surface &s) {
  if (s.id) glDeleteFramebuffers(1, &s.id);
  s = Surface();
}

void onto(const Surface &s) {
  glBindFramebuffer(GL_FRAMEBUFFER, s.id);
  glViewport(0, 0, s.w, s.h);
}

static State had;
static bool any = false;

void clear(bool colour, bool depth, float far) {
  if (depth && any && !had.write) glDepthMask(GL_TRUE), had.write = true;
  glClearColor(0, 0, 0, 0);
  if (depth) glClearDepthf(far);
  glClear((colour ? GL_COLOR_BUFFER_BIT : 0u) | (depth ? GL_DEPTH_BUFFER_BIT : 0u));
}

void copy(const Surface &a, const Surface &b, bool depth) {
  glBlitNamedFramebuffer(a.id, b.id, 0, 0, a.w, a.h, 0, 0, b.w, b.h, depth ? GL_DEPTH_BUFFER_BIT : GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

void window(int x, int y, int w, int h) {
  glEnable(GL_SCISSOR_TEST);
  glScissor(x, y, w, h);
}

void anywhere() { glDisable(GL_SCISSOR_TEST); }

// ---- how to draw -----------------------------------------------------------------
static void flag(GLenum what, bool on) { on ? glEnable(what) : glDisable(what); }

void state(const State &s) {
  static const GLenum F[][4] = {
      {GL_ONE, GL_ZERO, GL_ONE, GL_ZERO},                                        // SOLID
      {GL_ONE, GL_ZERO, GL_ZERO, GL_ZERO},                                       // CUT
      {GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA},          // LAYER
      {GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA},   // GLASS
      {GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA},         // SMOKE
      {GL_DST_ALPHA, GL_ONE, GL_ZERO, GL_ONE},                                   // MIRROR
      {GL_ONE, GL_ONE, GL_ZERO, GL_ONE},                                         // LIGHT
      {GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE},                   // EASE
      {GL_ONE, GL_ONE, GL_ONE, GL_ONE},                                          // GLOW
      {GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA},  // INK
      {GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA},    // PLAN
  };
  const bool all = !any;
  if (all) {
    glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE);
    glPolygonOffset(1.6f, 2.f);
    any = true;
  }
  if (all || s.blend != had.blend) {
    flag(GL_BLEND, s.blend != SOLID);
    const GLenum *f = F[s.blend];
    if (s.blend != SOLID) glBlendFuncSeparate(f[0], f[1], f[2], f[3]);
  }
  if (all || s.depth != had.depth) flag(GL_DEPTH_TEST, s.depth);
  if (all || s.caster != had.caster) glDepthFunc(s.caster ? GL_LEQUAL : GL_GEQUAL);
  if (all || s.write != had.write) glDepthMask(s.write);
  if (all || s.sides != had.sides) {
    flag(GL_CULL_FACE, s.sides != State::BOTH);
    if (s.sides != State::BOTH) glFrontFace(s.sides == State::FRONT ? GL_CCW : GL_CW);
  }
  if (all || s.caster != had.caster) flag(GL_POLYGON_OFFSET_FILL, s.caster), flag(GL_DEPTH_CLAMP, s.caster);
  if (all || s.clip != had.clip) flag(GL_CLIP_DISTANCE0, s.clip);
  if (all || s.alphaCover != had.alphaCover) flag(GL_SAMPLE_ALPHA_TO_COVERAGE, s.alphaCover);
  if (all || s.samples != had.samples) {
    flag(GL_SAMPLE_MASK, s.samples != 15);
    if (s.samples != 15) glSampleMaski(0, s.samples);
  }
  had = s;
}

void vertices(const Layout &l, const Buffer &v, const Buffer *index, const Buffer *inst) {
  if (now_.layout != l.id) {
    glBindVertexArray(now_.layout = l.id);
    now_.v = now_.index = now_.inst = 0;
  }
  if (now_.v != v.id) glBindVertexBuffer(0, now_.v = v.id, 0, l.stride);
  if (index && now_.index != index->id) glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, now_.index = index->id);
  if (inst && now_.inst != inst->id) glBindVertexBuffer(1, now_.inst = inst->id, 0, l.each);
}

void draw(int first, int n) { glDrawArrays(GL_TRIANGLES, first, n); }

void drawMany(const int *first, const int *n, int k) { glMultiDrawArrays(GL_TRIANGLES, first, n, k); }

void drawIndexed(uint32_t first, int n, int instances, int from) {
  glDrawElementsInstancedBaseInstance(GL_TRIANGLES, n, GL_UNSIGNED_INT, (void *)((size_t)first * 4), instances, (GLuint)from);
}

void drawBare(int n) {
  static GLuint none = 0;
  if (!none) glCreateVertexArrays(1, &none);
  if (now_.layout != none) glBindVertexArray(now_.layout = none);
  glDrawArrays(GL_TRIANGLES, 0, n);
}

void readOwn() { glTextureBarrier(); }

// ---- the rest ----------------------------------------------------------------------
void flush() { glFlush(); }

void finish() { glFinish(); }

void Stopwatch::start() {
  if (!id) glCreateQueries(GL_TIME_ELAPSED, 1, &id);
  glBeginQuery(GL_TIME_ELAPSED, id);
}

void Stopwatch::stop() {
  glEndQuery(GL_TIME_ELAPSED);
  runs = true;
}

bool Stopwatch::read(float &ms) {
  if (!runs) return false;
  GLint ok = 0;
  glGetQueryObjectiv(id, GL_QUERY_RESULT_AVAILABLE, &ok);
  if (!ok) return false;
  GLuint64 ns = 0;
  glGetQueryObjectui64v(id, GL_QUERY_RESULT, &ns);
  ms = (float)ns * 1e-6f;
  return true;
}
}  // namespace dev
