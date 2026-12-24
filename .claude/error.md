# Problems met (symptom, cause, fix, what not to try again)

## SDL3 is not packaged for the build machine
- Symptom: `apt-cache policy libsdl3-dev` finds nothing on Ubuntu 24.04; GitHub release downloads are refused.
- Cause: SDL3 is newer than Ubuntu 24.04; this session may only use this repository on GitHub.
- Fix: build the source tarball from Ubuntu's own archive:
  `http://archive.ubuntu.com/ubuntu/pool/universe/libs/libsdl3/libsdl3_3.4.2+ds.orig.tar.xz` (cmake, ninja install).
- Do not try: libsdl.org or github.com/libsdl-org (blocked). Fedora itself has `SDL3-devel`, users need none of this.

## "Couldn't find matching GLX visual" under X11
- Symptom: the window cannot be opened under Xvfb although glxinfo shows OpenGL 4.5. Wayland/EGL works.
- Cause: SDL 3.4 asks for an sRGB-capable framebuffer by default; Mesa's software GLX has none.
- Fix: `SDL_GL_SetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, 0)`. The game does its own colour conversion.
- Do not try: changing depth or alpha sizes, they have nothing to do with it.

## A quarter of the test pictures take two minutes
- Symptom: the harness looks stuck when four copies run at once with large pictures.
- Cause: software OpenGL needs about 0.7 s for a 960x540 picture on 4 cores. The simulation itself is fast.
- Fix: 640x360 for comparisons, `--no-draw` when only the world state matters.

## "T: try again" starts job number -1 (also in the original)
- Symptom: UBSan in `Missions::begin`: index -1 out of bounds for `Def[12]`. Found by `harness --monkey 600 --seed 4`.
- Cause: a job fails (25 s to retry), another one is started and finished; that cleared `failed` but not `failT`.
- Fix: the retry is only offered while `failed >= 0`. A crash fix, nothing else in the game changes.

## ThreadSanitizer warnings inside libcairo and libgallium
- Cause: both libraries are built without TSan, so it cannot see their locks. No warning is in the game's own code.
- Do not try: "fixing" them, or a lock around all painting.
