# Progress

**Branches:** `claude/relaxed-pascal-dbarek` = phase 1 (one file, kept as it is). `claude/phase-2-modules` = phase 1 + 2.
`claude/realistic-models` = that + phase 3.
**Phase:** 1 and 2 are done and played by the user. Phase 3 (plan.md): the Blender taxi and photographed surfaces are in the game; the main character comes next.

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
  Before and after: `art/surfaces-*.jpg`. Still plain: metal, wood, roofs of modelled houses, people's clothes, grass.
- Seen, not touched: thin dotted black lines around windows and awnings in test pictures, also before phase 3.
- The user's verdict on the surfaces (2026-12-27): very happy, no change to asphalt and brick asked for.
- **Next step - reported by the user, NOT started and not examined yet.** In this order:
  1. The character's feet also sink a little into the ground (street, sidewalk), not only into cars. Where to look: `player_draw.cpp` (`footL`,
     `footR`, `W.ground`), sole height in the poses (`ANKLE`), whether the drawn sidewalk or street lies higher than `W.ground` says. Measure first,
     as `stand()` in `tests/look.py` does for cars; check passers-by too.
  2. The black doormats in front of shops are sunk into the ground. Find them in `src/world/` (`kit_*`, `city_*`), compare their top with the sidewalk.
  3. Real surfaces for what is still plain, the user agrees with the list: wood, metal, people's clothes, some roofs. CC0 photos only, same way as
     the first ten (`art/surfaces.py`, a new layer needs its number in `ph()` calls; the Poly Haven file list is at api.polyhaven.com/files/NAME,
     ambientCG at ambientcg.com/get?file=NAME_1K-JPG.zip).
  4. Then the main character in Blender. A picture of the look the user has in mind was asked for, not given yet.
- Tools: `tests/look.py` builds a test program with a free camera (standing on cars, any street corner, speed, the taxi from all sides).
  Blender is reached live through the MCP server `blender` (Flatpak Blender must be open), or headless as in `art/export.py`.
