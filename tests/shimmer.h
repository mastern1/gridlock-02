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

// The same test as clash at 120 corners all over the city: where surfaces fight, the worst first, with pictures of the worst dozen.
namespace shimmer {
static void everywhere(Stage &s) {
  struct Spot {
    size_t n;
    std::string text, name;
    std::vector<uint8_t> px;
  };
  std::vector<Spot> all_;
  Rng r(5);
  const float n0 = R.nearZ;
  size_t total = 0;
  for (int k = 0; k < 120; k++) {
    const bool quay = k % 6 == 0;
    vec3 eye = quay ? vec3{r.r(-476, -462), 2.2f, r.r(-900, 1050)} : vec3{avX(r.i(13)) + r.r(-9, 9), r.r(1.8f, 5.f), ST_P * (r.i(25) - 12) + r.r(-7, 7)};
    const float a = r.r(0, TAU), fov = r.r(.45f, .9f);
    s.play(eye, 0, 13.f);
    for (auto &q : cars.v)
      if (q.on) cars.remove(q.id);
    s.run(.04f, 1);
    for (auto &q : life.npc) q.on = false;
    game.mix();
    View v = s.v;
    v.fov = fov, v.live = false, v.dof = v.roll = 0;
    const vec3 f = norm(vec3{cosf(a), r.r(-.12f, .12f), sinf(a)}), rt = norm(cross(f, {0, 1, 0})), up_ = cross(rt, f);
    eye = eye - f * .5f;
    auto paint = [&](float mm, float n) {
      R.nearZ = n0 * n;
      v.eye = eye + f * (mm * .001f), v.at = v.eye + f * 10;
      game.draw(v, 0, {s.fb, s.w, s.h}, 1);
    };
    for (int i = 0; i < 24; i++) paint(0, 1);
    std::vector<uint8_t> A = grab(s), mark((size_t)s.w * s.h, 0);
    std::vector<float> z((size_t)R.zT.w * R.zT.h);
    glGetTextureImage(R.zT.tex.id, 0, GL_RED, GL_FLOAT, (GLsizei)(z.size() * 4), z.data());
    for (int i = 1; i < 6; i++) {
      paint(i * .07f, 1 + i * .013f);
      const auto B = grab(s);
      for (size_t q = 0; q < mark.size(); q++)
        for (int e = 0; e < 3; e++)
          if (abs(A[q * 4 + e] - B[q * 4 + e]) > 20) mark[q] = 1;
    }
    R.nearZ = n0;
    std::map<std::tuple<int, int, int>, int> cell;
    const float th = tanf(v.fov * .5f);
    size_t n = 0;
    for (size_t q = 0; q < mark.size(); q++) {
      if (!mark[q]) continue;
      const int x = (int)(q % s.w), y = (int)(q / s.w);
      const float d = z[(size_t)std::min(R.zT.h - 1, y * R.zT.h / s.h) * R.zT.w + std::min(R.zT.w - 1, x * R.zT.w / s.w)];
      if (d < 1.5f) continue;
      const vec3 p = eye + (f + rt * ((2.f * x / s.w - 1) * th * s.w / s.h) + up_ * ((2.f * y / s.h - 1) * th)) * d;
      cell[{(int)floorf(p.x), (int)floorf(p.y), (int)floorf(p.z)}]++;
      n++;
    }
    total += n;
    std::vector<std::pair<int, std::tuple<int, int, int>>> top;
    for (auto &c : cell) top.push_back({c.second, c.first});
    std::sort(top.rbegin(), top.rend());
    std::string text;
    for (size_t i = 0; i < top.size() && i < 4; i++) {
      char b[80];
      auto [x, y, w] = top[i].second;
      snprintf(b, sizeof b, " %d at (%d %d %d)", top[i].first, x, y, w);
      text += b;
    }
    char nm[40];
    snprintf(nm, sizeof nm, "ev_%03d", k);
    std::vector<uint8_t> up(A.size());
    for (int y = 0; y < s.h; y++)
      for (int x = 0; x < s.w; x++) {
        const size_t i = (size_t)(s.h - 1 - y) * s.w + x, o = ((size_t)y * s.w + x) * 4;
        bool near_ = false;
        for (int e = -2; e <= 2; e++) near_ |= mark[std::min(mark.size() - 1, (size_t)std::max(0L, (long)i + e))] != 0;
        for (int e = 0; e < 3; e++) up[o + e] = near_ ? (e == 2 ? 255 : 0) : (uint8_t)(A[i * 4 + e] * 2 / 3);
      }
    all_.push_back({n, text, nm, std::move(up)});
  }
  std::sort(all_.begin(), all_.end(), [](const Spot &a, const Spot &b) { return a.n > b.n; });
  for (size_t i = 0; i < all_.size() && i < 30; i++) {
    printf("FIGHTING %s %6zu:%s\n", all_[i].name.c_str(), all_[i].n, all_[i].text.c_str());
    if (i >= 12) continue;
    char file[32];
    snprintf(file, sizeof file, "/worst_%02zu.png", i);
    cairo_surface_t *q = cairo_image_surface_create_for_data(all_[i].px.data(), CAIRO_FORMAT_RGB24, s.w, s.h, s.w * 4);
    cairo_surface_write_to_png(q, (s.out + file).c_str());
    cairo_surface_destroy(q);
  }
  printf("FIGHTING all together %zu in 120 places\n", total);
}
}  // namespace shimmer

