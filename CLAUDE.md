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
  prints a hash of the whole world per scene. `--monkey SECONDS --seed N` plays at random, `--audio FILE.wav`
  records. Exit code 0 = all its checks passed. Scenes: title skate ollie walk drive crash night moto bridge
  replay pause map.
- Memory checks: configure a second folder with `-DGRIDLOCK_SANITIZE=address,undefined` (or `thread`).

## Map of the code

`gridlock.cpp` - the whole game, in numbered sections (`grep -n '^//  [0-9]*\. ' gridlock.cpp`):
1 core math, 2 renderer and shaders, 3 signage and text, 4 the map, 5 the world, 6 characters, 7 vehicles,
8 audio, 9 driving and crashing, 10 computer drivers, 11 street life, 12 police, 13 skating, 14 the player,
15 replay and camera, 16 traffic, 17 pickups and places, 18 missions, 19 ink (lettering), 20 HUD,
21 city plan (map screen), 22 saved progress, 23 front end (menus), 24 game loop and window.
