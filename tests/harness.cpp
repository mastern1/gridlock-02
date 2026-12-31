// Plays short scripted scenes without a window and without a clock: every picture advances the game by exactly 1/60 s, so two runs of the same program can be
// compared. It writes a screenshot per scene, a line of numbers that sums up the state of the world, and what OpenGL complained about.
//
//   harness [--out DIR] [--size WxH] [--no-draw] [--fast] [--parts] [--jobs] [--audio FILE.wav] [--monkey SECONDS [--seed N]] [scene ...]
//
// Without scene names all of them are played, always in the same order. --monkey plays nothing but presses keys at random for so many seconds of game time, in
// all vehicles, all over the map and through all the jobs; the same seed presses the same keys. It is there to find crashes, together with the sanitizers.
// --parts sums up everything the program makes by itself: sounds, city, signs, vehicles, people. --jobs plays every stage of every job for a few seconds.
#include <SDL3/SDL.h>
#include <cairo.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "audio/audio.h"
#include "audio/mixer.h"
#include "audio/noises.h"
#include "camera/cameras.h"
#include "characters/person.h"
#include "characters/poses.h"
#include "core/math.h"
#include "game/game.h"
#include "game/snap.h"
#include "life/life.h"
#include "map/map.h"
#include "map/roads.h"
#include "missions/missions.h"
#include "places/places.h"
#include "platform/context.h"
#include "player/player.h"
#include "render/environment.h"
#include "render/gl.h"
#include "render/renderer.h"
#include "save/saves.h"
#include "skate/skater.h"
#include "traffic/traffic.h"
#include "ui/dash.h"
#include "ui/front.h"
#include "ui/ink.h"
#include "vehicles/garage.h"
#include "vehicles/vehicle.h"
#include "world/world.h"

static int glErrors = 0, bad = 0;  // bad: checks of its own that failed
static void APIENTRY onGl(GLenum src, GLenum type, GLuint id, GLenum sev, GLsizei, const GLchar *text, const void *) {
  if (type != GL_DEBUG_TYPE_ERROR && type != GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR) return;
  if (++glErrors <= 20) fprintf(stderr, "GL %s (source %x, id %u, severity %x): %s\n", type == GL_DEBUG_TYPE_ERROR ? "error" : "undefined", src, id, sev, text);
}

// ---- fingerprints of the world ----
struct Hash {
  uint64_t h = 1469598103934665603ull;
  void raw(const void *p, size_t n) {
    for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t *)p)[i]) * 1099511628211ull;
  }
  template <class T>
  void operator()(const T &v) {
    raw(&v, sizeof v);
  }
};
static uint64_t worldHash() {
  Hash h;
  h(gTime);
  h(gEnv.hour);
  h(hero.p);
  h(hero.v);
  h(hero.yaw);
  h((int)hero.mode);
  h(hero.cash);
  h(sk8.pos);
  h(sk8.vel);
  h(sk8.score);
  for (auto &c : cars.v)
    if (c.on) {
      h(c.id);
      h(c.kind);
      h(c.p);
      h(c.v);
      h(c.q);
    }
  for (auto &q : life.npc)
    if (q.on) {
      h(q.p);
      h(q.v);
    }
  return h.h;
}

struct Stage {
  std::string out = "shots";
  int w = 1280, h = 720;
  bool draw = true;
  GLuint fb = 0, tex = 0;
  int frames = 0;
  double spent = 0;
  View v;

