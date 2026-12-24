# Progress

**Branch:** `claude/phase-2-modules`. Phase 1 is finished on `claude/relaxed-pascal-dbarek` and stays as it is.
**Phase:** 2, all code is in place; last checks.

- Phase 1: done and pushed, two independent reviews, findings fixed.
- Phase 2: all 24 sections moved out of gridlock.cpp (the file is gone), one commit each, every step the same as phase 1:
  machine code of 19,238 functions, pictures, worlds, saves, sound. Then 25 very large functions broken up, one commit each.
- Checked on the branch as it is now: full check (`scenes.sh` + `same.sh`: 14 files, 35 world states, sound, 4,985 built
  parts the same); AddressSanitizer + UBSan clean, start-up order included; clang 23 (Fedora 45's) without warnings and
  with the same worlds and pictures as clang 18; gcc 13 and 16 compile; same speed as phase 1; the real program on
  virtual X11 and Wayland screens: menu, play, mouse look, full screen, pause, clean exit.
- Running: two independent reviews of phase 2 (code the tests do not reach; structure and documentation).
- Not testable here: real graphics chip and its speed, screens above 60 Hz, sound by ear, feel. A real Fedora 45 only if
  the user allows this machine to reach dl.fedoraproject.org.
- **Next step:** fix what the reviews find, remove `tools/`, try README on Fedora 45 if possible, final push.
