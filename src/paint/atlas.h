// The picture sheet that all signs, labels and posters of the city are painted into while the game starts.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

#include "core/math.h"
#include "paint/canvas.h"

struct Atlas {  // pages of a texture array. A UV's page is the whole part of its u, so any mesh can use any page
  static const int N = 2048;
  static constexpr size_t BYTES = (size_t)N * N * 4;
  std::vector<uint8_t *> page;
  std::vector<std::unique_ptr<Canvas>> ctx;
  int cx = 4, cy = 4, rowH = 0;
  void turn();
  void begin() { turn(); }
  // Paints a w x h pixel picture (at most 2040 each way) and returns its UVs as (left, bottom, right, top). Similar heights in a row pack best.
  vec4 add(int w, int h, const std::function<void(Paint &)> &fn);
  void finish();
};
inline Atlas gAtlas;
