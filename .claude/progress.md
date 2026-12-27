# Progress

**Branches:** `claude/relaxed-pascal-dbarek` = phase 1 (one file, kept as it is). `claude/phase-2-modules` = phase 1 + 2.
`claude/realistic-models` = that + phase 3.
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
- Also open: whether `main` (still the Mac original) should get the finished Linux version. Asked, not answered yet.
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
- The user is away for the evening of 2026-12-27 and wants to go on afterwards; everything is pushed and installed.
- **Next steps, all asked for by the user on 2026-12-27, none started. In this order:**
  1. **A hint of a chest.** Take the chest of today as zero, let it stand out about 1.5 cm more in front: the small chest of a slim person, nowhere near the first versions.
     `flat()` in `art/hero_body.py`, front limits `wf`: about .117 instead of .102 at 1.28 m, fading to the present values at 1.05 and 1.42 m; waist, back, shoulders stay.
  2. **The tee really oversize:** longer at the bottom, wider too (today it is narrower at the waist than at the chest). `tee()` in `art/hero_clothes.py`: the rows below the
     waist (last one at z = .826) and their widths, `loose`; the hem line is also in `art/hero_paint.py` (`rz-.826`), as is the part of the jeans that hides under it.
     The user finds the shirt itself fine.
  3. **The collar is what is wrong with the shirt** (the user). Seen in our pictures: a wide, uneven neckline that stands off at the nape. `tee()`: `neckv` (place of the
     neckline), the two rows extruded from `neck`, the pins in `drop`; ribs in `hero_paint.py` (`ring`). Look at it close, from front, side and behind, also in a fall.
  4. **Movements more like a real person.** Falling is very good already, the user only wants it finer. `characters/poses.cpp` (`moveBody` walk and run, `walkSkel` passers-by,
     clips `CL_*`), `player/player_draw.cpp` (`standing`), `characters/ragdoll`. This changes the look only: speeds, reach and timing of driving, skating and fights stay.
     Ask or show a comparison before going far: the user has not said which movement bothers most.
  5. **Real recorded sounds** (agreed): begin with engine start, doors, crashes and talking people, the running engines after that. The user: today's sound like an old Nintendo
     game. The game has no sound files (`audio/synth`, `noises`). CC0 only; freesound.org has a licence for every single clip, so read each page. Found on opengameart.org,
     both listed as CC0: "Car engine start 01" (looneybits, node/93658) and "racing car engine sound loops". One engine recorded at several speeds is rare.
  Other ideas, not asked for: passers-by in the quality of the hero, grass.
- **To rebuild the hero:** `art/hero.sh` (one minute, fetches what is missing; tried from an empty folder), `art/hero.sh paint` for colours only. Jeans and tee do not come out the same in
  every run (everything else does), so look at the pictures each time; the version the user likes is the one in git. Pictures: `tests/shoot.sh` (example in its first lines), scenes `chest carry hero hero2`.
- Kept outside git, only on the laptop: `~/.cache/gridlock-art/hero` (MPFB, MakeHuman parts, `hero.blend` to look at him, `hero.npz`), `~/.cache/gridlock-art/surfaces` (the original photos
  for `art/surfaces.py`; all can be fetched again, see SOURCES.md). Test builds: any folder, e.g. `cmake -B build-test -G Ninja -DGRIDLOCK_TESTS=ON`.
- Tools: `tests/look.py` builds a test program with a free camera (standing on cars, any street corner, speed, the taxi from all sides).
  Blender is reached live through the MCP server `blender` (Flatpak Blender must be open), or headless as in `art/export.py`.
