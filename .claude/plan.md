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

## Phase 3 - better picture quality (user, 2026-12-27) - branch `claude/realistic-models`
The user wants the quality of the whole game raised, starting with one trial: a realistic taxi made in Blender, put into the
game as it is, even if it looks odd among the simpler cars. The program is kept (no engine). This changes the look on purpose, so the
rule "rendering must behave as on macOS" no longer holds for what this phase replaces; driving, missions and sound stay the same.
1. Taxi model: `art/taxi.py` builds it in Blender (a script, so it can be changed and rebuilt). Done.
2. Asset trial: export it to a file, a small loader in the game, use it for `VK_CAB`; lighter versions for far cars; look at speed. Done.
3. The user played it: cars are good enough, what looks poor are the surfaces and the main character. Done.
4. Surfaces like real ones: asphalt, pavement, marble and stone, brick. Planned as one street first; the shaders are shared, so it came to the whole
   city at once. The user likes it. Wood, metal, clothes and roofs
   followed the same way. Done.
5. The main character, made in Blender. After the surfaces, because they fill the screen all the time and a new character has to move with the
   skeleton and all poses of the game, which is the bigger job. In the game since 2026-12-27.
- **The hero's body comes from MakeHuman** (CC0, used through its Blender add-on MPFB) and is bent into the measures of the game's skeleton, so all poses, the
  falling body and the replays work unchanged. Same clothes as before, so that he stays the same person. An ordinary slim skater, not an athlete (user).
- **The program moves him on the processor**, about 21,000 corners a picture: he goes into the same mesh as everybody else, no new kind of drawing needed.
- **Feet stand on what is drawn:** paving and paint lie up to 7 cm above the ground of the physics. The physics stays; only the pictures are lifted (`World::drawn`).
The user does not want us to worry much about the laptop getting warm; a good-looking game comes first. It must stay smooth, though.

- **Target 25,000-35,000 triangles near** was a guess: the game's cab has about 23,000 with its wheels, the new one 45,000.
  Kept: it costs about 1 ms per picture on the laptop.
- **The model is fitted to the game's car, not the other way round:** the exporter shortens it between the wheel arches (5.6 to 5.3 m), so that
  axles, collisions and driving stay as they are.
