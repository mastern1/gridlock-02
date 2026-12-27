// The window, spoken to through SDL3.
#pragma once

#include <SDL3/SDL.h>

#include "platform/input.h"

struct Window {
  SDL_Window *win = nullptr;
  SDL_GLContext ctx = nullptr;
  Held held;
  Pacer pace;
  bool quit = false, ready = false, fresh = true, grabbed = false, busy = false, menus = true, ours = false;
  int pw = 1, ph = 1, beats = 1;
  float scale = 1, gx = 0, gy = 0;
  int asked = -1;  // full screen or not, as last asked of the system; -1: nothing is open
  double hidden = 0, touched = 0, turning = -9;  // fresh: the picture's place on the screen has changed; busy: a picture is being made; turning: when it was
                                                 // told to go to or from full screen: the system may take the keys away for a moment then. ours: the keys are
                                                 // ours as far as the events have been read; gx, gy: where the pointer was hidden; beats: the swap interval
  // Looking around with the mouse holds the pointer still and hides it. Afterwards it is where it was: SDL has moved its own idea of it all the while.
  void grab(bool on);
  bool full() const { return SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN; }
  bool seen() const { return !(SDL_GetWindowFlags(win) & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED)); }
  bool active() const { return SDL_GetWindowFlags(win) & SDL_WINDOW_INPUT_FOCUS; }
  bool inside(float x, float y, float edge) const;
  // The player has gone elsewhere: nothing stays pressed, the pointer is free and the street waits.
  void away();
  // ALT F4 in the middle of the game is asked for twice. The mouse and a logout are taken at their word.
  bool sure();
  void leave();
  [[noreturn]] static void fail(const char *what);

  void open();
  // Keys are taken by their place, so W A S D lie under the same fingers on every keyboard. What is printed on them differs: the system is asked, and the
  // keycaps on the screen say Z Q S D in Paris. Letters the game has no type for stay as they are.
  static void labels();
  // The picture for the task bar: a cab-yellow plate with the name on it.
  void icon();
  // Hands everything that has happened since the last picture to the game.
  void pump();
  void event(const SDL_Event &ev);
  // Follows the size of the window, the sharpness of its screen and the screen's beat.
  void place();
  // Full screen as the player wishes it, in the menu or with F11.
  void stretch();
  void show();  // the graphics chip gets its work before the wait, so that the picture is finished when its turn comes
  void picture();
  void report(double from, float work);  // for the display of speed
  void loading(float k);
  void run();
};
inline Window window;
