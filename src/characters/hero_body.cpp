#include "characters/hero_body.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "render/bodies.h"
#include "vehicles/car_file.h"

namespace {
// As written by art/hero_paint.py.
struct Corner {
  int16_t p[3];
  int8_t n[3];
  uint8_t layer;  // picture (17 + layer in assets/surfaces); 128: skin
  uint16_t uv[2];
  uint8_t b[4], w[4];
  int16_t cp[3];
  int8_t cn[3];  // place and normal with the hand closed
  uint8_t shade;
};
static_assert(sizeof(Corner) == 32, "must match the file");
enum { R_PELVIS, R_CHEST, R_NECK, R_HEAD, R_SHL, R_ELL, R_HAL, R_SHR, R_ELR, R_HAR, R_HIPL, R_KNL, R_ANL, R_HIPR, R_KNR, R_ANR, R_TOEL, R_TOER, R_PMR_L, R_PMR_R, R_N };
enum { B_PELVIS, B_SPINE, B_CHEST, B_NECK, B_HEAD, B_LEFT, B_CLAV = 0, B_UA, B_UB, B_FA, B_FB, B_HAND, B_TA, B_TB, B_SA, B_SB, B_FOOT, B_TOE, B_SIDE, B_N = B_LEFT + 2 * B_SIDE };

const float SHOULDER_IN = .034f, SHOULDER_DOWN = .016f, SHOULDER_AHEAD = .026f;  // his shoulders are narrower than those of the poses; elbows and hands stay where the pose has them
struct Bone {
  vec3 x, y, z, p;
  float len = 1;  // y runs along the bone, len is how long it is
};
struct Mat34 {
  vec3 x, y, z, p;
};
struct Model {
  bool ok = false;
  Bone rest[B_N];
  std::vector<Corner> v[2];
  std::vector<uint32_t> i[2];
};

Bone axes(vec3 p, vec3 y, vec3 z, float along = 1) {  // y is kept, z made square to it
  Bone b;
  b.p = p;
  b.y = norm(y);
  vec3 q = projPlane(z, b.y);
  if (len(q) < 1e-4f) q = projPlane(fabsf(b.y.x) < .7f ? vec3{1, 0, 0} : vec3{0, 0, 1}, b.y);
  b.z = norm(q);
  b.x = cross(b.y, b.z);
  b.len = along;
  return b;
}
vec3 into(const Bone &b, vec3 v) { return {dot(v, b.x), dot(v, b.y), dot(v, b.z)}; }
vec3 out(const Bone &b, vec3 v) { return b.x * v.x + b.y * v.y + b.z * v.z; }
vec3 swing(vec3 a, vec3 b, vec3 v) {  // the shortest turn that takes direction a to b, applied to v
  const vec3 c = cross(a, b);
  const float d = dot(a, b);
  if (d < -.9995f) return -v;
  return v + cross(c, v) + cross(c, cross(c, v)) * (1 / (1 + d));
}

// Bones from the joints. rest: the model's own (null while those are worked out), to carry the twist of a straight limb over from there.
void pose(const Skel &s, const Bone *rest, Bone *o) {
  const vec3 *j = s.j;
  const vec3 hip = (j[J_HIPL] + j[J_HIPR]) * .5f, hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]);
  vec3 up = j[J_PELVIS] - hip;
  if (len(up) < .005f) up = j[J_CHEST] - j[J_PELVIS];
  o[B_PELVIS] = axes(hip, projPlane(norm(up), hr), hr);
  o[B_CHEST] = axes(j[J_CHEST], j[J_NECK] - j[J_CHEST], sr);
  o[B_SPINE] = axes(lerp(j[J_PELVIS], j[J_CHEST], .5f), j[J_CHEST] - j[J_PELVIS], hr + sr);
  const vec3 fw = norm(j[J_LOOK] - j[J_HEAD]), hu = norm(projPlane(norm(j[J_HEAD] - j[J_NECK]), fw)), rt = cross(fw, hu);
  o[B_HEAD] = axes(j[J_HEAD], hu, rt);
  o[B_NECK] = axes(j[J_NECK], j[J_HEAD] - j[J_NECK], sr + rt, len(j[J_HEAD] - j[J_NECK]));
  for (int q = 0; q < 2; q++) {
    Bone *b = o + B_LEFT + q * B_SIDE;
    const Bone *r = rest ? rest + B_LEFT + q * B_SIDE : nullptr;
    // a limb of two bones: the first follows its joint by the shortest turn, towards the hinge the plane of the bend takes over
    auto limb = [&](const Bone &root, const Bone *root0, int A, vec3 a, vec3 k, vec3 c, vec3 side) {
      const vec3 u = norm(k - a), f = norm(c - k), n = cross(u, f);
      vec3 z = side, h = n;
      if (r) {
        const vec3 u0 = into(*root0, r[A].y), z0 = into(*root0, r[A].z), h0 = into(*root0, r[A + 1].z), u1 = into(root, u);
        z = out(root, swing(u0, u1, z0));
        h = out(root, swing(u0, u1, h0));
        const float bend = len(n);
        const vec3 h1 = h;
        if (bend > .02f) h = norm(lerp(h, n / bend, smooth(.10f, .40f, bend)));
        // a leg that is turned far out or in turns as a whole in the hip: the trousers would be wrung in the middle of the thigh if the knee end turned alone
        if (A == B_TA) {
          const float turn = atan2f(dot(cross(h1, h), u), dot(h1, h));
          z = qrot(qaxis(u, turn * .55f * smooth(.35f, .9f, fabsf(turn))), z);
        }
      }
      b[A] = axes(a, u, z, len(k - a));
      b[A + 1] = axes(a, u, h, len(k - a));
      b[A + 2] = axes(k, f, b[A + 1].z, len(c - k));
    };
    vec3 sh = j[q ? J_SHR : J_SHL];
    if (rest) sh += sr * (q ? -SHOULDER_IN : SHOULDER_IN) - o[B_CHEST].y * SHOULDER_DOWN + o[B_CHEST].x * SHOULDER_AHEAD;
    const vec3 el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL];
    b[B_CLAV] = o[B_CHEST];
    b[B_CLAV].p = sh;
    limb(o[B_CHEST], rest ? rest + B_CHEST : nullptr, B_UA, sh, el, ha, o[B_CHEST].x);
    const vec3 fd = norm(ha - el);
    vec3 pm = j[q ? J_PMR : J_PML] - ha;
    if (len(pm) < .05f || len(pm) > .135f) pm = restPalm(fd, o[B_CHEST].x, o[B_CHEST].y, q);
    pm = norm(pm);
    b[B_FB] = axes(el, fd, pm, len(ha - el));
    vec3 hx = projPlane(fd, pm);
    if (len(hx) < .15f) hx = projPlane(-o[B_CHEST].y, pm);
    b[B_HAND] = axes(ha, hx, pm);
    const vec3 kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], so = j[q ? J_SOR : J_SOL], f = norm(j[q ? J_TOER : J_TOEL] - an);
    limb(o[B_PELVIS], rest ? rest + B_PELVIS : nullptr, B_TA, j[q ? J_HIPR : J_HIPL], kn, an, o[B_PELVIS].x);
    vec3 uf = an - so;
    if (len(uf) < .06f || len(uf) > .105f) uf = kn - an;
    uf = norm(projPlane(uf, f));
    const vec3 sd = cross(f, uf);
    b[B_SB] = axes(kn, an - kn, sd, len(an - kn));
    b[B_FOOT] = {f, uf, sd, an, 1};
    const float a = clampf(dot(so - an, f) / BEND, 0, 1.1f), cs = cosf(a), sn = sinf(a);
    b[B_TOE] = {f * cs + uf * sn, uf * cs - f * sn, sd, an + f * BALL - uf * ANKLE, 1};
  }
}

