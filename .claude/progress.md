# Progress

**Branch:** `claude/phase-2-modules`. Phase 1 is finished on `claude/relaxed-pascal-dbarek` and stays as it is.
**Phase:** 2, moving the sections of gridlock.cpp into `src/`.

- Phase 1: done and pushed, including sanitizer runs, save round trip, sound to a file, compilers and two independent
  reviews (findings fixed). Not testable here: real graphics chip and speed, screens above 60 Hz, sound by ear, feel, a
  real Fedora.
- Trial: the Clang tool (`tools/split/`) split the whole file at once in a copy. All 19,238 functions are the same machine
  code as in the one file, and pictures, worlds, saves and sound are the same.
- For real, one section per commit:
- Sections moved: 1 to 16 of 24 (last: traffic); every step compared with phase 1, all the same.
- How: `WORK=/some/folder tools/split/step.sh N` moves sections 1..N, builds and compares with phase 1. The reference is
  made once from phase 1's harness: `tests/scenes.sh build/harness $WORK/ref`.
- In copies on this machine only, NOT pushed yet (lost if it is reclaimed; goes in once section 24 is moved):
  - more tests: `--parts` (every sound, city tile, sign, vehicle, person), `--jobs` (every stage of every job); they run
    92% of all lines, one file and modules give the same results;
  - final build file, README, code map;
  - four workers breaking up the 25 largest functions (started, none finished).
- **Next step:** section 17.
- After that: put in the tests and the tidy-up, remove the tool, check and put in the broken-up functions, a review.
