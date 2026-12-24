#include "paint/ui.h"

#include <cairo.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "paint/canvas.h"
#include "render/gpu.h"
#include "render/renderer.h"

void UI::init() {
  const int N = 2048;
  Canvas g(N, N);
  g.ink({1, 1, 1});
  const char *names[] = {F_COND, F_MARK, F_VCR};
  int cx = 4, cy = 4, row = 0;
  for (int f = 0; f < T_COUNT; f++) {
    const Type &ft = Type::get(names[f]);
    cap[f] = ft.cap;
    for (int c = 32; c < 127; c++) {
      const Type::Letter &q = ft.of(c);
      int w = (int)ceilf(q.w * BAKE) + 6, h = (int)ceilf(q.h * BAKE) + 6;
      if (cx + w + 4 > N) {
        cx = 4;
        cy += row + 4;
        row = 0;
      }
      cairo_new_path(g.c);
      g.letter(q, BAKE, cx + 3 - q.x * BAKE, cy + 3 - q.y * BAKE);
      g.fill();
      gl[f][c - 32] = {(float)cx / N, (float)(N - cy - h) / N, (float)(cx + w) / N, (float)(N - cy) / N, w / BAKE, h / BAKE, q.x - 3 / BAKE, q.y - 3 / BAKE,
                       q.adv};
      cx += w + 4;
      row = std::max(row, h);
    }
  }
  words();
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  R.font = makeTex(N, N, GL_R8, GL_RED, GL_UNSIGNED_BYTE, g.grey().data());
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
}

void UI::words() {
  const int N = 2048, M = 1024;
  Canvas g(N, M);
  Paint p{&g, (float)N, (float)M};
  static const char *line[] = {"SUBWAY FARE STAYS AT $1.50 ... CITY PLANTS 10,000 TREES ... FERRIES ADD LATE BOATS ... CAB STRIKE CALLED OFF ... ",
                               "RAIN BY EVENING, CLEARING LATE ... PALISADE HEIGHTS BEATS THE NETS ... STREET FAIR ON W 47 ST ... ",
                               "HUDSON BRIDGE: 10 MIN DELAY ... 7 AV: SLOW ... 10 AV: CLEAR ... TUNNEL: DON'T ASK ... EXPECT HORNS ... ",
                               "ACME 41.20 +0.85   HUMM 18.02 +1.10   TELLO 7.41 -0.33   KROM 22.90 +0.05   ZAP 63.75 -1.40   MTRX 9.88 +0.21   "};
  for (int i = 0; i < 4; i++) p.text(line[i], F_HELV, 52, 2, M - 32 - i * 64.f, 0xffffff, 2044, -1);
  static const char *word[] = {"ZAP COLA",    "HUMM",       "STRYDE", "TELLO",     "CALL ME",      "CITY NEWS 9", "THIS FRIDAY",
                               "NIGHT TRAIN", "BANDIT 427", "NOIR",   "BIG BOB'S", "MIDTOWN LIVE", "GAMEBOX"},
                    *face[] = {F_BRUSH, F_HELV, F_FUTURA, F_HELV, F_FUTURA, F_COND, F_COPPER, F_IMPACT, F_IMPACT, F_COPPER, F_ROCK, F_COND, F_COND};
  for (int i = 0; i < 13; i++) p.text(word[i], face[i], 96, 256 + (i % 4) * 512.f, M - 256 - 64 - (i / 4) * 128.f, 0xffffff, 460);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  R.words = makeTex(N, M, GL_R8, GL_RED, GL_UNSIGNED_BYTE, g.grey().data());
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  mips();
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 3);
}

void UI::quad(vec2 a, vec2 b, vec2 c, vec2 d, vec4 t, vec4 ca, vec4 cb) {
  V v[4] = {{a.x, a.y, t.x, t.y, ca.x, ca.y, ca.z, ca.w},
            {b.x, b.y, t.z, t.y, ca.x, ca.y, ca.z, ca.w},
            {c.x, c.y, t.z, t.w, cb.x, cb.y, cb.z, cb.w},
            {d.x, d.y, t.x, t.w, cb.x, cb.y, cb.z, cb.w}};
  for (int i : {0, 1, 2, 0, 2, 3}) vb.push_back(v[i]);
}

void UI::line(vec2 a, vec2 b, float t, vec4 c) {
  vec2 d = norm(b - a), n{-d.y * t * .5f, d.x * t * .5f};
  quad(a + n, b + n, b - n, a - n, {-1, -1, -1, -1}, c, c);
}

float UI::width(Font f, float sz, const std::string &s, float track) {
  float x = 0;
  for (char ch : s) {
    int c = (uint8_t)ch;
    if (c < 32 || c > 126) c = '?';
    x += (gl[f][c - 32].adv + track) * sz;
  }
  return x;
}

void UI::text(Font f, float sz, float x, float y, vec4 col, const std::string &s, int align, float slant, float track) {
  if (align >= 0) x -= width(f, sz, s, track) * (align ? 1.f : .5f);
  float base = y + cap[f] * sz * .5f;
  for (char ch : s) {
    int c = (uint8_t)ch;
    if (c < 32 || c > 126) c = '?';
    const Glyph &g = gl[f][c - 32];
    float x0 = x + g.ox * sz, y1 = base - g.oy * sz, y0 = y1 - g.h * sz, w = g.w * sz, s0 = slant * (base - y0), s1 = slant * (base - y1);
    quad({x0 + s0, y0}, {x0 + w + s0, y0}, {x0 + w + s1, y1}, {x0 + s1, y1}, {g.u0, g.v0, g.u1, g.v1}, col, col);
    x += (g.adv + track) * sz;
  }
}

void UI::outlined(Font f, float sz, float x, float y, vec4 col, const std::string &s, int align, float slant, float t, vec4 oc) {
  oc.w *= col.w;
  for (int i = 0; i < 8; i++) {
    float a = TAU * i / 8;
    text(f, sz, x + cosf(a) * t, y + sinf(a) * t + t * .6f, oc, s, align, slant);
  }
  text(f, sz, x, y, col, s, align, slant);
}

void UI::begin(int pw, int ph) {
  vb.clear();
  H = 720;
  W = H * pw / std::max(1, ph);
}

void UI::flush(GLuint fb, int pw, int ph) {
  glBindFramebuffer(GL_FRAMEBUFFER, fb);
  glViewport(0, 0, pw, ph);
  glDisable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);  // the window stays opaque: Wayland would show the desktop through it
  R.ui.use();
  R.ui.v2("uScr", W, H);
  Renderer::tex(TU_A, GL_TEXTURE_2D, R.font);
  glBindVertexArray(R.uiVao);
  glBindBuffer(GL_ARRAY_BUFFER, R.uiVb);
  glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STREAM_DRAW);
  glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vb.size());
  glDisable(GL_BLEND);
}
