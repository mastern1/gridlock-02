# GRIDLOCK '02 - Linux port

A complete open-world driving and skating game in C++17, originally one macOS-only file by Bijan Bowen's
"Claude Opus 5.6 test" (upstream: OminousIndustries/gridlock-02, Unlicense). This fork ports it to Linux
(Fedora first) and organizes it into modules. The user directs and playtests and does not know C++:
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
- What concerns only this project goes into these files, not into Claude's own memory (the user, 2026-12-28).
- Only the main agent edits these four files. Subagents report back to it.

## Working rules

- `main` always holds a version that works; merge into it only when the user says so. Work on other branches of this
  fork, small clear commits, push after every completed step (this machine can be reclaimed). Never open anything on the
  original repository. No pull request unless the user asks.
- No gameplay features, no game engine, no physics library. Rendering, driving, skating, missions and sound
  synthesis must behave as on macOS.
- Minor choices: decide, and record the reason in plan.md. Ask only when a choice changes the game itself.
- Never mix a move with a behavior change in one commit.
- Near a usage limit: update progress.md and push first.

## Build, run, test

- Build: `cmake -B build -G Ninja -DGRIDLOCK_TESTS=ON && ninja -C build` (packages: README.md; clang, not gcc). The
  cloud environment "gridlock-02" sets up its machines by itself; on any other Ubuntu 24.04 build SDL3 first, see the
  first entry of error.md.
- Play: `./build/gridlock`. Save file: `~/.local/share/gridlock-02/save.txt`.
- The user's laptop (Fedora 45, GNOME on Wayland, Intel + RTX 3050): the menu icon starts an installed copy on the NVIDIA
  card, so after a change `cmake --build build && cmake --install build --prefix ~/.local`. From a terminal:
  `switcherooctl launch -g 1 ~/.local/bin/gridlock`. When testing there, use another `XDG_DATA_HOME` to spare the user's save.
- **After every build or install on that laptop** check `grep Exec ~/.local/share/applications/gridlock-02.desktop`: it must name `gridlock-cool`, the user's own script that holds the graphics card
  at 1200 MHz while the game runs. If it does not, put it back and tell the user, also that GNOME may go on starting the old entry
  until the next login (seen on 2026-12-28); whether the limit is on shows `pgrep -f gridlock-cool` while the game runs. Never change the script or the limit without asking.
- Test without a window: `./build/harness --out DIR [--size 480x270] [--no-draw] SCENE...` saves a picture and
  prints a hash of the whole world per scene. `--monkey SECONDS --seed N` plays at random, `--jobs` plays every stage
  of every job, `--parts` sums up every sound, city tile, sign, vehicle and person, `--audio FILE.wav` records.
  Exit code 0 = all its checks passed.
- **After a change that must not change the game:** build before and after in a folder of its own
  (`cmake -B build-exact -G Ninja -DGRIDLOCK_TESTS=ON -DGRIDLOCK_EXACT=ON`), run
  `tests/scenes.sh build-exact/harness /tmp/before` and `/tmp/after`, then `tests/same.sh /tmp/before /tmp/after`. One run
  takes 3 minutes and 5 GB of memory: never two at once. It runs 92% of all lines. Without GRIDLOCK_EXACT the compiler
  rounds some numbers differently when code moves. Compare only runs from the same machine: another system's maths library
  gives other hashes. `tests/moved.py . COMMIT` lists what did not just move.
- The graphics card does not give the same picture twice to the last bit. For a change of the renderer: `SOFT=1 tests/scenes.sh` before and after (drawn by the processor, 2 minutes each), then `same.sh`; on the card `tests/near.py /tmp/before /tmp/after`.
- After a change to `characters/person.cpp` or `render/bodies.cpp`: `BUILD/look --no-draw --out DIR bodies` (people made on the card against the same made by the processor).
- What a picture costs: `BUILD/look --fast --no-draw --out DIR --size 1920x1080 bench` (12 s, `tests/bench.h`); let the card cool down before.
- **After a change that is meant to change the game:** run `tests/scenes.sh` once, it must end with exit code 0, and look
  at the pictures. The hashes will differ (they cover player, board, vehicles and passers-by).
- Pictures from any place: `python3 tests/look.py BUILD && BUILD/look --out DIR look feet cab hero hero2 fight` (scenes are listed in its first lines).
- Falling bodies in numbers (2.5 minutes) and pictures: `BUILD/look --no-draw --out DIR falls`, `BUILD/look --out DIR fallpics` (`tests/falls.h`), after any change in `characters/ragdoll`.
- After a change of shaders, depth or buildings: `BUILD/look --fast --out DIR --size 960x540 clashes` (surfaces that fight for one place, 15 s). After a change of falls also `BUILD/look --fast --no-draw --out DIR shapes` (legs bent as people can, 8 s);
  water's edge: `ladders` (all 181, 30 s), `deck`.