  void open() {
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
      fprintf(stderr, "the test framebuffer is incomplete\n");
      exit(1);
    }
  }
  // The city is loaded by threads; waiting for them makes every run the same.
  void step(bool paint) {
    const float dt = 1 / 60.f;
    const vec3 at = game.mode == Game::TITLE ? front.focus : hero.p;
    if (!W.hold) W.stream(at, game.mode == Game::TITLE ? vec3{0, 0, 0} : hero.v, true);
    const auto t0 = std::chrono::steady_clock::now();
    v = game.advance(dt, true);
    game.mix();
    if (paint && draw) {
      R.budget = 1e9f;
      R.scale = 1;
      R.lite = false;
      game.draw(v, dt, {fb, w, h}, 1);
      glFinish();
    }
    spent += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    frames++;
  }
  // Nothing is drawn but the last few pictures: shadows, exposure and the HUD need some to settle.
  void run(float seconds, int settle = 6) {
    const int n = std::max(1, (int)(seconds * 60));
    for (int i = 0; i < n; i++) step(i >= n - settle);
  }
  void hold(Key k, bool on) {
    if (on && !game.in.down[k]) game.in.hit[k] = true;
    game.in.down[k] = on;
  }
  void tap(Key k) {
    hold(k, true);
    step(false);
    step(false);
    hold(k, false);
  }
  void shot(const char *name) {
    printf("%-12s t %7.2f  hero %8.2f %6.2f %8.2f  mode %d  speed %5.2f  cars %3d  people %3d  world %016llx\n", name, gTime, hero.p.x, hero.p.y, hero.p.z,
           (int)hero.mode, len(hero.v), (int)std::count_if(std::begin(cars.v), std::end(cars.v), [](const Vehicle &c) { return c.on; }),
           (int)std::count_if(std::begin(life.npc), std::end(life.npc), [](const auto &q) { return q.on; }), (unsigned long long)worldHash());
    fflush(stdout);
    if (!draw) return;
    std::vector<uint8_t> px((size_t)w * h * 4), up(px.size());
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fb);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, px.data());
    for (int y = 0; y < h; y++) memcpy(&up[(size_t)y * w * 4], &px[(size_t)(h - 1 - y) * w * 4], (size_t)w * 4);
    cairo_surface_t *s = cairo_image_surface_create_for_data(up.data(), CAIRO_FORMAT_RGB24, w, h, w * 4);
    if (cairo_surface_write_to_png(s, (out + "/" + name + ".png").c_str())) fprintf(stderr, "cannot write %s/%s.png\n", out.c_str(), name);
    cairo_surface_destroy(s);
  }

  // ---- ways into the game ----
  void play(vec3 at, float yaw, float hour) {
    game.in = Input();
    if (game.mode == Game::TITLE) front.leave();
    gStory = false;
    game.mode = Game::PLAY;
    gEnv.hour = hour;
    gEnv.rain = gEnv.wet = gEnv.fog = 0;
    if (hero.mode == PM_CAR || hero.mode == PM_BIKE) player.toFoot(hero.p, yaw);
    hero.p = at;
    W.stream(at, {0, 0, 0}, true);
    player.toFoot(Player::freeNear(at, at.y + 1), yaw);
    mcam.yaw = cam.yaw = hero.yaw = yaw;
  }
  void board(vec3 at, float yaw, float hour) {
    play(at, yaw, hour);
    player.toBoard();
    mcam.yaw = cam.yaw = yaw;
  }
  void drive(int kind, vec3 at, float hour) {
    play(at, 0, hour);
    vec3 d{1, 0, 0};
    float s = 0, yaw = 0;
    vec3 q = hero.p;
    if (const int l = gMap.nearest(at, &s); l >= 0) {
      q = gMap.at(l, s, &d);
      yaw = atan2f(d.z, d.x);
    }
    traffic.sweep(q, 14);
    player.toFoot(q, yaw);
    const int i = cars.spawn(kind, q, yaw);
    if (i < 0) {
      fprintf(stderr, "no room for another vehicle\n");
      return;
    }
    player.enter(i);
    mcam.yaw = cam.yaw = yaw;
  }
};

