# Progress

**Branches:** `main` = everything up to phase 4b (merged 2027-01-02, asked for by the user after playing it). `claude/fixes` = the faults the user found on 2027-01-02, **not to be merged before the user has played it and approves**.
Kept as they are: `claude/relaxed-pascal-dbarek` (phase 1, one file), `claude/phase-2-modules`, `claude/realistic-models`, `claude/ragdoll`, `claude/renderer`. The Mac original is commit 844c4c4.
- **The user's word of 2027-01-02:** performance of the new renderer under the 1200 MHz limit is excellent. The falls were not approved as finished: legs and middle of the hero crumple when he falls.
- **`claude/fixes` (2027-01-02): all faults of that day done, installed on the laptop, waiting for the user to play it.** Causes in error.md, pictures before/after in `~/.cache/gridlock-art/fixes`, the version before: `main`, or `~/.cache/gridlock-art/gridlock-renderer`.
  - Far things that came and went: depth scale turned around; surfaces in one plane separated (corner stones, posters, quay edge, half-open shutters, deck). `BUILD/look clashes`, 120 street corners: 176,000 -> 45,000 pixels, the rest thin edges that only TAA can calm.
  - Black dots on pavements and broken black lines around far windows: gone (a fault in the shader, not the photo and no cracks).
  - Window edges (asked for by the user): the broken black lines were the same fault as the dots, gone. On painted walls trim and reveals now blend with the bricks instead of switching them off. What is left are frames and reveals thinner than a pixel, no
    surfaces in one plane: 8 samples a pixel instead of 4 calm them by 15-40% for 1-2 ms more on the card, which would cost the 144 pictures; not done, TAA is the answer.
  - Automatic frame rate: 72 -> 144 pictures a second under the limit at full sharpness, 130 in a crowd in rain at night (three picture buffers instead of two; the average decides).
  - Flight deck without holes, its light slab gone; 180 of 181 ladders can be climbed from the water (not the one at x -1268, z -347 on the Jersey side, something stands above it); barge off pier 50 is solid; crawl goes forward; new foam; graffiti no longer squashed or on top of each other.
  - Falls: thighs wrung 26-53% of the time -> 0-2%; skateboard falls use `Ragdoll` too; damage the same, ways before a cab at 8 / 12 / 16 m/s 8.3 / 14.3 / 28.0 -> 9.3 / 15.5 / 27.5 m (+-5%).
  - Checked: `scenes.sh` exit 0, ASan + UBSan clean, an independent review (three findings, fixed). A picture costs the card about 0.3 ms more by day, the processor the same.
**Phase:** 1 and 2 are done and played by the user. Phase 3 (plan.md): the Blender taxi, photographed surfaces and the new main character are in the game. The user played all of it on 2026-12-27 and is happy with it.

- Checked on this branch: `scenes.sh` + `same.sh` the same as before the reorganization (14 files, 35 world states, sound,
  4,985 built parts); AddressSanitizer + UBSan clean; clang 18 and 23, gcc 13 and 16 compile; same speed as phase 1; the
  real program on virtual X11 and Wayland screens; two independent reviews of each phase, findings fixed.
- README tried word for word on a real Fedora 45 (Docker image, Clang 23.1.8, SDL 3.4.22, Mesa 26.3.2): all packages exist,
  both branches build without warnings, the program plays on Fedora's Wayland and X11 (virtual screens).
- The user's cloud environment "gridlock-02" installs the tools and SDL3 at the start of a session (script tested on an empty
  Ubuntu 24.04, not yet by a real new session) and may reach dl.fedoraproject.org.
- On the user's laptop (Fedora 45, GNOME on Wayland, Intel + RTX 3050, driver 620.85): builds in 17 s, starts and draws on the
  NVIDIA card (seen in nvidia-smi); menu entry installed in ~/.local. The user: "works great".
- For the user to decide: a grind on the BMX does not count for the second stage of the first job, although the original
  code looks as if it should (`Missions::blockParty`, `story.cpp`). Left as in the original.
- Taxi (phase 3, steps 1 and 2 done): `art/taxi.py` -> `art/export.py` -> `assets/models/taxi.car` -> `vehicles/car_file` replaces what
  `CarBuild` made for `VK_CAB`. 45,538 triangles near (within 30 m), 11,948 beyond; past 140 m and for collisions the old outline.
  Doors, hood, trunk, bumpers, lamps, glass and wheels come off and bend as before. Physics numbers untouched.
