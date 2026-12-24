# Progress

**Branch:** `claude/relaxed-pascal-dbarek` (phase 1, finished). Next branch: `claude/phase-2-modules`.
**Phase:** 1 is done, 2 begins.

- Phase 1 checked: clean build (clang 18 and 23, gcc 13 and 16); 12 scenes looked at, 0 OpenGL errors, same world on
  every run; the real program on virtual X11 (with window manager) and Wayland screens: menu, play, mouse look, map,
  full screen, focus, ALT F4, clean exit; AddressSanitizer + UBSan clean, ThreadSanitizer clean in the game's code;
  sound recorded to a file and measured; save file written and read back; two independent reviews, findings fixed.
- Not testable here: real graphics chip and its speed, screens above 60 Hz, sound by ear, feel, a real Fedora.
- **Next step:** phase 2: commit the split tool, record the reference, move the sections one at a time.
