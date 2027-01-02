// People on the graphics card: the processor only says which pieces a body has and where its rings and bones are; the card works out the corners from that,
// once per picture, and every pass draws them like any other mesh.
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

#include "core/math.h"
#include "render/device.h"
#include "render/gpu.h"
#include "render/mesh.h"

struct Bodies {
  struct Ring {
    vec3 c;
    float f;
    vec3 a;
    float k;
    vec3 b;
    float sq;
    uint32_t col, mat;
    float down, spare;
  };  // one ring of a tube of cloth or skin, as in Sec (characters/person.cpp). down: how far along the tube it lies
  struct Tube {
    int n, seg, cap0, cap1;       // rings, corners around, ends: 0 open, 1 flat, 2 hollow
    float round;                  // how long the way around is
    uint32_t dark0, dark1;        // the colours of the ends
    int lap;                      // so many rings are kept off the thighs:
    float lr, ll;                 // their radius and length,
    vec3 la[2], ld[2];            // where they begin and where they go
  };
  struct Paint {
    vec3 col;
    uint32_t mat;
  };
  GpuMesh mesh;
  int shown = 0, hidden = 0;  // how many people were asked for, and how many of them stand behind buildings
  Mesh *twin = nullptr;  // for tests: whoever adds a piece here also puts the same piece, made by the processor, there

  void begin();
  void stamp(const Mesh &t, const mat4 &X, const Paint *pal, int slots, float bend);  // a rigid piece; bend: how far the toes of a shoe are turned up
  void tube(const Tube &t, const Ring *r);
  // A skin on bones. corners: n of 32 bytes as in characters/hero_body.cpp, kept from the first time on; bones: twelve numbers each; hand: which two they are.
  void skin(const void *corners, size_t n, const std::vector<uint32_t> &order, const float *bones, int count, const float *grip, const int *hand);
  void reach(vec3 p, float r);  // the mesh goes at least so far around p
  void make();                  // before the first pass

 private:
  struct Shape {
    uint32_t at, n, first, count;
  };  // where the corners of a piece that never changes lie in fixed, and its triangles in order
  std::vector<uint32_t> fixed, order, data, work, link;
  std::map<const void *, Shape> known;
  std::map<uint32_t, Shape> knit;  // the triangles of tubes, by their numbers of rings and corners
  std::map<int, uint32_t> round;   // the points of a circle, by how many
  bool grown = false;
  uint32_t corners = 0, count = 0;
  vec3 lo, hi;
  dev::Buffer fixedB, orderB, dataB, workB, linkB;
  dev::Prog shape, join;
  void piece(const Shape &s, uint32_t from, uint32_t n);
};
