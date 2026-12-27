# Progress

**Branches:** `claude/relaxed-pascal-dbarek` = phase 1 (one file, kept as it is). `claude/phase-2-modules` = phase 1 + 2.
`claude/realistic-models` = that + phase 3.
**Phase:** 1 and 2 are done and played by the user. Phase 3 (plan.md): the Blender taxi, photographed surfaces and the new main character are in the game. The user has not played the last two steps yet.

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
- Main character from Blender (2026-12-27): 35,400 triangles near, 7,400 far. The user found the first body too muscular: sliders lowered (`BUILD` in `hero_body.py`)
  and, the bigger cause, shoulders 19 mm further in and 14 mm lower than the poses have them. Checked: `scenes.sh` exit 0, ASan + UBSan clean, Intel compiles it,
  12.0 ms a picture at 1080p on the NVIDIA card with the hero in view, poses looked at: walk, run, crouch, jump, fight, aim, board, BMX, chopper, car, fall, night.
  Known: in a fall some skin shows through the collar; laces are mostly hidden by the jeans.
- **Next step:** the user plays it. Ideas not asked for yet: passers-by in the same quality, grass, hands on the steering wheel up close.
- To rebuild the hero: MPFB and the asset pack are in `~/.cache/gridlock-art/hero` (`hero.sh`, `paint.sh`; Blender runs there with its own settings folder, the user's
  Blender is untouched; `hero.blend` there can be opened to look at him). If the folder is gone: extensions.blender.org (MPFB 2.0.18) and files1.makehumancommunity.org.
- Tools: `tests/look.py` builds a test program with a free camera (standing on cars, any street corner, speed, the taxi from all sides).
  Blender is reached live through the MCP server `blender` (Flatpak Blender must be open), or headless as in `art/export.py`.