// What lies in one plane with what, in a cube of 2 m around a place: env AT="x y z"
namespace shimmer {
static void at(Stage &) {
  vec3 c;
  sscanf(getenv("AT"), "%f %f %f", &c.x, &c.y, &c.z);
  for (auto &t : W.tile) {
    if (c.x < t->x0 - 2 || c.x > t->x1 + 2 || c.z < t->z0 - 2 || c.z > t->z1 + 2) continue;
    auto k = std::make_unique<Kit>();
    World::buildNear(*t, *k);
    const Mesh &m = k->mesh;
    for (size_t q = 0; q + 2 < m.i.size(); q += 3) {
      const Vtx &A = m.v[m.i[q]], &B = m.v[m.i[q + 1]], &C = m.v[m.i[q + 2]];
      vec3 lo{std::min({A.p.x, B.p.x, C.p.x}), std::min({A.p.y, B.p.y, C.p.y}), std::min({A.p.z, B.p.z, C.p.z})};
      vec3 hi{std::max({A.p.x, B.p.x, C.p.x}), std::max({A.p.y, B.p.y, C.p.y}), std::max({A.p.z, B.p.z, C.p.z})};
      if (hi.x < c.x - 1 || lo.x > c.x + 1 || hi.y < c.y - 1 || lo.y > c.y + 1 || hi.z < c.z - 1 || lo.z > c.z + 1) continue;
      const vec3 n = norm(cross(B.p - A.p, C.p - A.p));
      printf("AT mat %2d %02x%02x%02x n %5.2f %5.2f %5.2f  x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f\n", A.m[0], A.c[0], A.c[1], A.c[2], n.x, n.y, n.z, lo.x, hi.x, lo.y, hi.y, lo.z, hi.z);
    }
  }
}
}  // namespace shimmer

