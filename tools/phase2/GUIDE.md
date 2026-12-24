# Breaking up very large functions - rules for this step

The game is GRIDLOCK '02, C++17, split from one 74,500-line file into `src/`. Your working copy is a git worktree (path in your task); work only there.
Nothing about the game may change: same pictures, same worlds, same sounds, same city, to the last bit.

## What to do
Break each function you were given into well-named parts a reader can take in one at a time.
- Cut where the function already has seams: the cases of a switch, `// ----` and `// legs`-like comments, independent blocks.
- Aim for parts of about 30-150 lines. Do not chop further than the seams suggest, do not create 50 tiny functions; a plain table or a flat list of
  similar paint calls may stay longer than 150 lines when cutting it would not help a reader.
- Shared local variables: if parts need up to about five of them, pass them as parameters; if more, put them into a small struct (its members = the old
  locals, its methods = the parts) in the same .cpp, private to the file (static functions / a struct in the .cpp).
- New methods of a class are declared in the class next to the old one; helpers nobody else needs are `static` functions in the .cpp.
- MOVE code, do not rewrite it: the statements stay literally the same wherever possible. No clean-ups, no renames of existing things, no bug fixes, no new
  features. Something that looks like a bug: leave it and mention it in your report.
- Keep the author's comments with their code. Give every new part a short name in the same vocabulary, and a comment only where the name does not say it.
  Style: like the surrounding code; run `clang-format-18 -i` on the files you touched (the repo has a .clang-format).

## Traps
- Random numbers (`Rng`, `r.f()`, `chance` ...) must be drawn in exactly the same order; arguments with calls are evaluated left to right by clang.
- `break` inside a switch case ends the switch, not the function: check what comes AFTER the switch before turning a case into a function with `return`.
  `continue`, `return` and `goto` likewise.
- Local variables changed in one part and read in a later one must be passed by reference (or live in the struct). `static` locals keep their meaning.
- A by-value copy or a default initialisation that was not there before may cost time in functions that run for every person or car in every picture.

## How to check (all of this must pass before you commit)
1. `ninja -j2 -C build harness gridlock` - no errors, no warnings.
2. `python3 /tmp/claude-0/s/181549046015/scratchpad/tools/moved.py . ` - lists every statement that is not a pure move. Read the list: only function heads,
   calls of the new parts, parameters and changed `break`/`return` may be in it. Keep it short.
3. Quick look (10-20 s): `SDL_AUDIO_DRIVER=dummy LP_NUM_THREADS=1 build/harness --out /tmp/x$$ --size 480x270 --parts` and compare the `part` lines with
   `/tmp/claude-0/s/181549046015/scratchpad/ref/p.txt` (sounds, city tiles near and far, people, all meshes and signs). `--jobs` compares with `ref/j.txt`.
4. Full (3-6 min, four processes; at most once per finished function, one run at a time; run it with a timeout of 600000 ms):
   `/tmp/claude-0/s/181549046015/scratchpad/tools/full.sh X` (X = your letter; it waits until no other full run is going on, because one needs 5 GB of
   memory) must end with "same: ..." and exit code 0.
   There is no tolerance: any difference is a mistake in your change. The build is made with exact rounding, so compiler noise is not an excuse.
The machine has 4 cores shared by five workers: use `-j2`, no parallel full runs, no polling loops.

## Commits
One commit per function in your worktree's branch, message like `Break up Noises::city: one function per family of sounds`, ending with
Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_0177L7DFw19HaLdZm5skFYnc
Do not push, do not touch other branches or folders, do not edit CLAUDE.md or anything in .claude/.

## Report
Per function: the parts it became with their line counts, the result of checks 2-4 (paste the last line of same.sh), what moved.py still listed and why it is
harmless, and anything suspicious you saw in the original code. Short, no essays.