- Checked: `scenes.sh` all seven parts exit 0, ASan + UBSan clean (title, drive, crash), pictures day, night, crash, near and far.
  Speed on the laptop's NVIDIA card at 1080p: 11.0 ms per picture and step, 9.8 ms with the old taxi.
- Known: all cabs show GRID 02 (the user wants it), none carries a roof advert any more, fare prices are from memory. `art/taxi.blend`
  is a few millimetres behind the script (grille and lettering); rebuilding in Blender replaces the collection "Taxi 2002".
- The user played it (2026-12-27): cars are nice as they are, also the generated ones. Reported and fixed: feet sinking into cars, the car hopping at
  high speed (error.md). The laptop's screen runs at 144 Hz with a variable rate; the game shows 72 pictures a second on it.
- The user's reference photos lie untracked in the project folder: other people's pictures, never commit them.
- Real surfaces (phase 3, step 4), 2026-12-27: ten CC0 photos on streets, sidewalks, pavers, brick, stone, marble and granite in the whole city. Costs about
  1.1 ms a picture on the NVIDIA card (11.2 instead of 10.2 at 1080p); compiles and runs on the Intel chip too (25 ms there). `scenes.sh` exit 0.
  Before and after: `art/surfaces-*.jpg`. Then wood, bark, painted metal, denim, jersey, roofing felt (layers 10-16). Still plain: grass.
- Seen, not touched: thin dotted black lines around windows and awnings in test pictures, also before phase 3.
- The user's verdict on the surfaces (2026-12-27): very happy, no change to asphalt and brick asked for.
- Feet and doormats (2026-12-27): paving, paint and mats are drawn 3-70 mm above the ground of the physics; `Overlay` / `World::drawn` lifts player, passers-by and
  board onto them. The shoe bends at the ball (`bendL/R` in `BodyIn`, carried in `J_SOL/R`). Doormats are real mats now (`Kit::doormat`).
- Main character from Blender (2026-12-27): 35,400 triangles near, 7,400 far. The user played him: clothes and feet are excellent, the chest was too big, twice. Now
  slim: sliders lowered (`BUILD` in `hero_body.py`), `flat()` takes depth out of the chest (tee 26.5 -> 20.7 cm), shoulders 34 mm further in and 26 mm
  further ahead than the poses have them (they looked pulled back), thinner sleeves. Known: laces are mostly hidden by the jeans.
- The board is carried under the arm (2026-12-27): between forearm and side, fingers under its edge (`Player::carried`, `Player::hold`); it used to stick to the outside of
  the forearm. Pictures: `BUILD/look carry`.
- Shop fronts (2026-12-27): panel, stone and header lay in the same plane at every doorway and showed through each other. Now they lap by `LAP`, and a pillar reaches a
  door next to it. `BUILD/look fight` finds such places in the whole city (63,500 -> 20,000 pieces; what is left is mostly brownstone steps in two like shades and floors
  inside shops). Checked: `scenes.sh` exit 0, ASan + UBSan clean, 12.1 ms a picture at 1080p.
- Chest, tee and collar (2026-12-27, late evening): chest 1.4 cm further ahead; tee 8 cm longer, straight down instead of narrow at the waist, sleeves to the elbow; the
  collar is a ribbed band of its own (`crew()` in `art/hero_clothes.py`: its line around the neck; `HEM` there and in `hero_paint.py`: where the tee ends). Shoulder skin under the tee is
  cut away (it came through with a raised arm). Checked: `scenes.sh` exit 0. Pictures: `art/game-hero-tee.jpg`, `BUILD/look collar`. The user has not judged it yet; the version before: `hero-liked.npz` in
  the cache folder below, model in git (15e5b21).
