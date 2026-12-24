# GRIDLOCK '02 - Linux port

A complete open-world driving and skating game in C++17, originally one macOS-only file by Bijan Bowen's
"Claude Opus 5.6 test" (upstream: OminousIndustries/gridlock-02, Unlicense). This fork ports it to Linux
(Fedora first) and then organizes it into modules. The user directs and playtests and does not know C++:
explain decisions in plain words.

## Memory (loads by itself)

@.claude/plan.md
@.claude/progress.md

Also: `.claude/error.md` - every real problem met so far, its cause, its fix, and what not to try again.

### Rules for the memory files

- At the start of a session and after every compaction, read plan.md and progress.md before doing anything.
  Read error.md before debugging.
- progress.md: update after every completed step, small or large, in the same commit as the code. Keep it
  short; replace old status instead of appending forever.
- plan.md: update only when a phase ends or the plan changes, with the reason.
- error.md: add an entry as soon as a problem is understood, not at the end.
- CLAUDE.md: change only when a command, the structure or a lasting rule changes.
- Only the main agent edits these four files. Subagents report back to it.

## Working rules

- Work on branches of this fork only, small clear commits, push after every completed step (this machine can
  be reclaimed). Never open anything on the original repository. No pull request unless the user asks.
- No gameplay features, no game engine, no physics library. Rendering, driving, skating, missions and sound
  synthesis must behave as on macOS.
- Minor choices: decide, and record the reason in plan.md. Ask only when a choice changes the game itself.
- In phase 2, never mix a move with a behavior change in one commit.
- Near a usage limit: update progress.md and push first.

## Build, run, test

- Build: `cmake -B build -G Ninja -DGRIDLOCK_TESTS=ON && ninja -C build` (packages: README.md; clang, not gcc).
- Play: `./build/gridlock`. Save file: `~/.local/share/gridlock-02/save.txt`.
- Test without a window: `./build/harness --out DIR [--size 480x270] [--no-draw] SCENE...` saves a picture and
  prints a hash of the whole world per scene. `--monkey SECONDS --seed N` plays at random, `--jobs` plays every stage
  of every job, `--parts` sums up every sound, city tile, sign, vehicle and person, `--audio FILE.wav` records.
  Exit code 0 = all its checks passed.
- **After every change that must not change the game:** build before and after with `-DGRIDLOCK_EXACT=ON`,
  `tests/scenes.sh build/harness DIR` (2 minutes) for both, then `tests/same.sh BEFORE AFTER`. These tests run 92% of
  all lines. Without GRIDLOCK_EXACT the compiler rounds some numbers differently when code moves.
- Memory checks: configure a second folder with `-DGRIDLOCK_SANITIZE=address,undefined` (or `thread`).

## Map of the code

`src/` has one folder per part of the game. The first line of every header says what the file is for, so
`head -qn1 src/*/*.h` is the full list. Big classes are written in several .cpp files beside their header.

- `main.cpp`, `platform/` - start, window, keys and mouse, screen rhythm (the only code besides `paint/canvas`,
  `audio/audio.cpp` and `save/saves` that knows it runs on Linux)
- `game/` - `Game` (one step, one picture), `Snap` (one moment of the world, for drawing and replays), `Hero`
- `core/math.h` - vectors, random numbers, keys, clock
- `render/` - shaders, meshes, light and weather, the passes of a picture, particles
- `paint/` - signs and posters: `canvas` (Cairo + FreeType), `atlas` (the sheet they are on), `ui` (screen text)
- `map/` - streets, land, lanes, signals, routes. `world/` - the city built from it: `Kit` builds one tile
  (`kit_*`, `city_*`, `west_*`, `east_*`, `jersey_*`, park, bridge, waterfront), `World` loads tiles and answers "what
  is here?"
- `vehicles/`, `physics/`, `traffic/`, `police/`, `life/` (passers-by), `characters/` (bodies, poses, seats)
- `skate/`, `player/`, `camera/`, `replay/`, `missions/`, `places/`, `save/`
- `ui/` - HUD, city map, menus, lettering. `audio/` - all sounds are computed at the start: `synth`, `noises`,
  `engines`, `studio` + `band` (radio), `mixer`, `ears` (what is heard from where)

Shared objects are `inline` variables in headers (`W` world, `cars`, `life`, `traffic`, `police`, `hero`, `sk8`,
`player`, `missions`, `snd`, `R` renderer, `gDash` messages). The world is only changed in `Game::tick`; drawing reads
the `Snap`.
