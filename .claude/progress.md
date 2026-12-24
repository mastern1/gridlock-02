# Progress

**Branch:** `claude/relaxed-pascal-dbarek` (phase 1)
**Phase:** 1, the port is written and runs; checking it.

- Done: painting on Cairo/FreeType, audio and window on SDL3, built-in fonts, CMake, test program
  `tests/harness.cpp`, README for Fedora.
- Checked: clean build with clang 18; 12 scripted scenes drawn with software OpenGL, looked at, 0 OpenGL errors, same
  world hash on every run; the real program on a virtual X11 screen and a virtual Wayland screen (menu, skating,
  mouse, F11, pause, clean exit on SIGTERM, save file written).
- Open: sanitizer runs, audio to a file, save round trip, newer Clang and GCC, independent review.
- **Next step:** run `build-asan/harness` and `build-tsan/harness`, fix what they find.