// Every ladder of the city: he swims 3 m off it, holds forward towards the wall, and must stand on top. Then the same 2.5 m beside it. Env TALL=1: also say where he ends.
namespace water {
struct Lad {
  vec3 top;
  float yaw;
  bool operator<(const Lad &o) const { return std::tie(top.x, top.z, yaw) < std::tie(o.top.x, o.top.z, o.yaw); }
};
static std::vector<Lad> ladders() {
  std::set<Lad> l;
  for (auto &t : W.tile) {
    auto k = std::make_unique<Kit>();
    World::buildNear(*t, *k);
    for (auto &s : k->sol)
      if (s.rungs) l.insert({{s.cx, s.ya, s.cz}, atan2f(s.sn, s.cs)});
  }
  return {l.begin(), l.end()};
}
static void climb(Stage &s) {
  int ok = 0, n = 0, side = 0;
  const float T = 14;
  for (const Lad &l : ladders()) {
    for (int e = 0; e < 2; e++) {
      const vec3 f = yawDir(l.yaw), r{-f.z, 0, f.x};
      s.play(vec3{l.top.x, l.top.y + .3f, l.top.z} - f * 2.f, 0, 13.f);
      vec3 from = l.top + f * 3.5f + r * (e ? 2.5f : 0.f);
      from.y = WATER_Y - 1.3f;
      if (waterY(from.x, from.z) < -100) continue;
      hero.p = from;
      hero.yaw = l.yaw + PI;
      player.vy = 0;
      player.swim0();
      mcam.yaw = cam.yaw = hero.yaw;
      s.hold(K_UP, true);
      float t = 0, best = -9;
      for (; t < T && !(hero.mode == PM_FOOT && hero.p.y > l.top.y - .1f); t += .1f) {
        mcam.yaw = cam.yaw = l.yaw + PI;
        s.run(.1f, 0);
        best = std::max(best, hero.p.y);
      }
      s.hold(K_UP, false);
      const bool up = t < T;
      if (e)
        side += up;
      else {
        n++;
        ok += up;
      }
      if (!up || l.top.y > 6) printf("LADDER %s at %8.1f %6.2f %8.1f: %s after %4.1f s, highest %.2f\n", e ? "beside" : "on it ", l.top.x, l.top.y, l.top.z, up ? "up" : "NO", t, best);
      fflush(stdout);
    }
  }
  printf("LADDERS %d of %d by the ladder, %d beside it\n", ok, n, side);
}
// The flight deck: the ground he stands on against the highest flat thing drawn there.
static void deck(Stage &s) {
  int n = 0, bad = 0;
  s.play({-600, 15.2f, 46}, 0, 13.f);
  for (float x = -700; x < -486; x += .5f)
    for (float z = 24; z < 64; z += .5f) {
      W.stream({x, 15, z}, {0, 0, 0}, true);
      const float g = W.ground(x, z, 15.5f).y, lx = -488 - x, lz = 46 - z;
      const bool in = lx > 1 && lx < 205 && fabsf(lz + 1) < 9;
      if (!in && g < 13) continue;
      n++;
      if (g < 14.9f) {
        if (bad++ < 12) printf("DECK hole at %.1f %.1f: %.2f\n", x, z, g);
      }
    }
  printf("DECK %d places, %d lower than the deck\n", n, bad);
}
// A whole stroke from the side and from behind, eight pictures each.
static void stroke(Stage &s) {
  s.play({-600, 1, 24}, 0, 13.f);
  hero.p = {-740, WATER_Y - 1.3f, 110};
  player.swim0();
  s.hold(K_UP, true);
  s.run(2.5f, 1);
  for (int i = 0; i < 8; i++) {
    s.run(.157f, 1);
    for (int e = 0; e < 2; e++) {
      const vec3 f = yawDir(hero.yaw), r{-f.z, 0, f.x}, c = hero.p + vec3{0, 1.35f, 0};
      View v = s.v;
      v.live = false, v.dof = v.roll = 0, v.fov = .7f;
      v.eye = e ? c - f * 2.6f + vec3{0, 1.1f, 0} : c + r * 2.5f + f * .3f + vec3{0, .5f, 0};
      v.at = c + f * .2f;
      for (int k = 0; k < 3; k++) game.draw(v, 0, {s.fb, s.w, s.h}, 1);
      s.shot((std::string(e ? "swim_b" : "swim_s") + std::to_string(i)).c_str());
    }
  }
  s.hold(K_UP, false);
}
// Up the ladder of the quay and over its railing, and the first metres of the long one at the carrier.
static void rungs(Stage &s) {
  for (int e = 0; e < 2; e++) {
    const vec3 f = e ? vec3{0, 0, 1} : vec3{-1, 0, 0}, r{-f.z, 0, f.x};
    for (auto &l : ladders())
      if (e ? l.top.y > 14 : fabsf(l.top.x + 478.1f) < .3f && fabsf(l.top.z - 30) < 40) {
        s.play(l.top - f * 2.f, 0, 13.f);
        hero.p = l.top + f * 1.6f, hero.p.y = WATER_Y - 1.3f, hero.yaw = l.yaw + PI, player.vy = 0;
        player.swim0();
        break;
      }
    s.hold(K_UP, true);
    for (int i = 0; i < 400 && player.act != Player::A_CLIMB && player.act != Player::A_FENCE; i++) mcam.yaw = cam.yaw = hero.yaw, s.step(false);
    for (int i = 0; i < 8; i++) {
      s.run(e ? .9f : .27f, 1);
      const vec3 c = hero.p + vec3{0, 1, 0};
      View v = s.v;
      v.live = false, v.dof = v.roll = 0, v.fov = .8f, v.eye = c + r * 2.8f + f * 1.6f + vec3{0, .7f, 0}, v.at = c;
      for (int k = 0; k < 3; k++) game.draw(v, 0, {s.fb, s.w, s.h}, 1);
      s.shot((std::string(e ? "long" : "quay") + std::to_string(i)).c_str());
    }
    s.hold(K_UP, false);
  }
}
}  // namespace water