- Picture settings (2026-12-27, night): the options have a second sheet, PICTURE: full screen (kept for the next start), frame limit (automatic, 48, 72, 144 on the user's screen: beats of the
  screen, `Pacer::wish`), sharpness (automatic, 70, 85, 100% of the screen's resolution), reflections of the screen on wet ground, frame rate display (pictures a second, ms of graphics and processor).
  `Front::option`, taken over in `Window::place`, `stretch`, `picture`; kept in the save file. Tried in the real program on a virtual 144 Hz screen (`mutter --headless --wayland --no-x11
  --wayland-display NAME --virtual-monitor 1920x1080@144`; it gives a window no focus, so the game dozes there unless `Window::active` says true): all of them do what they say; 144 gave 110-134 on the title.
  Not done: quality of shadows as a setting. The first start with an older save file leaves a copy `save.bad.txt`, as with every new version; the game itself goes on.
- The user's icon starts `gridlock-cool` (card held at 1200 MHz); an install had overwritten it, put back on 2026-12-28. The install now keeps the command of an existing entry. Measurements in these
  notes were made without that limit.
- **Rendering, talked over with the user, not started:** the game is a hobby to see what AI can do: best picture for the least load on graphics card and processor. The user wants a complete
  Vulkan renderer next to OpenGL, the game chooses by what the computer supports, on a branch of its own; to be started another day. Order: table of measurements (card, processor, memory, picture;
  day, rain at night, crowd), drawing commands into one place, shaders written once for both, Vulkan piece by piece until it gives the same picture, then motion vectors, TAA, DLSS, rays. DLSS files stay out of the repository (licence).
  Measured on the RTX 3050 at 1920x1080: day 6.3 ms, rain at night 9.1 ms on the card, about 80% of it the main view; full screen draws at 1700x956.
  The user sees the frame rate drop a lot with many people and cars (2026-12-28). Measured standing still, 1920x1080, without the card limit, about 70 people and 58 cars: processor 5-6 ms (world 0.7, people
  and player built and sent anew every picture 2.3-2.6, renderer with all its calls 1.5-2.1), card 4.2 ms by day and 9.1 at night on Times Square. Vulkan alone can only shorten the renderer's part; moving the people on the
  card (possible in OpenGL too) and DLSS promise more. Not measured: driving fast (loading tiles), the 1200 MHz limit. Asked the user for the line of "Show frame rate" when it drops.
- **Falling bodies (branch `claude/ragdoll`, from the user's `ragdoll-fix.patch`, 2027-01-01): done, reviewed, installed on the laptop (2027-01-01, 2 o'clock); waiting for the user to try it; merge only after approval.** The program and save file from before: `~/.cache/gridlock-art/*-before-falls*`.
  Weights per joint (`EASE`), braking between neighbouring joints without the turning of the whole body (`Ragdoll::brake`), blows corrected so that they push the whole body as before, somewhat more grip on the ground (.62) and less on cars (.26), knocks of light
  feet and hands count for less in damage, and a body that lies still sleeps until something touches it. Differs from the patch: head .5 instead of .8 (keeps the neck from getting shorter), the old spread of a blow (spreading brought nothing for the bones), no neck rule.
  Measured with `BUILD/look --no-draw --out DIR falls` (`tests/falls.h`, about 2.5 minutes), before -> now, 24 angles: punch 0.89 -> 0.88 m, bat 1.73 -> 1.66, shot in the leg 0.69 -> 0.74, real cab at 8 / 12 / 18 m/s (700 each) 7.1 / 13.4 / 33.6 -> 7.9 / 13.7 / 31.6 m
  (+-5%), bones off their length about a fifth less, turning left after half a second in the air 80 -> 88%, neck in the hardest thrown fall .74 -> .77 (motorcycle .60 -> .75). Damage of a player thrown by a car at 10 / 14 / 18 m/s .007 / .038 / .097 -> .011 / .045 / .092.
  `scenes.sh` exit 0, ASan + UBSan clean, pictures of car, punch and bat looked at (`fallpics`). An independent review found no fault in the maths; what it found in the damage, the real cab and creeping bodies is fixed.
  Skate bails have a solver of their own (`Skater::ragdoll`), untouched; only getting up early goes over to `Ragdoll`.
- **The user's word for the night of 2027-01-01 (was going to sleep): work on alone, in the order of phase 4 in plan.md, everything that needs no question: measurements, OpenGL 4.6, drawing layer, people on the graphics card.
  Merging comes last, once the user has tried it and no problems are found.** Agents allowed, models and effort shared out sensibly (lists: Haiku; reading code, comparing pictures: Sonnet; reviews and hard faults: Opus). The renderer goes on a branch of its own; the copy installed on the laptop gets only the falls, so that the user can judge them alone.
- **Rendering, phase 4 (branch `claude/renderer`).** Step 1 done: `BUILD/look --fast --no-draw --out DIR --size 1920x1080 bench` (`tests/bench.h`, 12 s). RTX 3050 without the 1200 MHz limit, OpenGL 4.1, ms per picture:

  | place | card | processor | world | player | people | send | render |
  |---|---|---|---|---|---|---|---|
  | street, day | 5.7 | 4.7 | .59 | .36 | .78 | .99 | 1.64 |
  | crowd, day | 6.1 | 5.5 | .65 | .37 | 1.25 | 1.46 | 1.42 |
  | crowd, rain at night | 13.0 | 6.6 | .66 | .38 | 1.41 | 1.87 | 1.84 |
  | old quarter | 7.8 | 5.2 | .55 | .37 | .84 | 1.00 | 2.13 |
  | driving | 7.4 | 4.2 | .63 | .36 | .46 | .73 | 1.72 |

  The card gets 84-87 degrees and slows down: a second run right after is about 10% slower on the card, the processor's numbers stay within 5%. "send" is `brew` + upload of everything that moves. In rain at night the card is what holds the picture up, so moving
  people helps the processor only; the card needs something else (main view, 4x MSAA).
  Step 2 done: OpenGL 4.6, or 4.5 where the driver ends (`platform/context.h`), shaders `#version 450`. The same picture to the last bit on the software screen (`SOFT=1 tests/scenes.sh`), within one step of 256 on the RTX 3050 (two runs of one program differ as much:
  `tests/near.py`), same speed; resident memory about 70 MB more (driver). The real program opens on a virtual Wayland screen.
  Step 3 done: the drawing layer, `render/device.h` (no word of OpenGL in it) and `render/device_gl.cpp` (the only file that calls OpenGL; the test programs call it too). `dev::state` sets the whole state each time, meshes of the city are drawn as one instance that stands still
  (first entry of `Renderer::iv`), corners' layouts are kept once per kind instead of once per mesh. Software picture the same to the last bit, `render` 5% faster, 70 MB less memory.
  Step 4a done: people on the card (`render/bodies`, compute shaders in `bodies.cpp`). `drawPerson` sends rings, rigid pieces and the hero's bones when the `MB` has a `card`; trim, bags, balls and boxes (4% of the corners) and people inside cars (`carArt.crew`) are still made
  by the processor. `BUILD/look --no-draw --out DIR bodies` compares both ways corner by corner: 0.07 mm apart at most, no colour or triangle different. Pictures: one to three pixels in 130,000 differ. Processor per picture before -> now, OpenGL 4.6: street 4.7 -> 3.2 ms,
  crowd by day 5.5 -> 3.5, crowd in rain at night 6.5 -> 4.0, old quarter 5.0 -> 3.6, driving 4.1 -> 2.9. The card needs up to 0.4 ms more. Next: 4b people behind buildings, 4c far people less often, 4d far figures (`drawFar`, balls and boxes of `small`).
  Step 4b done: whoever stands with his shadow wholly behind buildings is not built (`Renderer::behold` hangs the veil before people are drawn, `Renderer::behind` asks it). `BUILD/look --out DIR --size 960x540 hiding`: 60 places with and without, 39% of the people left out, no pixel
  different. Processor now: street 2.9, crowd by day 2.8, crowd in rain 3.4, old quarter 3.5, driving 2.7 ms. `W.drawn` looks only at the tiles of its neighbourhood.
  Its review found who was hidden wrongly (people outside the picture whose mirror image shows, bodies flying, owners of dogs far ahead, on bridges) and a missing barrier: fixed, 34% left out now.
  Distances first (not in the plan, for the card): timing the passes showed 70% of the card's time in the solid surfaces of the main view. `mainView` now draws walls, people, cars and ground once for the depth alone, then paints only what is seen. Card before -> now: street 5.7 -> 5.1 ms,
  crowd by day 6.1 -> 5.1, crowd in rain at night 12.9 -> 9.7, old quarter 7.5 -> 6.4, driving 7.0 -> 5.4. The pass itself changes no pixel (software and card); the `invariant` it needs moves edges by less than a pixel, seen only where surfaces nearly touch far away.
  **All of tonight together, before -> now: processor 4.1-6.6 -> 2.7-3.4 ms, card 5.7-13.0 -> 5.1-9.7 ms.** Checked: `scenes.sh` exit 0 and the same worlds, ASan + UBSan clean with drawing, Intel chip, real program on a virtual Wayland screen.
  To try without touching the installed game: `switcherooctl launch -g 1 ~/.cache/gridlock-art/gridlock-renderer` (without the 1200 MHz limit). **Merged into `main` on 2027-01-02; what comes next: end of plan.md.** Not measured: under the limit, on his 144 Hz screen.
  4c and 4d not done: people cost 0.4-0.5 ms a picture now, sending 0.2; what holds the picture up is the card.
  An independent review of steps 2 and 3 found one fault (no mouse in menus and on the map), fixed; the harness now checks the pointer.
- Seen, not touched, also in the original: in about 1 of 30 motorcycle falls near walls a bone is torn to twice its length or far more for a moment (12 of 360 before, 5 to 8 of 360 now). Cause not looked for.
- README rewritten on 2027-01-01 (fork of the YouTuber Bijan Bowen's game, AI experiment, work in progress). On `main` since 2027-01-02.
  Its pictures are partly old (cab without the new surfaces); the user: no hurry, renew them now and then once the renderer is done.
- Public or private repository (2027-01-01): the user would rather not have had to upload the game. Explained: stay public, a new private repository, or local only (a public fork cannot be made private). No decision; until then public, pushed as before.
- `clang-format` is not installed on the laptop (Fedora: `clang-tools-extra`); lines kept under 160 by hand.
- **Next steps, asked for by the user on 2026-12-27, in this order** (1 and 2 came with the user's list from another Claude):
  1. **Real recorded sounds, talking people first**, then engine start, doors, crashes, running engines last. Today's sound like an old Nintendo game to the user. The game has no sound files yet
     (`audio/synth`, `noises`; talking: `Scene::chat`, `Mixer::babble`). CC0 only; let the user hear samples before anything goes in. **freesound.org and opengameart.org forbid Claude in robots.txt, itch.io
     blocks it: the user downloads by hand**, then look at the files here. Read on their pages as CC0: freesound 552120 (New York street, 5 min), 380080 (20 people chatting, English voices, 3 min), 556976
     (man screaming, 14 s), 12 clips shown of pack 43317 (Sadiquecat, male reactions; the rest of the pack not looked at). Said to be CC0, page not read: freesound 724211 (woman's grunts); opengameart "Voice Clip Packs for Visual Novels
     and RPGs", "Voiceover Pack (40+ lines)", "100 CC0 SFX" 1 and 2, "Crash Collision", "Car engine start 01" (node/93658), "racing car engine sound loops".
     Idea for the use: mixed talk from afar, short words when the player comes close to or bumps into somebody.
  2. **Movements more like a real person.** Falling is very good already, the user only wants it finer. `characters/poses.cpp` (`moveBody` walk and run, `walkSkel` passers-by,
     clips `CL_*`), `player/player_draw.cpp` (`standing`), `characters/ragdoll`. This changes the look only: speeds, reach and timing of driving, skating and fights stay.
     Ask or show a comparison before going far: the user has not said which movement bothers most.
  Other ideas, not asked for: passers-by in the quality of the hero, grass.
- **To rebuild the hero:** `art/hero.sh` (one minute, fetches what is missing; tried from an empty folder), `art/hero.sh paint` for colours only. Jeans and tee do not come out the same in
  every run (everything else does), so look at the pictures each time; the version the user likes is the one in git. Pictures: `tests/shoot.sh` (example in its first lines), scenes `chest collar carry hero hero2`.
- Kept outside git, only on the laptop: `~/.cache/gridlock-art/hero` (MPFB, MakeHuman parts, `hero.blend` to look at him, `hero.npz`, `hero-liked.npz`), `~/.cache/gridlock-art/surfaces` (the original photos
  for `art/surfaces.py`; all can be fetched again, see SOURCES.md). Test builds: any folder, e.g. `cmake -B build-test -G Ninja -DGRIDLOCK_TESTS=ON`.
- Tools: `tests/look.py` builds a test program with a free camera (standing on cars, any street corner, speed, the taxi from all sides).
  Blender is reached live through the MCP server `blender` (Flatpak Blender must be open), or headless as in `art/export.py`.
