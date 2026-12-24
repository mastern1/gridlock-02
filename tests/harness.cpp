// Plays short scripted scenes without a window and without a clock: every picture advances the game by exactly 1/60 s, so two runs of the same program can be
// compared. It writes a screenshot per scene, a line of numbers that sums up the state of the world, and what OpenGL complained about.
//
//   harness [--out DIR] [--size WxH] [--frames-scale K] [--no-draw] [--audio FILE.wav] [scene ...]
//
// Without scene names all of them are played, always in the same order.
#define GAME_TEST
#include "../gridlock.cpp"

static int glErrors = 0;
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
      game.draw(v, dt, fb, w, h, 1);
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
  int bad = 0;
  for (float v : x) {
    if (!std::isfinite(v)) bad++;
    else sum += v * (double)v, peak = std::max(peak, (double)fabsf(v));
  }
  printf("audio        %zu samples, rms %.4f, peak %.3f, not numbers %d\n", x.size(), sqrt(sum / x.size()), peak, bad);
  wav(file, x, 44100);
}

int main(int argc, char **argv) {
  Stage s;
  std::vector<std::string> want;
  const char *sound = nullptr;
  for (int i = 1; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--out" && i + 1 < argc)
      s.out = argv[++i];
    else if (a == "--size" && i + 1 < argc)
      sscanf(argv[++i], "%dx%d", &s.w, &s.h);
    else if (a == "--audio" && i + 1 < argc)
      sound = argv[++i];
    else if (a == "--no-draw")
      s.draw = false;
    else
      want.push_back(a);
  }
  mkdir(s.out.c_str(), 0755);
  SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "offscreen", SDL_HINT_DEFAULT);
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    fprintf(stderr, "SDL: %s\n", SDL_GetError());
    return 1;
  }
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
  SDL_Window *win = SDL_CreateWindow("harness", 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  SDL_GLContext ctx = win ? SDL_GL_CreateContext(win) : nullptr;
  if (!ctx) {
    fprintf(stderr, "OpenGL: %s\n", SDL_GetError());
    return 1;
  }
  printf("OpenGL %s on %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));
  glEnable(GL_DEBUG_OUTPUT);
  glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
  glDebugMessageCallback(onGl, nullptr);
  s.open();
  const auto t0 = std::chrono::steady_clock::now();
  game.init();
  if (s.draw) game.warm(s.fb, s.w, s.h, 1);
  printf("started in %.1f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
  for (auto &c : SCENES) {
    if (!want.empty() && std::find(want.begin(), want.end(), c.name) == want.end()) continue;
    c.play(s);
    s.shot(c.name);
  }
  if (sound) audio(s, sound);
  printf("%d pictures, %.1f s, OpenGL errors %d\n", s.frames, s.spent, glErrors);
  snd.stop();
  W.shut();
  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(win);
  SDL_Quit();
  return glErrors ? 2 : 0;
}
