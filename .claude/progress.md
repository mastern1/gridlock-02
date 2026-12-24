# Progress

**Branch:** `claude/phase-2-modules`. Phase 1 is finished on `claude/relaxed-pascal-dbarek` and stays as it is.
**Phase:** 2, moving the sections of gridlock.cpp into `src/`.

- Phase 1: done and pushed, including sanitizer runs, save round trip, sound to a file, compilers and two independent
  reviews (findings fixed). Not testable here: real graphics chip and speed, screens above 60 Hz, sound by ear, feel, a
  real Fedora.
- Trial: the Clang tool (`tools/split/`) split the whole file at once in a copy. All 19,238 functions are the same machine
  code as in the one file, and pictures, worlds, saves and sound are the same.
- For real, one section per commit:
- Sections moved: 1 to 22 of 24 (last: saved progress); every step compared with phase 1, all the same.
- How: `WORK=/some/folder tools/split/step.sh N` moves sections 1..N, builds and compares with phase 1. The reference is
  made once from phase 1's harness: `tests/scenes.sh build/harness $WORK/ref`.
- Ready, but not in place yet (saved as patches in `tools/phase2/`, its README says how to go on):
  - more tests: `--parts` (every sound, city tile, sign, vehicle, person), `--jobs` (every stage of every job); they run
    92% of all lines, one file and modules give the same results;
  - final build file, README, code map.
- Breaking up 25 very large functions (four workers in copies): 24 are finished and saved as `tools/phase2/patches/work-?/`,
  B and D are complete (7 each, same as before in the full check). Who has what: `tools/phase2/README.md`.
- **Next step:** section 23.
- After section 24: put in the patches (command in `tools/phase2/README.md`), CLAUDE.new.md becomes CLAUDE.md, full check; then the workers'
  patches, a full check, memory checks, an independent review; then remove `tools/`.