struct Act {
  const char *name;
  void (*play)(Stage &);
};
static const Act SCENES[] = {
    {"title", [](Stage &s) { s.run(2.5f); }},
    {"skate",
     [](Stage &s) {
       s.board({-33, 0, -1}, 0, 16);
       s.hold(K_UP, true);
       s.run(1.5f);
     }},
    {"ollie",
     [](Stage &s) {
       s.hold(K_OLLIE, true);
       s.run(.3f, 0);
       s.hold(K_OLLIE, false);
       s.tap(K_KICK);
       s.run(.2f);
       s.hold(K_UP, false);
     }},
    {"walk",
     [](Stage &s) {
       s.play({120, 0, -8}, 0, 12);
       s.hold(K_UP, true);
       s.run(2);
       s.hold(K_UP, false);
     }},
    {"drive",
     [](Stage &s) {
       s.drive(VK_CAB, {300, 0, -200}, 18.6f);
       s.hold(K_UP, true);
       s.run(4);
     }},
    {"crash",
     [](Stage &s) {
       s.hold(K_RIGHT, true);
       s.run(1.2f);
       s.hold(K_RIGHT, false);
       s.run(1.5f);
       s.hold(K_UP, false);
     }},
    {"night",
     [](Stage &s) {
       s.play({260, 0, 10}, PI / 2, 22.5f);
       gEnv.rain = .8f;
       gEnv.wet = 1;
       s.run(1.5f);
     }},
    {"moto",
     [](Stage &s) {
       s.drive(VK_SPORTBIKE, {-200, 0, 60}, 9);
       s.hold(K_UP, true);
       s.run(3);
       s.hold(K_UP, false);
     }},
    {"bridge",
     [](Stage &s) {
       s.drive(VK_CAB, {-900, 30, BR_Z}, 7.2f);
       s.hold(K_UP, true);
       s.run(2.5f);
       s.hold(K_UP, false);
     }},
    {"replay",
     [](Stage &s) {
       s.board({-33, 0, -1}, 0, 16);
       s.hold(K_UP, true);
       s.run(1.5f, 0);
       s.hold(K_OLLIE, true);
       s.run(.3f, 0);
       s.hold(K_OLLIE, false);
       s.run(2, 0);
       s.hold(K_UP, false);
       s.tap(K_REPLAY);
       s.run(1.2f);
     }},
    {"pause",
     [](Stage &s) {
       if (game.mode == Game::REPLAY) game.endReplay();
       s.run(.2f, 0);
       s.tap(K_PAUSE);
       s.run(.6f);
     }},
    {"map",
     [](Stage &s) {
       game.mode = Game::PLAY;
       s.play({-33, 0, -1}, 0, 16);
       s.run(.3f, 0);
       s.tap(K_METHOD);
       s.run(.8f);
     }},
};

static void wav(const char *file, const std::vector<float> &x, int rate) {
  FILE *f = fopen(file, "wb");
  if (!f) return;
  auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); };
  auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
  const uint32_t n = (uint32_t)x.size() * 2;
  fwrite("RIFF", 4, 1, f), u32(36 + n), fwrite("WAVEfmt ", 8, 1, f), u32(16), u16(1), u16(2), u32(rate), u32(rate * 4), u16(4), u16(16);
  fwrite("data", 4, 1, f), u32(n);
  for (float v : x) u16((uint16_t)(int16_t)(clampf(v, -1, 1) * 32767));
  fclose(f);
}
// Drives a cab for some seconds and writes what would be heard. The numbers say whether it is silent, broken or overdriven.
static void audio(Stage &s, const char *file) {
  while (!snd.settled()) std::this_thread::sleep_for(std::chrono::milliseconds(20));
  s.drive(VK_CAB, {300, 0, -200}, 14);
  s.hold(K_UP, true);
  std::vector<float> x;
  const int N = 735;  // one picture's worth at 44100 Hz
  float l[N], r[N];
  for (int i = 0; i < 60 * 10; i++) {
    if (i == 300) s.hold(K_HORN, true);
    if (i == 330) s.hold(K_HORN, false);
    s.step(false);
    snd.Mixer::render(l, r, N);
    for (int k = 0; k < N; k++) x.push_back(l[k]), x.push_back(r[k]);
  }
  double sum = 0, peak = 0;
  int mute = 0;
  for (float v : x) {
    if (!std::isfinite(v))
      mute++;
    else
      sum += v * (double)v, peak = std::max(peak, (double)fabsf(v));
  }
  printf("audio        %zu samples, rms %.4f, peak %.3f, not numbers %d\n", x.size(), sqrt(sum / x.size()), peak, mute);
  bad += mute || peak < .01;
  wav(file, x, 44100);
}