bool load(Model &m) {
  size_t n = 0;
  const unsigned char *d = modelFile("hero", n), *e = d + n;
  auto take = [&](void *to, size_t k) {
    if ((size_t)(e - d) < k) return false;
    memcpy(to, d, k);
    d += k;
    return true;
  };
  char id[4];
  uint32_t joints = 0;
  vec3 r[R_N];
  if (!d || !take(id, 4) || memcmp(id, "MAN1", 4) || !take(&joints, 4) || joints != R_N || !take(r, sizeof r)) return false;
  for (int l = 0; l < 2; l++) {
    uint32_t nv = 0, nt = 0;
    if (!take(&nv, 4) || !take(&nt, 4) || nv > 65535 || nt > 200000) return false;
    m.v[l].resize(nv);
    std::vector<uint16_t> t(nt * 3);
    if (!take(m.v[l].data(), nv * sizeof(Corner)) || !take(t.data(), t.size() * 2)) return false;
    for (uint16_t k : t)
      if (k >= nv) return false;
    for (const Corner &c : m.v[l])
      for (int k = 0; k < 4; k++)
        if (c.b[k] >= B_N) return false;
    m.i[l].assign(t.begin(), t.end());
  }
  Skel s;
  static const int FROM[][2] = {{J_PELVIS, R_PELVIS}, {J_CHEST, R_CHEST}, {J_NECK, R_NECK}, {J_HEAD, R_HEAD}, {J_SHL, R_SHL},   {J_ELL, R_ELL},
                                {J_HAL, R_HAL},       {J_SHR, R_SHR},     {J_ELR, R_ELR},   {J_HAR, R_HAR},   {J_HIPL, R_HIPL}, {J_KNL, R_KNL},
                                {J_ANL, R_ANL},       {J_HIPR, R_HIPR},   {J_KNR, R_KNR},   {J_ANR, R_ANR},   {J_TOEL, R_TOEL}, {J_TOER, R_TOER}};
  for (auto &k : FROM) s.j[k[0]] = r[k[1]];
  s.j[J_LOOK] = s.j[J_HEAD] + vec3{.2f, 0, 0};
  s.j[J_SOL] = s.j[J_ANL] - vec3{0, ANKLE, 0};
  s.j[J_SOR] = s.j[J_ANR] - vec3{0, ANKLE, 0};
  s.j[J_PML] = s.j[J_HAL] + r[R_PMR_L] * .07f;
  s.j[J_PMR] = s.j[J_HAR] + r[R_PMR_R] * .07f;
  pose(s, nullptr, m.rest);
  return true;
}
}  // namespace

