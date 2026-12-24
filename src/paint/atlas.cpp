#include "paint/atlas.h"

#include <cairo.h>

#include <sys/mman.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "render/gl.h"
#include "render/renderer.h"

void Atlas::turn() {
  page.push_back((uint8_t *)mmap(nullptr, BYTES, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0));
  if (page.back() == MAP_FAILED) {
    fprintf(stderr, "No memory for the signs.\n");
    exit(1);
  }
  ctx.push_back(std::make_unique<Canvas>(N, N, page.back()));
  cx = cy = 4;
  rowH = 0;
}

vec4 Atlas::add(int w, int h, const std::function<void(Paint &)> &fn) {
  if (cx + w + 4 > N) {
    cx = 4;
    cy += rowH + 8;
    rowH = 0;
  }
  if (cy + h + 4 > N) turn();
  Canvas &g = *ctx.back();
  float pg = (float)page.size() - 1;
  g.save();
  g.move(cx, cy);
  g.clip(0, 0, w, h);
  Paint p{&g, (float)w, (float)h};
  fn(p);
  g.restore();
  float o = .5f;
  vec4 r{pg + (cx + o) / N, (N - cy - o) / N, pg + (cx + w - o) / N, (N - cy - h + o) / N};
  cx += w + 8;
  rowH = std::max(rowH, h);
  return r;
}

void Atlas::finish() {
  glGenTextures(1, &R.atlas);
  glBindTexture(GL_TEXTURE_2D_ARRAY, R.atlas);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 5);
  for (int l = 0; l < 6; l++)
    glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_SRGB8_ALPHA8, N >> l, N >> l, (GLsizei)page.size(), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 nullptr);  // all sizes at once, and every page waited for: else the driver keeps two more copies of the lot, 400 MB
  for (size_t k = 0; k < page.size(); k++) {
    uint8_t *px = page[k];
    cairo_surface_flush(ctx[k]->s);
    for (size_t i = 0; i < BYTES; i += 4) {
      int a = px[i + 3];
      if (a && a < 255)
        for (int c = 0; c < 3; c++) px[i + c] = (uint8_t)std::min(255, px[i + c] * 255 / a);
    }
    glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, (GLint)k, N, N, 1, GL_BGRA, GL_UNSIGNED_BYTE, px);
    glFinish();
    ctx[k].reset();
    munmap(px, BYTES);
  }  // from the system and back to it: freed the usual way these pages would stay with the program
  glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 16);
  page.clear();
  ctx.clear();
  page.shrink_to_fit();
}