// Every fifteen seconds another place, another vehicle or another job; in between, keys at random. Half of the time a job is helped along: he is put where it
// wants him, otherwise nobody would ever see the second half of one.
static void monkey(Stage &s, float seconds, int seed) {
  Rng r((uint32_t)seed);
  s.play({-33, 0, -1}, 0, 16);
  const int n = (int)(seconds * 60), TURN = 15 * 60;
  float l[735], q[735];
  int mute = 0, job = seed * 5, jobs = 0, most = 0, since = 0;
  bool help = false;
  for (int f = 0; f < n; f++) {
    if (f % TURN == 0) {
      if (game.mode == Game::REPLAY) game.endReplay();
      const bool on = missions.cur >= 0 && missions.story && ++since < 5;
      if (!on) {
        since = 0;
        for (int k = 0; k < K_COUNT; k++) s.hold((Key)k, false);
        const vec3 at{r.r(MAP_X0 + 60, MAP_X1 - 60), 0, r.r(MAP_Z0 + 60, MAP_Z1 - 60)};
        const float hour = r.r(0, 24);
        const int what = r.i(10);
        if (what < 5) {
          s.play(at, 0, hour);
          missions.begin(job % DEF_N, true);
          missions.done |= 1;
          job++, jobs++;
          help = true;
        } else if (what < 9) {
          s.drive(r.i(VK_N), at, hour);
        } else if (r.chance(.6f))
          s.board(at, r.r(-PI, PI), hour);
        else
          s.play(at, r.r(-PI, PI), hour);
        gEnv.rain = r.chance(.3f) ? r.f() : 0;
        hero.hp = 1;
        hero.cash += 500;
        for (int k = 0; k < WP_N; k++) hero.has[k] = true, hero.ammo[k] = 60;
        if (r.chance(.4f)) hero.heat = r.r(0, 5);
      }
    }
    if (f % 12 == 0) {
      static const Key MOVE[] = {K_UP, K_UP, K_UP, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_MANUAL, K_OLLIE, K_FIRE, K_AIM};
      for (int k = 0; k < 3; k++) s.hold(MOVE[r.i(11)], r.chance(.6f));
      if (r.chance(.5f)) {
        const Key k = (Key)r.i(K_COUNT);
        if (k != K_FULL) s.hold(k, true);
      }
      for (int k = K_KICK; k < K_COUNT; k++)
        if (r.chance(.6f)) s.hold((Key)k, false);
      if (r.chance(.3f)) s.hold(K_OK, true);
      if (game.mode == Game::PAUSE && r.chance(.3f)) s.hold(K_PAUSE, true);
      if (game.mode == Game::TITLE) s.play(hero.p, 0, 12);
    }
    if (r.chance(.2f)) game.in.mx = r.r(-60, 60), game.in.my = r.r(-20, 20);
    if (help && f % 180 == 179 && gDash.goalOn && game.mode == Game::PLAY && r.chance(.6f)) {
      const vec3 to = gDash.goal;
      W.stream(to, {0, 0, 0}, true);
      if (hero.riding() && hero.veh >= 0) {
        cars.v[hero.veh].p = onLand(to) + vec3{0, .5f, 0};
        cars.v[hero.veh].v = {0, 0, 0};
      } else
        player.toFoot(Player::freeNear(onLand(to), to.y + .5f), 0);
    }
    s.step(f % 240 == 0);
    snd.Mixer::render(l, q, 735);
    for (float v : l) mute += !std::isfinite(v);
    most = std::max(most, missions.st);
    if (f % (60 * 60) == 60 * 60 - 1) s.shot(fmt("monkey%d_%02d", seed, f / 3600).c_str());
  }
  printf("monkey       seed %d, %d jobs begun, %d done, furthest stage %d, sound: not numbers %d\n", seed, jobs, __builtin_popcount(missions.done), most, mute);
  bad += mute > 0;
  // What was reached must come back from the disk word for word.
  unlink((s.out + "/save.txt").c_str());
  saves.open(s.out);
  saves.start(true);
  const std::string was = Saves::text(saves.take());
  saves.quit();
  Saves other;
  other.open(s.out);
  const bool same = Saves::text(other.held) == was;
  printf("save         %zu bytes, %s\n", was.size(), same ? "comes back the same" : "COMES BACK DIFFERENT");
  bad += !same;
  other.off = true;
}

