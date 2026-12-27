#include "platform/window.h"

#include <cairo.h>

#include <unistd.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "audio/audio.h"
#include "audio/ears.h"
#include "core/math.h"
#include "game/game.h"
#include "paint/canvas.h"
#include "render/gl.h"
#include "render/renderer.h"
#include "save/saves.h"
#include "ui/front.h"
#include "ui/ink.h"
#include "world/world.h"

// ---- the window, spoken to through SDL3 ---------------------------------------
static double now() { return (double)SDL_GetTicksNS() * 1e-9; }
void Window::grab(bool on) {
  if (on == grabbed) return;
  grabbed = on;
  if (on)
    SDL_GetMouseState(&gx, &gy);
  else if (active())
    SDL_WarpMouseInWindow(win, gx, gy);
  SDL_SetWindowRelativeMouseMode(win, on);
}

bool Window::inside(float x, float y, float edge) const {
  int w = 1, h = 1;
  SDL_GetWindowSize(win, &w, &h);
  return x >= edge && y >= 0 && x < w - edge && y < h - edge;
}

void Window::away() {
  held.none(game.in);
  front.press = false;
  if (now() - turning < 1) return;
  grab(false);
  if (ready && game.mode == Game::PLAY) {
    game.mode = Game::PAUSE;
    front.openPause();
  }
}

bool Window::sure() {
  if (!ready || (game.mode != Game::PLAY && game.mode != Game::REPLAY) || !(SDL_GetModState() & SDL_KMOD_ALT)) return true;
  if (game.mode == Game::REPLAY) game.endReplay();
  away();
  front.sel = (int)front.items().size() - 1;
  front.asked = true;
  return false;
}

void Window::leave() {
  static bool done = false;
  if (done) return;
  done = true;
  saves.quit();
  grab(false);
  SDL_HideWindow(win);
  snd.stop();
  W.shut();
  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(win);
  SDL_Quit();
}

void Window::fail(const char *what) {
  const std::string why = std::string(what) + "\n" + SDL_GetError();
  fprintf(stderr, "%s\n", why.c_str());
  if (SDL_WasInit(SDL_INIT_VIDEO)) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Gridlock '02", why.c_str(), nullptr);  // without a screen SDL crashes here
  exit(1);
}

void Window::open() {
  SDL_SetAppMetadata("Gridlock '02", "1.0", "gridlock-02");
  SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_TYPE_STRING, "game");
  SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");    // the window asks first, see sure()
  SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");      // a paused game does not keep the laptop awake
  SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE, "1");  // looking around follows the pointer speed of the desktop, as on a Mac
  if (!SDL_Init(SDL_INIT_VIDEO)) fail("SDL cannot open the screen.");
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
  SDL_GL_SetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, 0);  // never used here, and with SDL's wish for it some X11 drivers find no window at all
  // A fast screen gets a picture on every second beat, see Pacer. That needs a hand-over that waits for the beat, which Wayland gives with two buffers only.
  const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
  if (m && m->refresh_rate > 90) SDL_SetHint(SDL_HINT_VIDEO_DOUBLE_BUFFER, "1");
  SDL_Rect scr;
  if (!SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &scr)) scr = {0, 0, 1280, 800};
  double w = std::min(1440.0, scr.w * .92), h = std::min(w * .5625, scr.h * .9);
  w = h / .5625;
  win = SDL_CreateWindow("Gridlock '02", (int)w, (int)h, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
  if (!win) fail("The window cannot be opened.");
  SDL_SetWindowMinimumSize(win, 640, 360);
  ctx = SDL_GL_CreateContext(win);
  if (!ctx) fail("OpenGL 4.1 is not available on this computer.");
  SDL_GL_SetSwapInterval(1);
  SDL_RaiseWindow(win);
  icon();
  labels();
}

void Window::labels() {
  for (int i = 0; i < 26; i++) {
    const SDL_Keycode c = SDL_GetKeyFromScancode((SDL_Scancode)(SDL_SCANCODE_A + i), SDL_KMOD_NONE, false);
    ink.label[i] = (char)(c > 32 && c < 127 ? toupper((int)c) : 'A' + i);
  }
}