- The same on one sheet, after building: `tests/shoot.sh BUILD OUT.png 900x900 4 "chest carry" c_front c_side b_left` (picture names are in the scenes).
- Memory checks: a folder with `-DGRIDLOCK_SANITIZE=address,undefined` (or `thread`), run with
  `ASAN_OPTIONS=detect_leaks=0` (the graphics driver never frees 2,792 bytes).
- `clang-format -i` on changed files (`.clang-format`).

## Map of the code

`src/` has one folder per part of the game. The first line of every header, and of every .cpp without a header of its
own, says what the file is for: `grep -n '^//' src/*/*.h src/*/*.cpp | grep ':1:'` is the full list. Big classes are
written in several .cpp files; `grep -n 'Garage::draw' -r src` finds a part faster than guessing.

- `main.cpp`, `platform/` - start, window, keys and mouse, screen rhythm. Linux also shows in `audio/audio.cpp` (SDL),
  `paint/canvas` (Cairo, FreeType), `paint/atlas.cpp`, `platform/context.h`, `render/gl.h` and `save/saves` (files)
- `game/` - `Game` (one step, one picture), `Snap` (one moment of the world, for drawing and replays), `Hero`
- `core/math.h` - vectors, random numbers, keys, clock
- `render/` - shaders, meshes, light and weather, the passes of a picture, particles. Everything asked of the graphics card goes through `device.h`; only `device_gl.cpp` calls OpenGL
- `paint/` - signs and posters: `canvas` (Cairo + FreeType), `atlas` (the sheet they are on)
- `map/` - streets, land, lanes, signals, routes. x runs east, z south, y up, in metres; 47th Street is z = 0; `avX()`,
  `stZ()` give the middle of an avenue or street. `world/` - the city built from it: `Kit` builds one tile
  (`kit_*`, `city_*`, `west_*`, `east_*`, `jersey_*`, park, bridge, waterfront), `World` loads tiles and answers "what
  is here?" The East River front is in `jersey_bank`, the convention hall in `west_bryant`, the tall tower in
  `west_times_square`
- Vehicles: numbers of every model in `VEH[]` (`vehicles/vehicle.h`: power, top speed, grip) and `FEEL[]`
  (`physics/contacts.h`); cars of the traffic ignore both and follow the speed of their lane times `pace`
  (`traffic/traffic.cpp`). `Garage` is in four places: `vehicles/garage`, drawing in `characters/riders.cpp`, crashes and the
  step in `physics/damage.cpp`, running people over in `replay/stunts.cpp`
- Jobs: names, calls and pay in `DEF[]` (`missions/missions.h`), what is said and done in `missions/story.cpp`. The code counts
  from 0: the player's third job is number 2, `tenderChrome`. Shops, pick-ups and jumps are lists in `places/places.h`
- `vehicles/`, `physics/`, `traffic/`, `police/`, `life/` (passers-by), `characters/` (bodies, poses, seats)
- `skate/`, `player/`, `camera/`, `replay/`, `missions/`, `places/`, `save/`
- `ui/` - HUD, city map, menus, lettering. `audio/` - short noises are computed at the start (`synth`, `noises`),
  engines, tyres, weather and the radio (`studio` + `band`) while playing; `mixer`, `ears` (what is heard from where)

`art/` - models made in Blender 5.3 by scripts (`taxi.py`), with a photo studio (`studio.py`, `pictures.py`).
`art/export.py` (command in its first lines) writes `assets/models/*.car`, which the build packs into the program and `vehicles/car_file` reads:
after a change in `taxi.py` export, then build. So far only the yellow cab is made this way.
The main character: `art/hero.sh` does it all: `art/hero.py` (Blender with MPFB: `hero_body.py` the body, `hero_clothes.py` cloth simulation, shoes, beanie) -> a `.npz` -> `art/hero_paint.py` ->
`assets/models/hero.man` + `assets/surfaces/17..20`; `characters/hero_body` moves it by the 23 joints of `Skel`, `drawPerson` calls it for `Look::hero`. Commands in the first lines of both.
`art/surfaces.py FOLDER` makes `assets/surfaces/*.jpg` from the CC0 originals named in `SOURCES.md` there; `render/surfaces.cpp` loads them, the shaders
use them through `ph()`, `phn()`, `phGround()` (`shaders.cpp`). The game's own colour tints them. The repository is public: only CC0 material goes in.

Shared objects are `inline` variables in headers (`W` world, `cars`, `life`, `traffic`, `police`, `hero`, `sk8`,
`player`, `missions`, `places`, `snd`, `R` renderer, `gMap`, `gEnv` time and weather, `gDash` messages, `gEvents` what
happened in the last tick, `saves`, `game`). The world changes in `Game::tick` only, apart from loading tiles
(`Game::advance`) and the weather option (`Front::apply`); drawing reads the `Snap`.