// Every stage of every job, one after the other, whether the one before is done or not: he is set down in the car it is about and at the goal, and random keys
// do the rest. The world's hash after each job shows whether the scripts still do the same.
static void jobs(Stage &s) {
  Rng r{77};
  for (int m = 0; m < DEF_N; m++) {
    s.play({-33, 0, -1}, 0, 10 + (float)m);
    missions.begin(m, true);
    for (int st = 0; st < 10; st++) {
      if (missions.cur != m) missions.begin(m, true);
      missions.scene.clear();
      if ((m == 4 || m == 9) && missions.race.gate.empty()) missions.raceStart(m == 4 ? RUN_BIKES : RUN_CARS, 1, 12);
      missions.next(st);
      for (int half = 0; half < 4; half++) {
        s.run(.4f, 0);
        if (missions.cur != m) break;
        if (Vehicle *c = missions.veh(half / 2); c && !hero.riding() && r.chance(.8f)) player.enter(missions.car[half / 2].i);
        if (gDash.goalOn && r.chance(.8f)) {
          const vec3 to = gDash.goal;
          W.stream(to, {0, 0, 0}, true);
          if (hero.riding() && hero.veh >= 0) {
            cars.v[hero.veh].p = onLand(to) + vec3{0, .5f, 0};
            cars.v[hero.veh].v = {0, 0, 0};
          } else
            player.toFoot(Player::freeNear(onLand(to), to.y + .5f), 0);
        }
        for (Key k : {K_UP, K_DOWN, K_LEFT, K_RIGHT, K_FIRE, K_KICK, K_OLLIE, K_OK}) s.hold(k, r.chance(.35f));
        s.run(r.r(.5f, 2.5f), 0);
      }
      hero.hp = 1;
    }
    for (int k = 0; k < K_COUNT; k++) s.hold((Key)k, false);
    printf("job %-2d       stage %d, done %x, world %016llx\n", m, missions.st, missions.done, (unsigned long long)worldHash());
    if (missions.cur >= 0) missions.fail("test");
  }
}

