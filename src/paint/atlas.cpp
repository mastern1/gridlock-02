#include "paint/atlas.h"

#include <cairo.h>

#include <sys/mman.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "render/device.h"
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
  dev::TexInfo t{N, N, dev::SRGBA8, (int)page.size(), 6};
  t.sharp = 16;
  R.atlas = dev::makeTexture(t);  // all sizes at once, and every page waited for: else the driver keeps two more copies of the lot, 400 MB
  for (size_t k = 0; k < page.size(); k++) {
    uint8_t *px = page[k];
    cairo_surface_flush(ctx[k]->s);
    for (size_t i = 0; i < BYTES; i += 4) {
      int a = px[i + 3];
      if (a && a < 255)
        for (int c = 0; c < 3; c++) px[i + c] = (uint8_t)std::min(255, px[i + c] * 255 / a);
    }
    dev::writeTexture(R.atlas, N, N, px, 0, (int)k, true);
    dev::finish();
    ctx[k].reset();
    munmap(px, BYTES);
  }  // from the system and back to it: freed the usual way these pages would stay with the program
  dev::makeLevels(R.atlas);
  page.clear();
  ctx.clear();
  page.shrink_to_fit();
}