void Window::icon() {
  const int N = 512;
  std::vector<uint8_t> px((size_t)N * N * 4, 0);
  {
    Canvas g(N, N, px.data());
    Paint p{&g, (float)N, (float)N};
    auto edge = [&](float dy, float grow) {
      const double x0 = 50 - grow, y0 = 50 + dy - grow, x1 = 462 + grow, y1 = 462 + dy + grow, r = 92 + grow, q = PI / 2;
      cairo_new_path(g.c);
      cairo_arc(g.c, x1 - r, y0 + r, r, -q, 0);
      cairo_arc(g.c, x1 - r, y1 - r, r, 0, q);
      cairo_arc(g.c, x0 + r, y1 - r, r, q, 2 * q);
      cairo_arc(g.c, x0 + r, y0 + r, r, 2 * q, 3 * q);
      cairo_close_path(g.c);
    };
    for (int i = 0; i < 10; i++) {  // a soft shadow
      p.col({0, 0, 0}, .045f);
      edge(-8, 12.f - i * 2);
      g.fill();
    }
    p.col(rgb(0xfbb51c));
    edge(0, 0);
    g.fill();
    edge(0, 0);
    cairo_clip(g.c);
    for (int i = 0; i < 18; i++)
      for (int j = 0; j < 2; j++) p.fill((i + j) % 2 ? 0xf7f0de : 0x14131a, 50 + i * 23.f, 92 + j * 23.f, 23.5f, 23.5f);
    p.text("GRID", F_IMPACT, 196, 256, 366, 0x14131a, 344);
    p.text("LOCK", F_IMPACT, 196, 256, 218, 0x14131a, 344);
    p.disc(0xe5361f, 386, 122, 84, 76);
    p.text("'02", F_MARK, 134, 382, 124, 0xffffff, 136, 0, 0x14131a, 13, .12f);
    cairo_surface_flush(g.s);
  }
  for (size_t i = 0; i < px.size(); i += 4)
    if (const int a = px[i + 3])
      for (int c = 0; c < 3; c++) px[i + c] = (uint8_t)std::min(255, px[i + c] * 255 / a);
  if (SDL_Surface *im = SDL_CreateSurfaceFrom(N, N, SDL_PIXELFORMAT_BGRA32, px.data(), N * 4)) {
    SDL_SetWindowIcon(win, im);
    SDL_DestroySurface(im);
  }
}

void Window::pump() {
  SDL_Event ev;
  while (SDL_PollEvent(&ev)) event(ev);
}

void Window::event(const SDL_Event &ev) {
  Input &in = game.in;
  switch (ev.type) {
    case SDL_EVENT_QUIT:  // a logout, or CTRL C in the terminal
      quit = true;
      return;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      quit |= sure();
      return;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
      ours = true;
      return;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
      ours = false;
      away();
      return;
    case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
    case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
      if (ready) front.full = ev.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN;
      fresh = true;
      return;
    case SDL_EVENT_WINDOW_RESIZED:
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_MOVED:
    case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
    case SDL_EVENT_WINDOW_RESTORED:
    case SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED:
      fresh = true;
      return;
    case SDL_EVENT_KEYMAP_CHANGED:
      labels();
      return;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
    case SDL_EVENT_MOUSE_WHEEL:
      touched = now();
      break;
    default:
      return;
  }
  if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat &&
      (ev.key.scancode == SDL_SCANCODE_F11 || (ev.key.scancode == SDL_SCANCODE_RETURN && ev.key.mod & SDL_KMOD_ALT))) {
    front.full = !full();
    return;
  }
  if (!ready) return;
  if (ev.type == SDL_EVENT_KEY_DOWN) {
    if (!ev.key.repeat && !(ev.key.mod & SDL_KMOD_GUI)) held.set(ev.key.scancode, true, in);  // with the Windows key held it is a shortcut of the desktop
    return;
  }
  if (ev.type == SDL_EVENT_KEY_UP) {
    held.set(ev.key.scancode, false, in);
    return;
  }
  const bool down = ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN, up = ev.type == SDL_EVENT_MOUSE_BUTTON_UP, move = ev.type == SDL_EVENT_MOUSE_MOTION;
  const bool left = (down || up) && ev.button.button == SDL_BUTTON_LEFT, right = (down || up) && ev.button.button == SDL_BUTTON_RIGHT;
  if (up && left) held.set(SRC_LEFT, false, in);
  if (up && right) held.set(SRC_RIGHT, false, in);
  if (move && grabbed) {
    in.mx += ev.motion.xrel;
    in.my += ev.motion.yrel;
    return;
  }
  if (!ours || (move && ev.motion.xrel == 0 && ev.motion.yrel == 0)) return;  // a click that only fetches the window back presses nothing
  if (ev.type == SDL_EVENT_MOUSE_WHEEL) {
    if (game.mode == Game::TITLE || game.mode == Game::PAUSE) front.wheel += ev.wheel.y;
    return;
  }
  const float x = move ? ev.motion.x : ev.button.x, y = move ? ev.motion.y : ev.button.y;
  if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
    int w = 1, h = 1;
    SDL_GetWindowSize(win, &w, &h);
    front.point(x / std::max(1, w), y / std::max(1, h));
    if (down && left) front.press = inside(x, y, 0);
    if (up && left) {
      front.click = front.press;
      front.press = false;
    }
    return;
  }  // the menus and the map follow the pointer
  if (down && left && !grabbed) {
    if (game.mode == Game::PLAY && inside(x, y, full() ? 0 : 6)) grab(true);
  } else if (down && left)
    held.set(SRC_LEFT, true, in);
  if (down && right && grabbed) held.set(SRC_RIGHT, true, in);  // the first click only takes hold of the mouse; the rim is for changing the window's size
}