// Fingerprints of everything the program makes at the start or in the background, seen in the scenes or not: every sound, every tile of the city near and far,
// what lies in the memory of the graphics card (signs, vehicles, props) and a crowd of people dressed at random. One line for each kind of thing; the single
// ones go to parts.txt, so that two lists show what has changed.
static void parts(Stage &s) {
  FILE *f = fopen((s.out + "/parts.txt").c_str(), "w");
  if (!f) return;
  auto tell = [&](const char *what, const std::vector<uint64_t> &v) {
    Hash all;
    for (size_t i = 0; i < v.size(); i++) all(v[i]), fprintf(f, "%s %zu %016llx\n", what, i, (unsigned long long)v[i]);
    printf("part         %-8s %5zu  %016llx\n", what, v.size(), (unsigned long long)all.h);
  };
  auto each = [](int n, int threads, auto &&fn) {
    std::vector<uint64_t> v((size_t)n);
    std::atomic<int> next{0};
    std::vector<std::thread> t;
    for (int k = 0; k < threads; k++)
      t.emplace_back([&] {
        for (int i; (i = next++) < n;) v[(size_t)i] = fn(i);
      });
    for (auto &q : t) q.join();
    return v;
  };
  auto mesh = [](Hash &h, const Mesh &m) {
    h.raw(m.v.data(), m.v.size() * sizeof m.v[0]);
    h.raw(m.i.data(), m.i.size() * sizeof m.i[0]);
  };
  tell("sounds", each(SX_N, 4, [&](int i) {
         Hash h;
         auto n = std::make_unique<Noises>();
         for (auto &w : n->get(i)) h.raw(w.data(), w.size() * sizeof w[0]), h(w.size());
         return h.h;
       }));
  const int T = (int)W.tile.size();
  tell("tiles", each(2 * T, 4, [&](int i) {
         Hash h;
         auto k = std::make_unique<Kit>();
         const Tile &t = *W.tile[(size_t)(i % T)];
         i < T ? World::buildNear(t, *k) : World::buildFar(t, *k);
         mesh(h, k->mesh), mesh(h, k->glass);
         for (auto &q : k->sol) h((int)q.t), h.raw(&q.cx, 10 * sizeof(float)), h(q.surf), h(q.thin), h(q.np), h.raw(q.pt, sizeof q.pt);
         for (auto &q : k->rails) h.raw(q.p.data(), q.p.size() * sizeof q.p[0]), h(q.closed), h(q.surf), h(q.side), h(q.in);
         h(k->props.size()), h(k->emit.size()), h(k->lights.size());
         return h.h;
       }));
  tell("people", each(600, 1, [&](int i) {
         Rng r((uint32_t)i + 1);
         Look l = citizenLook(r);
         if (i % 3) {
           l.hatT = r.i(9), l.topT = r.i(7), l.hairT = r.i(10), l.bag = r.i(5), l.shoeT = r.i(3), l.beard = r.i(4), l.hold = r.i(3);
           l.wear = r.i(2048) & r.i(2048);
           l.belly = r.chance(.3f) ? r.f() : 0;
           for (bool *q : {&l.longS, &l.fem, &l.skirt, &l.stripes, &l.open, &l.glasses, &l.phones, &l.capBack, &l.hero}) *q = r.chance(.3f);
         }
         const Skel k =
             walkSkel({r.r(-9, 9), 0, r.r(-9, 9)}, r.r(-PI, PI), r.f(), r.r(0, 5), r.chance(.3f) ? r.f() : 0, r.chance(.2f) ? 1.f : 0.f, r.chance(.1f), l, i);
         Hash h;
         for (int lod = 0; lod < 3; lod++) {
           Mesh m;
           MB b(&m);
           drawPerson(b, k, l, lod);
           mesh(h, m);
         }
         return h.h;
       }));
  std::vector<uint64_t> buf, tex;
  std::vector<uint8_t> px;
  for (GLuint i = 1; i < 60000; i++)
    if (glIsBuffer(i)) {
      GLint n = 0;
      glBindBuffer(GL_COPY_READ_BUFFER, i);
      glGetBufferParameteriv(GL_COPY_READ_BUFFER, GL_BUFFER_SIZE, &n);
      px.resize((size_t)n);
      if (n) glGetBufferSubData(GL_COPY_READ_BUFFER, 0, n, px.data());
      Hash h;
      h.raw(px.data(), px.size());
      buf.push_back(h.h);
    }
  GLint major = 0, minor = 0;
  glGetIntegerv(GL_MAJOR_VERSION, &major);
  glGetIntegerv(GL_MINOR_VERSION, &minor);
  for (GLuint i = 1; i < 5000 && major * 10 + minor >= 45; i++)
    if (glIsTexture(i)) {
      GLint w = 0, hi = 0, d = 0, z = 0;
      glGetTextureLevelParameteriv(i, 0, GL_TEXTURE_WIDTH, &w);
      glGetTextureLevelParameteriv(i, 0, GL_TEXTURE_HEIGHT, &hi);
      glGetTextureLevelParameteriv(i, 0, GL_TEXTURE_DEPTH, &d);
      glGetTextureLevelParameteriv(i, 0, GL_TEXTURE_DEPTH_SIZE, &z);
      if (z || !w) continue;
      px.assign((size_t)w * (size_t)hi * (size_t)d * 4, 0);
      GLint kind = 0;
      glGetTextureLevelParameteriv(i, 0, GL_TEXTURE_RED_TYPE, &kind);
      const bool whole = kind == GL_INT || kind == GL_UNSIGNED_INT;
      glGetTextureImage(i, 0, whole ? GL_RGBA_INTEGER : GL_RGBA, GL_UNSIGNED_BYTE, (GLsizei)px.size(), px.data());
      Hash h;
      h.raw(px.data(), px.size());
      tex.push_back(h.h);
    }
  std::sort(buf.begin(), buf.end());  // workers finish in any order
  tell("buffers", buf);
  tell("textures", tex);
  fclose(f);
}

