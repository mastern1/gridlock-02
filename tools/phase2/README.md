# Phase 2: what is needed to go on after an interruption

Everything here goes away when phase 2 is finished. State and next step are in `.claude/progress.md`.

- `all.sh FROM TO` - runs `tools/split/step.sh` for one section after the other, commits and pushes each. Paths at its top.
- `patches/` - made in a copy of the finished split (all 24 sections moved), to be put in after section 24 with
  `git am --exclude='tools/*' tools/phase2/patches/*.patch` (the tool has changed since and goes away later):
  `tidy` (final build file, main.cpp, README, .clang-format, tool removed), `harness: --parts`, `harness: --jobs`.
- `CLAUDE.new.md` - CLAUDE.md with the new code map, for the same moment.
- `GUIDE.md` - the rules for breaking up the very large functions; `moved.py REPO BASE` lists statements that did not just move.
- Who has which functions: A `Missions::script`, `drawPerson`, `Life::person`, `Skater::animate`. B `Noises::city`, `Foley::make`,
  `Renderer::render`, `ModeCam::update`, `Garage::draw`, `Police::drive`, `driveCar`. C `Kit::paintWest`, `Kit::props_`,
  `Kit::paintWindows`, `Kit::East::paint`, `Kit::city_`, `CarSigns::paint`, `Ink::paintIcon`. D `BikeArt::sport`, `chopper`, `scooter`,
  `Kit::car`, `CarBuild::defOf`, `Kit::jersey`, `Kit::piers`. Their finished commits are kept here as `patches/work-?/`.

To rebuild the copy: run `step.sh 24` in a clone (its result does not depend on the steps before), then `git am` as above.
The reference for the workers: `tests/scenes.sh` with that copy built with `-DGRIDLOCK_EXACT=ON`.
