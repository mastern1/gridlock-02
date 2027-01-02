#include "platform/input.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

static int mapKey(int code) {
  static const std::pair<int, int> k[] = {{SDL_SCANCODE_W, K_UP},
                                          {SDL_SCANCODE_UP, K_UP},
                                          {SDL_SCANCODE_S, K_DOWN},
                                          {SDL_SCANCODE_DOWN, K_DOWN},
                                          {SDL_SCANCODE_A, K_LEFT},
                                          {SDL_SCANCODE_LEFT, K_LEFT},
                                          {SDL_SCANCODE_D, K_RIGHT},
                                          {SDL_SCANCODE_RIGHT, K_RIGHT},
                                          {SDL_SCANCODE_SPACE, K_OLLIE},
                                          {SDL_SCANCODE_J, K_KICK},
                                          {SDL_SCANCODE_K, K_HEEL},
                                          {SDL_SCANCODE_L, K_SHOVE},
                                          {SDL_SCANCODE_U, K_TRE},
                                          {SDL_SCANCODE_I, K_HARD},
                                          {SDL_SCANCODE_O, K_IMP},
                                          {SDL_SCANCODE_N, K_INDY},
                                          {SDL_SCANCODE_M, K_METHOD},
                                          {SDL_SCANCODE_Z, K_REPLAY},
                                          {SDL_SCANCODE_C, K_CAM},
                                          {SDL_SCANCODE_R, K_RESET},
                                          {SDL_SCANCODE_B, K_MUSIC},
                                          {SDL_SCANCODE_P, K_PAUSE},
                                          {SDL_SCANCODE_ESCAPE, K_PAUSE},
                                          {SDL_SCANCODE_TAB, K_HELP},
                                          {SDL_SCANCODE_F, K_ENTER},
                                          {SDL_SCANCODE_G, K_BOARD},
                                          {SDL_SCANCODE_H, K_HORN},
                                          {SDL_SCANCODE_E, K_ACT},
                                          {SDL_SCANCODE_Q, K_Q},
                                          {SDL_SCANCODE_X, K_X},
                                          {SDL_SCANCODE_V, K_V},
                                          {SDL_SCANCODE_T, K_T},
                                          {SDL_SCANCODE_1, K_1},
                                          {SDL_SCANCODE_2, K_2},
                                          {SDL_SCANCODE_3, K_3},
                                          {SDL_SCANCODE_4, K_4},
                                          {SDL_SCANCODE_5, K_5},
                                          {SDL_SCANCODE_RETURN, K_OK},
                                          {SDL_SCANCODE_KP_ENTER, K_OK},
                                          {SDL_SCANCODE_LSHIFT, K_MANUAL},
                                          {SDL_SCANCODE_RSHIFT, K_MANUAL},
                                          {SDL_SCANCODE_LCTRL, K_FIRE},
                                          {SDL_SCANCODE_RCTRL, K_FIRE},
                                          {SRC_LEFT, K_FIRE},
                                          {SRC_RIGHT, K_AIM}};
  for (auto &q : k)
    if (q.first == code) return q.second;
  return -1;
}
void Held::set(int src, bool d, Input &in) {
  if (src < 0 || src >= SRC_N || on[src] == d) return;
  on[src] = d;
  const int k = mapKey(src);
  if (d) in.any = true;
  if (k < 0) return;
  bool any = false;
  for (int i = 0; i < SRC_N && !any; i++) any = on[i] && mapKey(i) == k;
  if (any && !in.down[k]) in.hit[k] = true;
  in.down[k] = any;
}

void Held::none(Input &in) {
  memset(on, 0, sizeof on);
  memset(in.down, 0, sizeof in.down);
  memset(in.hit, 0, sizeof in.hit);
  in.mx = in.my = 0;
}

void Pacer::screen(double h) {
  if (!(h >= 24 && h <= 500)) h = 60;
  if (fabs(h - hz) < .5) return;
  hz = h;
  each = want ? want : h > 90 ? 2 : 1;
  rest = pause = kept = 0;
  mean = 0;
  owe = 0;
}

void Pacer::wish(int n) {
  if (n == want) return;
  want = n;
  each = n ? n : hz > 90 ? 2 : 1;
  rest = pause = kept = 0;
  mean = 0;
  owe = 0;
}

float Pacer::step(double t) {
  double dt = last > 0 ? std::max(0., t - last) : 1 / hz;
  last = t;
  if (dt > .05) {
    owe = 0;
    return .05f;
  }
  const double P = 1 / hz, n = std::max(1., floor(dt / P + .5));
  off += (fabs(dt - n * P) / P - off) * .03;
  if (off > .22) return (float)dt;  // off: how far from the beat it usually is; a machine that keeps no beat gets the plain time
  owe += dt - n * P;
  if (fabs(owe) > 2 * P) {
    owe -= dt - n * P;
    return (float)dt;
  }
  const double fix = clampf((float)(owe * .05), (float)(-.05 * P), (float)(.05 * P));
  owe -= fix;
  return (float)(n * P + fix);
}

void Pacer::cost(float ms) {
  if (hz <= 90 || want) return;
  const float P = (float)(1000 / hz);
  ms = std::min(ms, 2.5f * P);  // a tile that was loaded, a window that was moved
  mean = mean > 0 ? mean + (ms - mean) / 45 : P;
  if (rest > 0) rest--;
  if (each == 1) {
    if (++kept > 20 * hz) pause = 0;
    if (mean < 1.2f * P || kept < hz * .7) return;
    each = 2;
    rest = pause = std::min(std::max(pause * 2, (int)(hz * 2)), (int)(hz * 30));  // 4 seconds at first, a minute at most
    kept = 0;
  } else if (mean < .96f * P && rest <= 0) {
    each = 1;
    kept = 0;
  }
}

double Pacer::wait(double t) {
  double e = (each > 1 || loose) && flip > 0 ? std::max(flip + (each - .45) / hz, due + (each - .002) / hz) : t;
  if (e < t || e - t > .1) e = t;
  due = e;
  return e - t;
}

void Pacer::shown(double a, double b) {
  if (loose) {
    slip = b - a > .0015 ? slip + 1 : 0;
    if (slip > 10) {
      loose = false;
      slip = 0;
    }
  } else {
    slip = b - flip < .7 / hz ? slip + 1 : std::max(0, slip - 1);
    if (slip > 30) {
      loose = true;
      slip = 0;
    }
  }
  flip = b;
}
