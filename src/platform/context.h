// Asks the driver for the newest OpenGL: 4.6, or 4.5 where a driver ends there (software screens). Everything the game uses is in 4.5.
#pragma once
#include <SDL3/SDL.h>

inline SDL_GLContext newestGL(SDL_Window *w) {
  for (int minor : {6, 5}) {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
    if (SDL_GLContext c = SDL_GL_CreateContext(w)) return c;
  }
  return nullptr;
}