// Windows of buildings while the camera creeps: each place as the game draws it and, to compare, drawn three times as large and made smaller, which is as calm as a picture can be.
// Only walls more than 25 m away count. win_*.png: where it jumps, red in the game's picture only, blue in both.
namespace shimmer {
static void windows(Stage &s) {
  static const Cam WIN[] = {{"brick", {300, 2.2f, -226}, {380, 22, -240}, .7f},
                            {"avenue", {-262, 2.4f, 110}, {-250, 24, -60}, .6f},
                            {"quay", {-470, 2.2f, 30}, {-425, 14, -40}, .7f},
                            {"towers", {470, 2.2f, 6}, {500, 60, -160}, .8f},
                            {"river", {-640, 6, 12}, {-430, 18, -60}, .4f}};
  const int w = s.w, h = s.h, K = 3, N = 10;
  for (const Cam &c : WIN) {
    std::vector<uint8_t> mark[2];
    size_t n[2];
    std::vector<uint8_t> last;
    for (int big = 0; big < 2; big++) {
      s.w = w * (big ? K : 1), s.h = h * (big ? K : 1);
      glDeleteTextures(1, &s.tex), glDeleteFramebuffers(1, &s.fb), s.open();
      s.play(c.eye, 0, 13.f);
      s.run(.05f, 1);
      for (auto &q : life.npc) q.on = false;
      for (auto &q : cars.v)
        if (q.on) cars.remove(q.id);
      game.mix();
      View v = s.v;
      v.fov = c.fov, v.live = false, v.dof = v.roll = 0;
      const vec3 f = norm(c.at - c.eye), side = norm(cross(f, {0, 1, 0})), up_ = cross(side, f);
      auto paint = [&](int k) {
        v.eye = c.eye + side * (k * .02f) + f * (k * .02f), v.at = v.eye + f * 10;
        game.draw(v, 0, {s.fb, s.w, s.h}, 1);
      };
      for (int i = 0; i < 30; i++) paint(0);
      std::vector<float> z((size_t)R.zT.w * R.zT.h);
      glGetTextureImage(R.zT.tex.id, 0, GL_RED, GL_FLOAT, (GLsizei)(z.size() * 4), z.data());
      std::vector<std::vector<uint8_t>> p;
      for (int k = 0; k < N; k++) {
        paint(k);
        auto a = grab(s);
        if (big) {
          std::vector<uint8_t> o((size_t)w * h * 4);
          for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
              for (int e = 0; e < 3; e++) {
                int t = 0;
                for (int b = 0; b < K * K; b++) t += a[((size_t)(y * K + b / K) * s.w + x * K + b % K) * 4 + e];
                o[((size_t)y * w + x) * 4 + e] = (uint8_t)(t / (K * K));
              }
          a.swap(o);
        }
        p.push_back(std::move(a));
      }
      mark[big].assign((size_t)w * h, 0);
      n[big] = 0;
      const float th = tanf(v.fov * .5f);
      for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
          const size_t i = (size_t)y * w + x;
          const float d = z[(size_t)std::min(R.zT.h - 1, y * R.zT.h / h) * R.zT.w + std::min(R.zT.w - 1, x * R.zT.w / w)];
          const vec3 q = c.eye + (f + side * ((2.f * x / w - 1) * th * w / h) + up_ * ((2.f * y / h - 1) * th)) * d;
          if (d < 25 || d > 3000 || q.y < 5) continue;
          for (int k = 1; k + 1 < N; k++) {
            int worst = 0;
            for (int e = 0; e < 3; e++) {
              const int a = p[k][i * 4 + e] - p[k - 1][i * 4 + e], b = p[k + 1][i * 4 + e] - p[k][i * 4 + e];
              if (a * b < 0) worst = std::max(worst, std::min(abs(a), abs(b)));
            }
            if (worst > 20) n[big]++, mark[big][i] = 1;
          }
        }
      if (!big) last = p[N - 1];
    }
    printf("WINDOWS %-8s %7zu jumps, %7zu in the calmest picture\n", c.name, n[0], n[1]);
    std::vector<uint8_t> up((size_t)w * h * 4);
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) {
        const size_t i = (size_t)(h - 1 - y) * w + x, o = ((size_t)y * w + x) * 4;
        for (int e = 0; e < 3; e++) up[o + e] = mark[1][i] ? (e == 0 ? 255 : 0) : mark[0][i] ? (e == 2 ? 255 : 0) : last[i * 4 + e] / 2;
      }
    for (int e = 0; e < 2; e++) {
      if (e)
        for (int y = 0; y < h; y++) memcpy(&up[(size_t)y * w * 4], &last[(size_t)(h - 1 - y) * w * 4], (size_t)w * 4);
      cairo_surface_t *q = cairo_image_surface_create_for_data(up.data(), CAIRO_FORMAT_RGB24, w, h, w * 4);
      cairo_surface_write_to_png(q, (s.out + (e ? "/winp_" : "/win_") + c.name + ".png").c_str());
      cairo_surface_destroy(q);
    }
  }
  s.w = w, s.h = h;
}
}  // namespace shimmer
