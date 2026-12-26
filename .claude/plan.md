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

## Phase 2 - organize (branch `claude/phase-2-modules`, from the end of phase 1) - done
A tool cut the file along its sections, one commit per section; then 25 very large functions were broken up, one commit
each; two independent reviews. The tool (`tools/split/`) and its notes were removed at the end; `git show 6cbc4ac:tools/...`
still has them.

**Verified by:** after each section, every one of the 19,000 functions compiled without optimization is the same machine
code as in phase 1, and pictures, worlds, random plays, saves and sound are the same; the broken-up functions with the
tests in CLAUDE.md, in builds with exact rounding.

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
- **The menu entry asks for the stronger graphics card** (`PrefersNonDefaultGPU=true`; the user wants NVIDIA, not Intel).
  Started from a terminal the game uses the default card, unless run with `switcherooctl launch -g 1`.

## Ideas for later (user, 2026-12-24) - not decided, do not start without being asked
The user finds the picture quality a bit low and would like it better some day. Two ways were named:
- keep this program and improve it: finer models made in Blender (needs a loader, today every shape is made by code), higher
  resolution and detail;
- rewrite the game with a game engine, for the quality. This would replace the rule "no game engine" in CLAUDE.md.
First step when it comes up: find out what looks low to the user (resolution, models, textures, light), then compare the
two ways in plain words with a small sample before deciding.

**Graphics options inside the game (user, 2026-12-25: wanted, but nothing is to be changed yet).** The user wants to raise and
lower the frame rate and similar settings by hand. The RTX 3050 reached 86-87 °C in the game, 66 °C at most with its
clock capped at 1200 MHz. The options page exists (`Front::options`, 6 entries, kept in the save file), so this is a second page:
- frame limit: today a screen up to 90 Hz gets its own rate; a faster one gets every beat when the card needs less than
  70% of a beat, else every second one (`Pacer::cost`). Unknown: how many Hz the laptop's screen has;
- resolution by hand or automatic: today it only drops when a picture takes over 13.5 ms (`R.budget`, `Renderer::pace`), never
  to keep the card cool; `R.lite` (no mirrors, no beams) exists and could be an option; edge smoothing (4x), shadows.
Measured with software OpenGL at 1280x720 (shares only, not a real card): main view 77-90% of the work, shadows 6-12% (up
to 1.1 million triangles while driving, more than twice the main view), puddle mirror up to 12%. 960x540 took about half.

**Libraries (answered 2026-12-25, not decided):** worth it for Blender models: a glTF reader (fastgltf or cgltf, neither is
packaged in Fedora 45) and meshoptimizer (packaged); Dear ImGui for tuning during development; later FSR 1. PNG needs none, SDL
3.4 reads it. Not: a math library (`core/math.h` has all that is used, 320 lines, used in 107 files, and another library
rounds differently, so the comparison with the old version would be lost), Jolt or another physics library (changes the feel),
a new renderer or engine before a small sample. City buildings are also collision and grind edges, not only looks: a model
replaces only the look. Start with one model.

**Proposed order (2026-12-26; the user understood it and said: wait, do not start yet).** The user wants whatever makes Claude's
work easier. New branch, so that the version the user plays stays as it is:
1. Tidy the shaders, useful with or without Blender: today they are text in `src/render/shaders.cpp/.h`, 206 lines longer than
   160 characters, the longest 788. Put them into readable files of their own, still built into the program, and let the game
   read them again while it runs (development only). The picture must stay the same: check with `same.sh`.
   With it Dear ImGui (not packaged in Fedora 45): a panel to tune light, colours and quality live; the user sends the values.
2. The graphics options above: frame limit, resolution, shadows, edge smoothing, reflections, all by hand.
3. glTF reader and meshoptimizer, with one first Blender model.
RenderDoc (packaged in Fedora 45, 1.45) shows how a picture is drawn step by step: for finding where the heat comes from.
GLM only if the renderer is ever rewritten.
