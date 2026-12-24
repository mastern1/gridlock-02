# Progress

**Branches:** `claude/relaxed-pascal-dbarek` = phase 1 (one file, kept as it is). `claude/phase-2-modules` = phase 1 + 2.
**Phase:** both phases are done; waiting for the user to play it.

- Checked on this branch: `scenes.sh` + `same.sh` the same as before the reorganization (14 files, 35 world states, sound,
  4,985 built parts); AddressSanitizer + UBSan clean; clang 18 and 23, gcc 13 and 16 compile; same speed as phase 1; the
  real program on virtual X11 and Wayland screens; two independent reviews of each phase, findings fixed.
- Not testable here: real graphics chip and its speed, screens above 60 Hz, sound by ear, feel.
- Open: README on a real Fedora 45 (needs the user's permission to reach dl.fedoraproject.org).
- For the user to decide: a grind on the BMX does not count for the second stage of the first job, although the original
  code looks as if it should (`Missions::blockParty`, `story.cpp`). Left as in the original.
- **Next step:** what the user reports from playing.
