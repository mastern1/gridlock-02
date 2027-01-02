// What flickers while the camera creeps along: for look.py, scene "shimmer" (numbers) and "shimmerpics" (pictures, flickering places marked red).
// A surface that fights with another one jumps to and fro between two pictures; whatever only moves changes once. So a pixel counts when it goes one way
// and straight back again by more than 24 of 256 steps.
#pragma once
namespace shimmer {
struct Cam {
  const char *name;
  vec3 eye, at;
  float fov;
};
static const Cam CAMS[] = {
    {"pier", {-520, 3.2f, 20}, {-430, 6, 6}, .8f},            // shops of 12th Avenue over the quay, as on the user's picture of 13:07:36
    {"pierfar", {-640, 9, 12}, {-430, 5, -20}, .35f},
    {"barge", {-770, 5.5f, 46}, {-470, 12, -60}, .9f},        // from the barge in the river to the town, 13:11:26
    {"bargezoom", {-770, 5.5f, 46}, {-440, 9, -40}, .3f},
    {"carrier", {-735, 6, 90}, {-600, 14, 46}, .7f},
    {"avenue", {-262, 2.4f, 110}, {-264, 6, -300}, .7f},
    {"street", {-240, 2.4f, 2}, {200, 6, 0}, .7f},
    {"old", {-60, 2.2f, 1}, {60, 4, -6}, .8f},
};
static std::vector<uint8_t> grab(Stage &s) {
  std::vector<uint8_t> px((size_t)s.w * s.h * 4);
  glBindFramebuffer(GL_READ_FRAMEBUFFER, s.fb);
  glPixelStorei(GL_PACK_ALIGNMENT, 4);
  glReadPixels(0, 0, s.w, s.h, GL_BGRA, GL_UNSIGNED_BYTE, px.data());
  return px;
}
static void run(Stage &s, bool pics) {
  const int N = 14;
  double total = 0;
  for (const Cam &c : CAMS) {
    s.play(c.eye, 0, 13.f);
    for (auto &q : life.npc) q.on = false;
    s.run(.2f, 1);
    for (auto &q : life.npc) q.on = false;
    for (auto &q : cars.v)
      if (q.on) cars.remove(q.id);
    game.mix();
    View v = s.v;
    v.fov = c.fov;
    v.live = false;
    v.dof = v.roll = 0;
    const vec3 f = norm(c.at - c.eye), side = norm(cross(f, {0, 1, 0}));
    auto paint = [&](int k) {
      v.eye = c.eye + side * (k * .013f) + f * (k * .017f);
      v.at = v.eye + f * 10;
      game.draw(v, 0, {s.fb, s.w, s.h}, 1);
    };
    for (int i = 0; i < 30; i++) paint(0);
    // only what stands more than 30 m away, and not the water, which moves by itself
    std::vector<float> z((size_t)R.zT.w * R.zT.h);
    glGetTextureImage(R.zT.tex.id, 0, GL_RED, GL_FLOAT, (GLsizei)(z.size() * 4), z.data());
    const float th = tanf(v.fov * .5f);
    const vec3 rt = norm(cross(f, {0, 1, 0})), up_ = cross(rt, f);
    auto counts = [&](size_t i) {
      const int x = (int)(i % s.w), y = (int)(i / s.w), a = std::min(R.zT.w - 1, x * R.zT.w / s.w), b = std::min(R.zT.h - 1, y * R.zT.h / s.h);
      const float d = z[(size_t)b * R.zT.w + a];
      const vec3 q = c.eye + (f + rt * ((2.f * x / s.w - 1) * th * s.w / s.h) + up_ * ((2.f * y / s.h - 1) * th)) * d;
      return d > 30 && d < 3000 && q.y > -1;
    };
    std::vector<std::vector<uint8_t>> p;
    for (int k = 0; k < N; k++) paint(k), p.push_back(grab(s));
    size_t n = 0;
    std::vector<uint8_t> mark((size_t)s.w * s.h, 0);
    for (size_t i = 0; i < mark.size(); i++)
      if (counts(i))
        for (int k = 1; k + 1 < N; k++) {
        int worst = 0;
        for (int e = 0; e < 3; e++) {
          const int a = p[k][i * 4 + e] - p[k - 1][i * 4 + e], b = p[k + 1][i * 4 + e] - p[k][i * 4 + e];
          if (a * b < 0) worst = std::max(worst, std::min(abs(a), abs(b)));
        }
        if (worst > 24) n++, mark[i] = 1;
      }
    total += n;
    size_t places = std::count(mark.begin(), mark.end(), 1);
    printf("SHIMMER %-10s %7zu jumps, %6zu pixels of %d\n", c.name, n, places, s.w * s.h);
    fflush(stdout);
    if (!pics) continue;
    s.shot((std::string("sh_") + c.name).c_str());
    std::vector<uint8_t> up((size_t)s.w * s.h * 4);
    for (int y = 0; y < s.h; y++)
      for (int x = 0; x < s.w; x++) {
        const size_t a = (size_t)(s.h - 1 - y) * s.w + x, b = ((size_t)y * s.w + x) * 4;
        for (int e = 0; e < 3; e++) up[b + e] = mark[a] ? (e == 2 ? 255 : 0) : p[N - 1][a * 4 + e] / 2;
      }
    cairo_surface_t *q = cairo_image_surface_create_for_data(up.data(), CAIRO_FORMAT_RGB24, s.w, s.h, s.w * 4);
    cairo_surface_write_to_png(q, (s.out + "/sm_" + c.name + ".png").c_str());
    cairo_surface_destroy(q);
  }
  printf("SHIMMER all together %.0f\n", total);
}
// Surfaces that fight for the same place: the same picture with the eye moved by half a millimetre and the near end of the depth scale by a few percent. Nothing
// shifts by a hundredth of a pixel, only the rounding of the distances is another: whatever changes then is a fight. Works near and far, water included.
static void clash(Stage &s) {
  size_t total = 0;
  const float n0 = R.nearZ;
  for (const Cam &c : CAMS) {
    s.play(c.eye, 0, 13.f);
    s.run(.2f, 1);
    View v = s.v;
    v.fov = c.fov;
    v.live = false;
    v.dof = v.roll = 0;
    const vec3 f = norm(c.at - c.eye);
    std::vector<uint8_t> a, b, mark((size_t)s.w * s.h, 0);
    auto paint = [&](float mm, float n) {
      R.nearZ = n0 * n;
      v.eye = c.eye + f * (mm * .001f);
      v.at = v.eye + f * 10;
      game.draw(v, 0, {s.fb, s.w, s.h}, 1);
    };
    for (int i = 0; i < 30; i++) paint(0, 1);
    a = grab(s);
    for (int k = 1; k < 8; k++) {
      paint(k * .07f, 1 + k * .013f);
      b = grab(s);
      for (size_t i = 0; i < mark.size(); i++)
        for (int e = 0; e < 3; e++)
          if (abs(a[i * 4 + e] - b[i * 4 + e]) > 20) mark[i] = 1;
    }
    R.nearZ = n0;
    const size_t n = std::count(mark.begin(), mark.end(), 1);
    total += n;
    printf("CLASH %-10s %6zu pixels\n", c.name, n);
    std::vector<uint8_t> up((size_t)s.w * s.h * 4);
    for (int y = 0; y < s.h; y++)
      for (int x = 0; x < s.w; x++) {
        const size_t i = (size_t)(s.h - 1 - y) * s.w + x, o = ((size_t)y * s.w + x) * 4;
        for (int e = 0; e < 3; e++) up[o + e] = mark[i] ? (e == 2 ? 255 : 0) : a[i * 4 + e] / 2;
      }
    cairo_surface_t *q = cairo_image_surface_create_for_data(up.data(), CAIRO_FORMAT_RGB24, s.w, s.h, s.w * 4);
    cairo_surface_write_to_png(q, (s.out + "/cl_" + c.name + ".png").c_str());
    cairo_surface_destroy(q);
  }
  printf("CLASH all together %zu\n", total);
}
static void all(Stage &s) { run(s, false); }
static void pictures(Stage &s) { run(s, true); }
}  // namespace shimmer
// Single black pixels in bright ground: where they are in the world.
namespace shimmer {
static void dots(Stage &s) {
  size_t all_ = 0;
  for (const Cam &c : CAMS) {
    s.play(c.eye, 0, 13.f);
    s.run(.2f, 1);
    View v = s.v;
    v.fov = c.fov, v.live = false, v.dof = v.roll = 0, v.eye = c.eye, v.at = c.at;
    for (int i = 0; i < 12; i++) game.draw(v, 0, {s.fb, s.w, s.h}, 1);
    size_t n = 0;
    for (int turn = 0; turn < 30; turn++) {
      v.eye = c.eye + vec3{turn * .11f, turn * .05f, 0};
      const vec3 f = norm(v.at - v.eye), rt = norm(cross(f, {0, 1, 0})), up_ = cross(rt, f);
      game.draw(v, 0, {s.fb, s.w, s.h}, 1);
      const auto p = grab(s);
      std::vector<float> z((size_t)R.zT.w * R.zT.h);
      glGetTextureImage(R.zT.tex.id, 0, GL_RED, GL_FLOAT, (GLsizei)(z.size() * 4), z.data());
      auto l = [&](int x, int y) { const uint8_t *q = &p[((size_t)y * s.w + x) * 4]; return q[0] + q[1] + q[2]; };
      const float th = tanf(v.fov * .5f);
      static size_t kind[3]; if(!turn) kind[0]=kind[1]=kind[2]=0;
      for (int y = s.h / 15; y < s.h - 3; y++) for (int x = 3; x < s.w - 3; x++) {
          const uint8_t *q_ = &p[((size_t)y * s.w + x) * 4]; int b=q_[0],g=q_[1],r=q_[2]; int k = r>200&&b>200&&g<150?0: g>200&&r<150&&b<150?1: b>220&&r<120&&g<120?2:-1; if(k<0) continue;
          const float d = z[(size_t)(y * R.zT.h / s.h) * R.zT.w + x * R.zT.w / s.w];
          const vec3 q = v.eye + (f + rt * ((2.f * x / s.w - 1) * th * s.w / s.h) + up_ * ((2.f * y / s.h - 1) * th)) * d;
          kind[k]++; n++;
          if (kind[k] < 12) printf("DOT %-9s kind %d pixel %4d %4d (%d %d %d) at %8.2f %6.2f %8.2f, %.1f m\n", c.name, k, x, s.h - 1 - y, r,g,b, q.x, q.y, q.z, d);
      }
      if(turn==0) s.shot((std::string("dbg_")+c.name).c_str());
      if(turn==29) printf("KINDS %s empty %zu nan %zu huge %zu\n", c.name, kind[0],kind[1],kind[2]);
    }
    printf("DOTS %-9s %zu\n", c.name, n);
    all_ += n;
  }
  printf("DOTS all together %zu\n", all_);
}
}  // namespace shimmer
