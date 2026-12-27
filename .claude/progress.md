# Progress

**Branches:** `claude/relaxed-pascal-dbarek` = phase 1 (one file, kept as it is). `claude/phase-2-modules` = phase 1 + 2.
`claude/realistic-models` = that + phase 3.
**Phase:** 1 and 2 are done and played by the user. Phase 3 (plan.md): the taxi model is finished in Blender, not in the game yet.

- Checked on this branch: `scenes.sh` + `same.sh` the same as before the reorganization (14 files, 35 world states, sound,
  4,985 built parts); AddressSanitizer + UBSan clean; clang 18 and 23, gcc 13 and 16 compile; same speed as phase 1; the
  real program on virtual X11 and Wayland screens; two independent reviews of each phase, findings fixed.
- README tried word for word on a real Fedora 45 (Docker image, Clang 23.1.8, SDL 3.4.22, Mesa 26.3.2): all packages exist,
  both branches build without warnings, the program plays on Fedora's Wayland and X11 (virtual screens).
- Never tested: screens above 60 Hz; frame rate was not measured.
- The user's cloud environment "gridlock-02" installs the tools and SDL3 at the start of a session (script tested on an empty
  Ubuntu 24.04, not yet by a real new session) and may reach dl.fedoraproject.org.
- On the user's laptop (Fedora 45, GNOME on Wayland, Intel + RTX 3050, driver 620.85): builds in 17 s, starts and draws on the
  NVIDIA card (seen in nvidia-smi); menu entry installed in ~/.local. The user: "works great".
- For the user to decide: a grind on the BMX does not count for the second stage of the first job, although the original
  code looks as if it should (`Missions::blockParty`, `story.cpp`). Left as in the original.
- Also open: whether `main` (still the Mac original) should get the finished Linux version. Asked, not answered yet.
- Taxi model: 45,132 triangles, 207 objects; doors, hood, trunk and wheels hang on empties at their hinges; seats, dash, partition inside.
  Rebuild and photograph: run `art/pictures.py` inside Blender (pictures go to `~/.cache/gridlock-art`; Flatpak Blender cannot
  see the real /tmp). `art/taxi.blend` is the saved scene, with the two earlier taxis hidden. Fare prices are from memory, unchecked.
- The user's reference photos lie untracked in the project folder: other people's pictures, never commit them.
- **Next step:** phase 3, step 2: the taxi into the game.