bool drawHero(MB &mb, const Skel &s, int lod) {
  static Model M;
  static bool tried = false;
  if (!tried) M.ok = load(M), tried = true;
  if (!M.ok) return false;
  Bone now[B_N];
  pose(s, M.rest, now);
  Mat34 X[B_N];
  for (int k = 0; k < B_N; k++) {  // from the model's stance to this one, stretched along the bone if the pose has it longer
    const Bone &a = M.rest[k], &b = now[k];
    const float g = clampf(b.len / a.len, .8f, 1.25f);
    auto row = [&](float x, float y, float z) { return b.x * x + b.y * (g * y) + b.z * z; };
    X[k] = {row(a.x.x, a.y.x, a.z.x), row(a.x.y, a.y.y, a.z.y), row(a.x.z, a.y.z, a.z.z), {0, 0, 0}};
    X[k].p = b.p - (X[k].x * a.p.x + X[k].y * a.p.y + X[k].z * a.p.z);
  }
  float grip[2];
  for (int q = 0; q < 2; q++) {
    const float l = len(s.j[q ? J_PMR : J_PML] - s.j[q ? J_HAR : J_HAL]);
    grip[q] = l > .135f ? 0 : sat((l - .075f) / .035f);
  }
  const auto &V = M.v[lod ? 1 : 0];
  const auto &I = M.i[lod ? 1 : 0];
  if (mb.card) {
    static const int HAND[] = {B_LEFT + B_HAND, B_LEFT + B_SIDE + B_HAND};
    static_assert(sizeof X == B_N * 12 * sizeof(float), "the shader reads twelve numbers for each bone");
    mb.card->skin(V.data(), V.size(), I, &X[0].x.x, B_N, grip, HAND);
    mb.card->reach(s.j[J_PELVIS], 1.3f);
    if (!mb.card->twin) return true;
  }
  auto &o = mb.card ? *mb.card->twin : *mb.out;
  const uint32_t base = (uint32_t)o.v.size();
  o.v.resize(base + V.size());
  Vtx *d = &o.v[base];
  for (const Corner &c : V) {
    vec3 p = vec3{(float)c.p[0], (float)c.p[1], (float)c.p[2]} * 1e-4f, n{(float)c.n[0], (float)c.n[1], (float)c.n[2]};
    for (int q = 0; q < 2; q++)
      if (c.b[0] == B_LEFT + q * B_SIDE + B_HAND && grip[q] > 0) {
        p = lerp(p, vec3{(float)c.cp[0], (float)c.cp[1], (float)c.cp[2]} * 1e-4f, grip[q]);
        n = lerp(n, vec3{(float)c.cn[0], (float)c.cn[1], (float)c.cn[2]}, grip[q]);
      }
    vec3 x{0, 0, 0}, y{0, 0, 0}, z{0, 0, 0}, t{0, 0, 0};
    for (int k = 0; k < 4 && c.w[k]; k++) {
      const Mat34 &a = X[c.b[k]];
      const float w = c.w[k] * (1 / 255.f);
      x += a.x * w;
      y += a.y * w;
      z += a.z * w;
      t += a.p * w;
    }
    *d++ = {x * p.x + y * p.y + z * p.z + t,
            norm(x * n.x + y * n.y + z * n.z),
            {c.uv[0] * (1 / 65535.f), c.uv[1] * (1 / 65535.f)},
            {c.shade, c.shade, c.shade, 255},
            {M_HERO, (uint8_t)(c.layer & 128 ? 255 : 200), 0, (uint8_t)(c.layer & 127)}};
  }
  const size_t k = o.i.size();
  o.i.resize(k + I.size());
  for (size_t i = 0; i < I.size(); i++) o.i[k + i] = base + I[i];
  return true;
}
