# Progress

**Branch:** `claude/phase-2-modules`. Phase 1 is finished on `claude/relaxed-pascal-dbarek` and stays as it is.
**Phase:** 2, moving the sections of gridlock.cpp into `src/`.

- Sections moved: 1 to 12 of 24 (last: police and armed people); every step compared with phase 1, all the same.
- How: `WORK=/some/folder tools/split/step.sh N` moves sections 1..N, builds and compares with phase 1. The reference is
  made once from phase 1's harness: `tests/scenes.sh build/harness $WORK/ref`.
- **Next step:** section 13.
