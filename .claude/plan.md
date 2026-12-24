# Plan

**Goal:** GRIDLOCK '02 runs on Linux (Fedora 45 laptop, Wayland and X11) and behaves as on macOS; then the
74,500-line file becomes a proper multi-file project without changing behavior.

## Phase 0 - survey and memory files
Read the code, write CLAUDE.md and the three files in .claude/. Verified by: files pushed.

## Phase 1 - runs on Linux, still one file (branch `claude/relaxed-pascal-dbarek`)
1. Toolchain here: clang, SDL 3.4.2 built from Ubuntu's source package, Cairo, FreeType, Xvfb, weston.
2. Fonts: choose open fonts for the 12 Apple ones, put them in `assets/fonts/` with their licenses.
3. Painting (section 3, and its uses in 4, 5, 18-19): a small `Canvas` over Cairo with the Core Graphics
   calls the game uses; text as FreeType outlines.
4. Audio output: SDL3 audio stream calls the unchanged mixer.
5. Save folder: `$XDG_DATA_HOME/gridlock-02`, else `~/.local/share/gridlock-02`.
6. Window, input, loop (section 24): SDL3.
7. CMake build; texts that name the Mac ("CMD F") adapted.
8. Test program `tests/harness.cpp` (uses the author's GAME_TEST hook): scripted runs with fixed time steps,
   screenshots, audio to a WAV file, sanitizer runs.
9. README for Fedora; independent review; push; give the user the commands.

**Verified by:** clean build; real program under Xvfb (X11) and headless weston (Wayland) with software
OpenGL, keys sent to it; screenshots of menu, city, driving, skating looked at and compared with the author's
two Mac pictures; AddressSanitizer + UBSan runs; ThreadSanitizer where practical; audio rendered to a file and
measured; save file written and read back. Not testable here: a real GPU, speed, sound by ear, feel.

## Phase 2 - organize (branch `claude/phase-2-modules`, from the end of phase 1)
1. A tool (`tools/split/`) does the moving, not hand work: Clang tells it where every function begins and ends and
   who uses what; it copies the code unchanged and writes the headers. `tools/split/step.sh N` = sections 1..N.
2. One commit per section, in file order. The big `Kit` is spread over about 25 .cpp files in the step for section 5.
3. When gridlock.cpp is empty: remove the tool, tidy the build file, README, map in CLAUDE.md.
4. Only then break up the very large functions, in separate commits: 25 of them, by four workers in separate copies
   (rules: `tools/phase2/GUIDE.md`). Cut only where a function already has seams, move code without rewriting it.

**Verified by, after each step:** (a) every one of the 19,000 functions compiled without optimization is the same
machine code as in phase 1 (`asmcmp.py`); (b) `tests/scenes.sh` + `tests/same.sh`: 12 pictures, 23 world states, two
random plays of 5 minutes, save files and 10 s of sound are the same as in phase 1.

## Decisions (with reasons)
- **SDL3** for window, input, audio (asked for). **Cairo** for 2D painting: the game paints thousands of signs
  with a pen-and-fill API that maps one to one onto it. **FreeType** only reads glyph outlines, which Cairo
  fills: same method as Core Text at these sizes, and no text-layout library is needed.
- **Fonts are shipped and built into the program.** Apple's fonts may not be copied and Fedora has no equal
  set installed. Built in means the program is one file that runs from any folder and looks the same everywhere.
- **Clang is the compiler, not GCC.** C++ leaves open in which order arguments like `f(random(), random())`
  are worked out. Clang (Apple's compiler too) goes left to right, GCC usually right to left, so a GCC build
  would grow a different city than the author's.
- **OpenGL functions come straight from libOpenGL/libGL** (libglvnd exports every 4.1 core function), so no
  loader library is needed.
- **Full screen is F11** (CMD F does not exist on Linux keyboards); CTRL stays "fire" as on the Mac.
- **Letter pairs** ("AV" closer together) are applied to painted signs only, because the Mac did the same: the
  menus and the HUD set their letters one by one in the original too.
- **The pointer returns to where it was hidden** when mouse look ends, and a click that only brings the window back
  presses nothing. Both are how the Mac behaved; SDL needs help with it.
- **Screens above 90 Hz** ask SDL for two picture buffers instead of three, otherwise the "every second beat" mode
  drifts and stutters. Untested on a real fast screen.
- **A lost X server** (not Wayland) ends the program without a last save; saves happen every minute and after every
  event anyway, so nothing was built for it.
- **Why a tool splits the file:** 74,600 lines moved by hand would bring slips nobody can find. A tool can be checked
  as a whole, and can start again after every correction.
- **Shared objects** (`W`, `life`, `snd` ...) are `inline` variables in headers: C++17 then guarantees one copy and the
  same order of creation as in the one file. Checked with three different link orders.
- **Comparing needs exact rounding** (`-DGRIDLOCK_EXACT=ON`, for tests only, it is slower): otherwise the compiler rounds
  some numbers differently as soon as code moves, up to half a micrometre in a wall. With it, one file and modules
  give the same bits everywhere, so any difference is a mistake.
- **Tests fingerprint everything the program builds** (`--parts`) and force every stage of every job (`--jobs`): pictures
  only show what is in view, and random play reached 61% of the job scripts.
- **Sound may differ by 1/65536** in a few samples after the split: the compiler rounds what it works out beforehand
  differently. With that switched off (`-fno-builtin`) the sound is the same to the last bit.
