# Progress

**Branches:** `main` = the finished Linux version (merged 2026-12-26, the user asked for it). New work goes on a new branch from `main`.
Kept as they are: `claude/relaxed-pascal-dbarek` = phase 1 (one file), `claude/phase-2-modules` = phase 1 + 2. The Mac
original is commit 844c4c4.
**Phase:** both phases are done; the user has played it on the laptop and is very happy with it.

- Checked on this version: `scenes.sh` + `same.sh` the same as before the reorganization (14 files, 35 world states, sound,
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
- **Next step:** wait for the user's "start". Then step 1 of "Proposed order" at the end of plan.md (tidy the shaders, Dear
  ImGui) on a new branch from `main`. Still unknown: how many Hz the laptop's screen has.
- The user writes Levantine Arabic: answer in it, short and in plain words.
