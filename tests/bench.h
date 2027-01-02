// What a picture costs, for comparing two versions of the renderer: BUILD/look --fast --no-draw --out DIR --size 1920x1080 bench (part of tests/look.py).
// One line per place: milliseconds of the processor by part, of the graphics card, average, the worst twentieth and the worst picture; triangles of all that
// moves, memory. Run it alone, on mains power. "world" is one step of the game, "people" passers-by and police, "render" all calls to OpenGL.
#pragma once
#include <unistd.h>

#include "characters/riders.h"
#include "police/police.h"
#include "render/fx.h"
#include "vehicles/garage.h"
#include "world/harbor.h"
#include "world/kit.h"

namespace bench {
using Clock = std::chrono::steady_clock;
struct Part {
  const char *name;
  std::vector<float> ms;
  float mean() const {
    double s = 0;
    for (float v : ms) s += v;
    return ms.empty() ? 0 : (float)(s / ms.size());
  }
  float at(float q) const {
    std::vector<float> a = ms;
    std::sort(a.begin(), a.end());
    return a.empty() ? 0 : a[std::min(a.size() - 1, (size_t)(q * a.size()))];
  }
};
static float resident() {
  long all = 0, res = 0;
  if (FILE *f = fopen("/proc/self/statm", "r")) {
    if (fscanf(f, "%ld %ld", &all, &res) != 2) res = 0;
    fclose(f);
  }
  return (float)res * (float)sysconf(_SC_PAGESIZE) / 1048576;
}
static float cardFree() {  // NVIDIA only: what is free on the card, MB
  GLint kb = 0;
  glGetIntegerv(0x9049, &kb);
  while (glGetError() != GL_NO_ERROR) {}
  return (float)kb / 1024;
}
// Game::draw with a clock between its parts. Keep the two alike.
static void picture(Stage &s, const View &v, float dt, std::vector<Part> &P, GLuint *q, size_t &corners, size_t &tris) {
  auto t = Clock::now();
  size_t k = 1;
  auto lap = [&] {
    const auto n = Clock::now();
    P[k++].ms.push_back(std::chrono::duration<float, std::milli>(n - t).count());
    t = n;
  };
  glQueryCounter(q[0], GL_TIMESTAMP);
  R.resize(s.w, s.h);
  R.insts.clear();
  R.lights.clear();
  W.draw(v.eye, norm(v.at - v.eye));
  lanternLights(v.eye);
  lap();
  static Mesh m;
  m.clear();
  MB b(&m);
  b.card = &R.bodies;
  R.bodies.begin();
  R.behold(v);
  const Snap &n = game.shown;
  Kit::westLive(b, v.eye);
  player.draw(b, n, v);
  if ((n.flags & SNF_BOARD) && (n.mode == PM_BOARD || (len(n.boardP - v.eye) > .62f && len(v.eye - n.sk.j[J_HEAD]) > .42f)))
    R.inst(&life.boardMesh, mTrans(n.boardP) * mQuat(n.boardQ));
  lap();
  life.draw(b, n, v);
  police.draw(b, n, v);
  lap();
  drawRiders(b, n, v);
  cars.draw(n, v);
  traffic.drawSignals(b, v.eye);
  harbor.draw(b, v);
  missions.draw(b, n, v);
  lap();
  corners = m.v.size(), tris = m.i.size() / 3;
  R.dyn.upload(m, true);
  lap();
  fx.emitQuads(v);
  R.render(v, n.pos + vec3{0, .8f, 0}, {s.fb, s.w, s.h});
  lap();
  front.paint(true, false, n, v, dt, {s.fb, s.w, s.h});
  lap();
  glQueryCounter(q[1], GL_TIMESTAMP);
}
static void place(Stage &s, const char *name, int pictures) {
  std::vector<Part> P{{"world", {}}, {"tiles", {}}, {"player", {}}, {"people", {}}, {"cars", {}}, {"send", {}}, {"render", {}}, {"hud", {}}};
  Part cpu{"cpu", {}}, card{"card", {}};
  GLuint q[2];
  glGenQueries(2, q);
  R.budget = 1e9f, R.scale = 1, R.lite = false;
  double corners = 0, tris = 0;
  const float dt = 1 / 60.f;
  for (int i = -30; i < pictures; i++) {
    if (!W.hold) W.stream(hero.p, hero.v, false);
    const auto t0 = Clock::now();
    const View v = game.advance(dt, true);
    game.mix();
    P[0].ms.push_back(std::chrono::duration<float, std::milli>(Clock::now() - t0).count());
    size_t c = 0, t = 0;
    picture(s, v, dt, P, q, c, t);
    cpu.ms.push_back(std::chrono::duration<float, std::milli>(Clock::now() - t0).count());
    glFinish();
    GLuint64 a = 0, b = 0;
    glGetQueryObjectui64v(q[0], GL_QUERY_RESULT, &a);
    glGetQueryObjectui64v(q[1], GL_QUERY_RESULT, &b);
    card.ms.push_back((float)(b - a) * 1e-6f);
    corners += c, tris += t;
    if (i < 0) {  // the first half second only warms up
      for (auto &p : P) p.ms.clear();
      cpu.ms.clear(), card.ms.clear();
      corners = tris = 0;
    }
  }
  glDeleteQueries(2, q);
  const int people = (int)std::count_if(std::begin(life.npc), std::end(life.npc), [](const auto &n) { return n.on; }),
            veh = (int)std::count_if(std::begin(cars.v), std::end(cars.v), [](const Vehicle &c) { return c.on; });
  printf("BENCH %-12s card %5.2f (95%% %5.2f, worst %5.2f)  cpu %5.2f (95%% %5.2f, worst %5.2f) =", name, card.mean(), card.at(.95f), card.at(1), cpu.mean(), cpu.at(.95f),
         cpu.at(1));
  for (auto &p : P) printf(" %s %.2f", p.name, p.mean());
  printf("  | moving %.0fk corners %.0fk triangles, %d of %d people behind walls, %d people, %d cars, memory %.0f MB, card free %.0f MB\n", corners / pictures / 1000, tris / pictures / 1000, R.bodies.hidden, R.bodies.shown, people, veh,
         resident(), cardFree());
  fflush(stdout);
}
static void all(Stage &s) {
  const int N = 400;
  auto dry = [] { gEnv.rain = gEnv.wet = 0; };
  s.play({300, 0, -226}, 0, 13), s.run(3, 0), place(s, "street day", N);
  s.play({470, 0, 6}, -PI / 2, 13), s.run(4, 0), place(s, "crowd day", N);
  s.play({470, 0, 6}, -PI / 2, 22), gEnv.rain = .8f, gEnv.wet = 1, s.run(4, 0), gEnv.rain = .8f, place(s, "crowd rain", N);
  dry();
  s.play({-33, 0, -1}, 0, 16), s.run(3, 0), place(s, "old quarter", N);
  s.drive(VK_SPORT, {300, 0, -200}, 13), s.hold(K_UP, true), s.run(2, 0), place(s, "driving", N);
  s.hold(K_UP, false);
}
}  // namespace bench
