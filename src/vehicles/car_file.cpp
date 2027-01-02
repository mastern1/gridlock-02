#include "vehicles/car_file.h"

#include <cstdio>
#include <cstring>

struct ModelFile {
  const char *name;
  const unsigned char *data;
  unsigned size;
};
extern const ModelFile MODEL_FILES[];
extern const int MODEL_FILE_N;

namespace {
enum Slot : uint8_t { SL_BODY, SL_PART, SL_PANE, SL_DPANE, SL_LIT, SL_WHEEL, SL_PIVOT };
struct Head {
  uint8_t level, slot, index, none;
  uint32_t verts, tris;
};
struct Packed {
  int16_t p[3];
  int8_t n[3];
  uint8_t c[3], m[4];
};  // as written by art/export.py
static_assert(sizeof(Head) == 12 && sizeof(Packed) == 16, "must match the file");

struct Reader {
  const unsigned char *at, *end;
  bool take(void *to, size_t n) {
    if ((size_t)(end - at) < n) return false;
    if (n) memcpy(to, at, n);
    at += n;
    return true;
  }
};

bool readMesh(Reader &r, const Head &h, Mesh &o) {
  if ((size_t)(r.end - r.at) / sizeof(Packed) < h.verts) return false;
  for (uint32_t i = 0; i < h.verts; i++) {
    Packed a;
    r.take(&a, sizeof a);
    Vtx v;
    v.p = vec3{(float)a.p[0], (float)a.p[1], (float)a.p[2]} * 1e-4f;
    v.n = vec3{(float)a.n[0], (float)a.n[1], (float)a.n[2]} * (1 / 127.f);
    v.uv = {v.p.x, v.p.y};
    for (int k = 0; k < 3; k++) v.c[k] = a.c[k];
    v.c[3] = 255;
    memcpy(v.m, a.m, 4);
    o.v.push_back(v);
  }
  if ((size_t)(r.end - r.at) / 12 < h.tris) return false;
  o.i.resize((size_t)h.tris * 3);
  r.take(o.i.data(), o.i.size() * 4);
  for (uint32_t i : o.i)
    if (i >= h.verts) return false;
  return true;
}

bool read(Reader r, CarModel m[2], Mesh wheel[3]) {
  char id[4];
  uint32_t n;
  if (!r.take(id, 4) || memcmp(id, "CAR1", 4) || !r.take(&n, 4)) return false;
  while (n--) {
    Head h;
    Mesh a;
    if (!r.take(&h, sizeof h) || h.level > 1 || !readMesh(r, h, a)) return false;
    CarModel &o = m[h.level];
    if (h.slot == SL_BODY)
      o.body = a;
    else if (h.slot == SL_PART && h.index < VP_N)
      o.part[h.index] = a;
    else if (h.slot == SL_PANE && h.index < VP_N)
      o.pane[h.index] = a;
    else if (h.slot == SL_DPANE && h.index < 4)
      o.dpane[h.index] = a;
    else if (h.slot == SL_LIT && h.index < LT_N)
      o.lit[h.index] = a;
    else if (h.slot == SL_WHEEL && h.index < 3)
      wheel[h.level ? 1 : h.index] = a;
    else if (h.slot == SL_PIVOT && h.index < VP_N && !a.v.empty())
      o.pivot[h.index] = a.v[0].p;
    else
      return false;
  }
  return r.at == r.end;
}
}  // namespace

bool loadCar(const char *name, CarModel &near, CarModel &light, Mesh wheel[3]) {
  for (int i = 0; i < MODEL_FILE_N; i++) {
    const ModelFile &f = MODEL_FILES[i];
    if (strcmp(f.name, name)) continue;
    CarModel m[2];
    Mesh w[3];
    if (!read({f.data, f.data + f.size}, m, w)) {
      fprintf(stderr, "model %s is damaged, using the built-in one\n", name);
      return false;
    }
    CarModel *old[2] = {&near, &light};
    for (int l = 0; l < 2; l++) {
      CarModel &a = m[l], &b = *old[l];
      b.body = a.body;
      for (int k = 0; k < VP_N; k++) b.part[k] = a.part[k], b.pane[k] = a.pane[k], b.pivot[k] = a.pivot[k];
      for (int k = 0; k < 4; k++) b.dpane[k] = a.dpane[k], b.livery[k].clear();
      for (int k = 0; k < LT_N; k++) b.lit[k] = a.lit[k];
      b.plateOn[0] = b.plateOn[1] = -2;  // its plates are part of the model
    }
    for (int k = 0; k < 3; k++) wheel[k] = w[k];
    return true;
  }
  return false;
}

const unsigned char *modelFile(const char *name, size_t &size) {
  for (int i = 0; i < MODEL_FILE_N; i++)
    if (!strcmp(MODEL_FILES[i].name, name)) return size = MODEL_FILES[i].size, MODEL_FILES[i].data;
  return nullptr;
}