- **A small format of our own** (`.car`) instead of glTF: no library needed, and it is built into the program like the typefaces.
- **Lettering is that of 2002** ("N.Y.C. TAXI", fare panel, GRID 02 everywhere); the round "T" on the user's photos came later. No Ford badge.
- **Photos, CC0 only** (the user's rule, the repository is public): Poly Haven and ambientCG. Everything in 6 MB, 1024 x 1024 for each.
- **Only the pattern comes from the photo, the colour from the game** (`_c` is relative to the material's average): thousands of buildings keep their own
  colours. For bricks the joints are kept apart, or grey mortar would take on the colour of the brick.
- **`stb_image.h`** reads the JPEGs (one public domain file) instead of a new library to install.

## Phase 4 - rendering (talked over with the user on 2027-01-01, to start on a branch of its own once the falls are approved)
1. Table of measurements: card, processor, memory, picture; day, rain at night, crowd.
2. OpenGL 4.6 instead of 4.1 (the Mac's limit; the user wants the newest). Ask for 4.6, accept 4.5: software screens may stop there. The number alone brings no speed, it opens compute shaders, storage buffers, lasting mapped buffers, many
   draws in one call. Same picture before and after.
3. All drawing commands into one place, still OpenGL, same picture.
4. **People on the graphics card (important to the user)**, in this order, each measured, what does not help is taken out again: (a) bodies built once and kept on the card with a memory limit, only the bones are sent, computed once a picture for
   shadows and view; (b) people behind buildings are not built or drawn (today only the view cone is checked), worked out on the processor from the known buildings; (c) a time budget for movement: far people move every second picture or less;
   (d) the 320 far figures in a few draws. Bends at knees and elbows may look a little different: show pictures first.
5. Vulkan beside OpenGL, piece by piece until the picture is the same.
Steps 1 to 4b are done (2027-01-01), numbers in progress.md; 4c and 4d would bring under 0.3 ms a picture and wait.

**What two read-only studies of the code found (2027-01-01), for steps 2-4:**
- *OpenGL 4.6:* `libOpenGL.so.0`, which we link, exports everything up to 4.5 but none of the four new 4.6 functions (count-indirect draws, `glSpecializeShader`, `glPolygonOffsetClamp`): using one fails when linking. Shaders get `#version 450`. `--parts` hashes
  textures only from 4.5 on (`tests/harness.cpp`), so that line is new after the change. Version named in: `window.cpp`, `harness.cpp`, `main.cpp`, `render/gl.h`, README.
- *Drawing layer:* OpenGL is called only in `render/`, `paint/`, `ui/` and twice in `window.cpp`, always on the main thread. One header without GL types (`render/draw.h`), about 27 functions, one plain struct with the whole state, set in full each time. First remove what
  one part leaves for another: noise texture for the lettering, attributes 5-9 as constants (`still()`; Vulkan has nothing like it), depth test set only by the shadow pass, textures left bound by `makeTex`, `emptyVao` after `full()`. A buffer written several times in one picture
  (`ink`) must keep the old contents for earlier draws. The mirror mix reads the picture it writes: hardest piece for Vulkan.
- *People:* a crowd of 170 is about 127,000 corners, 6 MB sent for every picture and drawn 3.5 to 4.5 times. Bones alone would change coats and skirts (up to 20 cm at the hem), knees and elbows visibly. **So not joints but the rings of the body are sent** (64 bytes each, 0.3 MB a picture); a compute
  shader makes the finished corners once a picture, all passes stay as they are, and no mesh per look has to be kept. Order: timers for skeleton, figure, hero, upload; view test for cast, far bikes and police; hide people behind buildings with the existing `Veil` (move it before `life.draw`)
  and `W.ray`, but keep their shadows, the muzzle light and the old ranks for the level of detail; hero; rigid pieces (head, hair, hands, shoes: 65% of a near person); rings; coarse and far figures; far poses less often.
  Check by reading the corners back and comparing with `drawPerson` (under 1 mm). `W.drawn` walks all tiles for every person: worth fixing.
- Ideas come from Unreal's public documentation (skin cache, animation budget, City Sample crowds, occlusion). Its source is closed to the user's GitHub account and its licence does not fit this public repository: no line of it goes in. The user would like it read for
  ideas; agreed to begin with the documentation and come back to it if step 4 gets stuck. Unreal's Mass system is too much for under 500 people.
- Hiding people saves next to no memory: their data is small, the cost is building every visible body anew for every picture.

## Next steps (from the user's words of 2027-01-02), in this order, each only after the user's approval
1. **Hero's body:** the user dislikes the shape of the present one. Start again from a plain MakeHuman body with natural proportions, an ordinary slim skater. The skeleton takes the body's measures, not the other way round. Stages: body in Blender, body in the
   game, clothes, textures.
2. **Movements**, also of passers-by, who lean forward too much when walking.
3. **Better models and surfaces**, CC0 only: the aircraft of the museum (the user finds them very bad), grass, some wooden things, drain covers in the streets. Slowly, one after the other (the user).
4. **Recorded sounds** (list in progress.md).
5. **Vulkan, then motion vectors, TAA and DLSS:** for the water and the thin lines that still shimmer from afar, window edges above all (`BUILD/look windows` measures them).

## Proposals for later (user, 2026-12-27) - only noted, not to be started without a word from the user
- **Buildings from a kit made in Blender:** windows, doors, cornices, fire escapes, shop fronts; the game puts its buildings together from them, with a light version for far away. Begin with one
  street in Hell's Kitchen, pictures before and after, and a measurement of speed.
- **The story:** the user plays the 12 jobs, a summary of one page is written, then the jobs move to scripts in Lua. This would be the first library for scripts in the game and touches the rule
  "no gameplay features", so talk it over first.

**Libraries and tools (talked over 2026-12-25/26, not decided; from the notes that were only on `main`):** the shaders are text in `src/render/shaders.cpp`, lines up to 788 letters: files of their own, built in, read again while the
game runs (development only), would make work on them easier; Dear ImGui (not packaged in Fedora 45) as a panel to tune light and colours live; meshoptimizer (packaged); later FSR. RenderDoc (packaged, 1.45) shows how a picture is drawn step by step.
Not: another maths library (rounds differently, the comparison with the old version would be lost), a physics library (changes the feel), a glTF reader (`.car` and `.man` do the job).
City buildings are also collision and grind edges: a model replaces only the look.