void Window::place() {
  int w = 1, h = 1;
  SDL_GetWindowSizeInPixels(win, &w, &h);
  w = std::max(1, w);
  h = std::max(1, h);
  const int beat = Front::beatsFit(front.beats, front.hz) ? front.beats : 0;
  if (!fresh && w == pw && h == ph && beat == pace.want) return;
  fresh = false;
  pw = w;
  ph = h;
  scale = std::min(1.f, 1700.f / pw);
  const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(win));
  pace.screen(m ? m->refresh_rate : 0);
  front.hz = (float)pace.hz;
  pace.wish(Front::beatsFit(front.beats, front.hz) ? front.beats : 0);
  R.budget = (float)(pace.want ? 1000 / pace.hz * (pace.want - .18) : std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82)));
}

void Window::stretch() {
  if (front.full == full()) {
    asked = -1;
    return;
  }
  if (now() - turning < 1) return;
  if (asked == front.full) {  // the system does not want to
    front.full = full();
    asked = -1;
    return;
  }
  asked = front.full;
  turning = now();
  SDL_SetWindowFullscreen(win, front.full);
}

void Window::report(double from, float work) {
  static double first = 0;
  static int n = 0;
  static float sum = 0;
  if (from - first > 2) first = from, n = 0, sum = 0;  // nothing was shown for a while
  n++;
  sum += work;
  if (const double d = from - first; d > .5) {
    front.speed = {(float)((n - 1) / d), sum / n, R.gpuMs};
    first = from;
    n = 1;
    sum = work;
  }
}

void Window::show() {
  double t = now();
  const double due = t + pace.wait(t);
  if (due > t) {
    glFlush();
    if (t = now(); t < due) usleep((useconds_t)((due - t) * 1e6));
    t = now();
  }
  SDL_GL_SwapWindow(win);
  pace.shown(t, now());
}

void Window::picture() {
  if (busy) return;
  busy = true;
  const double t0 = now();
  const float dt = pace.step(t0);
  stretch();
  place();
  R.fixed = front.sharp > 0;
  R.screenMirrors = front.mirrors;
  if (R.fixed) R.scale = 1, R.lite = false;
  game.frame(dt, 0, pw, ph, R.fixed ? Front::sharpOf(front.sharp) : scale * R.scale);
  const float work = (float)(now() - t0) * 1000;
  report(t0, work);
  pace.cost(std::max(work, R.gpuMs));
  if (pace.each != beats && !strcmp(SDL_GetCurrentVideoDriver(), "x11")) SDL_GL_SetSwapInterval(beats = pace.each);
  show();
  busy = false;
}

void Window::loading(float k) {
  pump();
  place();
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  front.loading(k, 0, pw, ph);
  SDL_GL_SwapWindow(win);
  if (quit) {
    leave();
    exit(0);
  }
}

void Window::run() {
  open();
  saves.open(Saves::folder());
  game.init([this](float k) { loading(k); });
  game.warm(0, pw, ph, scale, [this](float k) { loading(.95f + .05f * k); });
  game.in = Input();
  held.none(game.in);
  ready = true;
  picture();
  snd.start();
  while (!quit && !front.quit) {
    pump();
    const bool m0 = menus;
    menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
    if (menus)
      grab(false);
    else if (m0) {
      front.press = false;
      float x = 0, y = 0;
      SDL_GetMouseState(&x, &y);
      if (active() && inside(x, y, 0)) grab(true);
    }
    if (menus != m0) labels();  // back in the street the mouse looks around again
    const bool here = active(), see = seen();
    ears.away = !here || (hidden > 0 && now() - hidden > 1);
    if (!here) away();
    R.dozing = !see || !here ||
               (game.mode == Game::PAUSE &&
                now() - touched >
                    15);  // in the background and behind a locked screen there is no sound, and a menu that nobody touches needs no sixty pictures a second
    if (see) {
      hidden = 0;
      if (R.dozing) usleep(40000);
      picture();
    } else {
      const double t = now();
      if (hidden == 0) hidden = t;
      if (t - hidden > 1) away();
      usleep(50000);
      static int n = 0;
      if (++n % 10 == 0) picture();
    }  // nobody can see the window: two pictures a second keep the title in step
  }
  leave();
}
