# Progress

**Branch:** `claude/phase-2-modules`. Phase 1 is finished on `claude/relaxed-pascal-dbarek` and stays as it is.
**Phase:** 2, moving the sections of gridlock.cpp into `src/`.

- Phase 1: done and pushed, including sanitizer runs, save round trip, sound to a file, compilers and two independent
  reviews (findings fixed). Not testable here: real graphics chip and speed, screens above 60 Hz, sound by ear, feel, a
  real Fedora.
- Trial: the Clang tool (`tools/split/`) split the whole file at once in a copy. All 19,238 functions are the same machine
  code as in the one file, and pictures, worlds, saves and sound are the same.
- For real, one section per commit:
- Sections moved: 1 to 24 of 24 (last: game loop + window); every step compared with phase 1, all the same.
- How: `WORK=/some/folder tools/split/step.sh N` moves sections 1..N, builds and compares with phase 1. The reference is
  made once from phase 1's harness: `tests/scenes.sh build/harness $WORK/ref`.
- In place: final build file, README, code map in CLAUDE.md, `--parts` and `--jobs` in the test program (92% of all lines are run).
- 25 very large functions are broken up, in separate commits; joined version: full check and memory checks clean.
- **Next step:** full check of the branch, speed against phase 1, independent review, then remove `tools/`.
