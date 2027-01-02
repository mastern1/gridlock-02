// Compares the people made on the graphics card (render/bodies) with the same people made by the processor, corner by corner:
// BUILD/look --no-draw --out DIR bodies (part of tests/look.py).
#pragma once
#include "render/bodies.h"

namespace bodies {
static void one(const char *name, int from, int to, int lod, bool hero_) {
  Mesh rest, twin;
  R.bodies.begin();
  R.bodies.twin = &twin;
  MB b(&rest);
  b.card = &R.bodies;
  static const Clip *clip[] = {&CL_COWER, &CL_FALLEN, &CL_HANDSUP, &CL_KICK, &CL_HOOK, &CL_BAT, &CL_ROLL, &CL_UPFRONT};
  for (int i = from; i < to; i++) {
    Rng r(900 + i);
    Look l = hero_ ? skaterLook() : citizenLook(r);
    if (!hero_ && i % 3) {  // every hat, coat, bag and badge there is
      l.hatT = r.i(9), l.topT = r.i(7), l.hairT = r.i(10), l.bag = r.i(5), l.shoeT = r.i(3), l.beard = r.i(4), l.hold = r.i(3);
      l.wear = r.i(2048) & r.i(2048);
      l.belly = r.chance(.3f) ? r.f() : 0;
      for (bool *q : {&l.longS, &l.fem, &l.skirt, &l.stripes, &l.open, &l.glasses, &l.phones, &l.capBack}) *q = r.chance(.3f);
    }
    const vec3 p{300.f + (float)(i % 25) * 2, 0, -240.f + (float)(i / 25) * 2};
    const float yaw = r.r(-PI, PI);
    const int how = i % 5;
    const Skel s = how == 0   ? walkSkel(p, yaw, r.r(0, 9), 1.4f, 0, 0, false, l, i)
                   : how == 1 ? walkSkel(p, yaw, r.r(0, 9), 4.6f, 0, 0, false, l, i)
                   : how == 2 ? walkSkel(p, yaw, r.r(0, 9), 0, 0, 0, true, l, i)
                              : clipSkel(p, yaw, *clip[r.i(8)], r.r(0, .8f), l);
    drawPerson(b, s, l, lod);
  }
  R.bodies.twin = nullptr;
  R.bodies.make();
  const size_t nv = twin.v.size(), ni = twin.i.size();
  std::vector<GVtx> v(nv);
  std::vector<uint32_t> t(ni);
  if ((size_t)R.bodies.mesh.n != ni) {
    printf("BODIES %-8s %zu places in the list of triangles instead of %zu\n", name, (size_t)R.bodies.mesh.n, ni), bad++;
    return;
  }
  glGetNamedBufferSubData(R.bodies.mesh.vb.id, 0, (GLsizeiptr)(nv * sizeof(GVtx)), v.data());
  glGetNamedBufferSubData(R.bodies.mesh.ib.id, 0, (GLsizeiptr)(ni * 4), t.data());
  double sum = 0, most = 0, turn = 0, uv = 0;
  size_t paint = 0, order = 0, far = 0;
  int where = -1;
  for (size_t k = 0; k < ni; k++) order += t[k] != twin.i[k];
  for (size_t k = 0; k < nv; k++) {
    const Vtx &a = twin.v[k];
    const GVtx &g = v[k];
    const double d = len(a.p - g.p);
    sum += d, far += d > .001;
    if (d > most || !std::isfinite(d)) most = std::isfinite(d) ? d : 1e9, where = (int)k;
    auto ten = [&](int s) { return (float)((int)(g.n << (22 - s)) >> 22) / 511; };
    const vec3 n{ten(0), ten(10), ten(20)};
    turn = std::max(turn, (double)len(n - a.n));
    uv = std::max(uv, (double)std::max(fabsf(a.uv.x - g.uv.x), fabsf(a.uv.y - g.uv.y)));
    int c = 0;
    for (int q = 0; q < 4; q++) c = std::max({c, abs(a.c[q] - g.c[q]), abs(a.m[q] - g.m[q])});
    paint += c > 1;
  }
  const bool ok = most < .001 && turn < .02 && !paint && !order && uv < .001;
  bad += !ok;
  printf("BODIES %-8s %7zu corners %7zu triangles, left to the processor %6zu; off by %.6f mm on average, %.3f mm at most (corner %d), %zu by more than 1 mm; normal %.4f, cloth %.5f, %zu "
         "colours, %zu triangles wrong: %s\n",
         name, nv, ni / 3, rest.v.size(), sum / (double)nv * 1000, most * 1000, where, far, turn, uv, paint, order, ok ? "good" : "BAD");
}
static void all(Stage &) {
  one("near", 0, 600, 0, false);
  one("middle", 0, 600, 1, false);
  one("coarse", 0, 600, 2, false);
  one("hero", 0, 20, 0, true);
  one("hero far", 0, 20, 1, true);
  R.bodies.begin();
}
// Leaving out whoever stands behind a building must not change the picture: the same places with and without.
static void hiding(Stage &s) {
  Rng r(31);
  std::vector<uint8_t> a((size_t)s.w * s.h * 4), b(a.size());
  auto take = [&](std::vector<uint8_t> &px, bool hide) {
    R.hiding = hide;
    for (int k = 0; k < 6; k++) game.draw(s.v, 0, {s.fb, s.w, s.h}, 1);
    glFinish();
    glBindFramebuffer(GL_READ_FRAMEBUFFER, s.fb);
    glReadPixels(0, 0, s.w, s.h, GL_BGRA, GL_UNSIGNED_BYTE, px.data());
  };
  int gone = 0, all = 0, wrong = 0;
  for (int i = 0; i < 60; i++) {
    const float hour = i % 4 == 0 ? r.r(7, 9) : i % 4 == 1 ? r.r(10, 15) : i % 4 == 2 ? r.r(16, 18.5f) : r.r(20, 23);
    const vec3 at = i % 5 == 0 ? vec3{470, 0, r.r(-60, 60)} : vec3{r.r(-250, 900), 0, r.r(-700, 700)};
    s.play(at, r.r(-PI, PI), hour);
    if (i % 6 == 5) gEnv.rain = .7f, gEnv.wet = 1;
    s.run(1.2f, 0);
    View v = s.v;
    if (i % 3 == 0) v.eye.y += r.r(2, 25), v.at.y += r.r(0, 5);  // from above too
    s.v = v;
    R.budget = 1e9f, R.scale = 1, R.lite = false;
    take(a, false), take(a, false), take(b, true);
    gone += R.bodies.hidden, all += R.bodies.shown;
    int off = 0, most = 0;
    for (size_t k = 0; k < a.size(); k++) most = std::max(most, abs(a[k] - b[k])), off += abs(a[k] - b[k]) > 3;
    if (off) {
      wrong++;
      printf("HIDING place %d at %.0f %.0f, %.1f o'clock: %d numbers differ by more than 3, at most %d; %d of %d people left out\n", i, hero.p.x, hero.p.z, gEnv.hour, off, most, R.bodies.hidden, R.bodies.shown);
      for (int y = 0, n = 0; y < s.h && n < 6; y++)
        for (int x = 0; x < s.w && n < 6; x++)
          if (const uint8_t *p = &a[(size_t)(y * s.w + x) * 4], *q = &b[(size_t)(y * s.w + x) * 4]; abs(p[1] - q[1]) > 3) printf("HIDING   at %d %d from the top left\n", x, s.h - 1 - y), n++;
      s.shot(("hide" + std::to_string(i)).c_str());
      R.hiding = false;
      for (int k = 0; k < 6; k++) game.draw(s.v, 0, {s.fb, s.w, s.h}, 1);
      s.shot(("hide" + std::to_string(i) + "all").c_str());
    }
  }
  R.hiding = true;
  printf("HIDING 60 places, %d of %d people left out, %d places differ\n", gone, all, wrong);
}
}  // namespace bodies