int main(int argc, char **argv) {
  Stage s;
  std::vector<std::string> want;
  const char *sound = nullptr;
  float ape = 0;
  bool all = false, work = false, fast = false;  // fast: no error checking by the driver, for measuring
  int seed = 1;
  for (int i = 1; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--out" && i + 1 < argc)
      s.out = argv[++i];
    else if (a == "--size" && i + 1 < argc)
      sscanf(argv[++i], "%dx%d", &s.w, &s.h);
    else if (a == "--audio" && i + 1 < argc)
      sound = argv[++i];
    else if (a == "--monkey" && i + 1 < argc)
      ape = (float)atof(argv[++i]);
    else if (a == "--seed" && i + 1 < argc)
      seed = atoi(argv[++i]);
    else if (a == "--parts")
      all = true;
    else if (a == "--jobs")
      work = true;
    else if (a == "--fast")
      fast = true;
    else if (a == "--no-draw")
      s.draw = false;
    else
      want.push_back(a);
  }
  for (auto &w : want)
    if (std::none_of(std::begin(SCENES), std::end(SCENES), [&](const Act &c) { return w == c.name; })) {
      fprintf(stderr, "There is no scene called %s.\n", w.c_str());
      return 1;
    }
  mkdir(s.out.c_str(), 0755);
  SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "offscreen", SDL_HINT_DEFAULT);
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    fprintf(stderr, "SDL: %s\n", SDL_GetError());
    return 1;
  }
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  if (!fast) SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
  SDL_Window *win = SDL_CreateWindow("harness", 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  SDL_GLContext ctx = win ? newestGL(win) : nullptr;
  if (!ctx) {
    fprintf(stderr, "OpenGL: %s\n", SDL_GetError());
    return 1;
  }
  printf("OpenGL %s on %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));
  if (!fast) glEnable(GL_DEBUG_OUTPUT), glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
  glDebugMessageCallback(onGl, nullptr);
  s.open();
  const auto t0 = std::chrono::steady_clock::now();
  game.init();
  if (s.draw) game.warm({s.fb, s.w, s.h}, 1);
  printf("started in %.1f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
  for (auto &c : SCENES) {
    if (((ape > 0 || all || work) && want.empty()) || (!want.empty() && std::find(want.begin(), want.end(), c.name) == want.end())) continue;
    c.play(s);
    s.shot(c.name);
  }
  if (s.draw && s.frames) {  // the pointer must land where the player points
    front.point(.5f, .25f);
    if (fabsf(front.mouse.x - ink.W * .5f) > .5f || fabsf(front.mouse.y - ink.H * .25f) > .5f) fprintf(stderr, "the pointer is at %.1f %.1f\n", front.mouse.x, front.mouse.y), bad++;
  }
  if (all) parts(s);
  if (work) jobs(s);
  if (ape > 0) monkey(s, ape, seed);
  if (sound) audio(s, sound);
  printf("%d pictures, %.1f s, OpenGL errors %d\n", s.frames, s.spent, glErrors);
  snd.stop();
  W.shut();
  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(win);
  SDL_Quit();
  return glErrors || bad ? 2 : 0;
}
