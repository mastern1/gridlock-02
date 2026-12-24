# Problems met (symptom, cause, fix, what not to try again)

## SDL3 is not packaged for the build machine
- Symptom: `apt-cache policy libsdl3-dev` finds nothing on Ubuntu 24.04; GitHub release downloads are refused.
- Cause: SDL3 is newer than Ubuntu 24.04; this session may only use this repository on GitHub.
- Fix: build the source tarball from Ubuntu's own archive:
  `http://archive.ubuntu.com/ubuntu/pool/universe/libs/libsdl3/libsdl3_3.4.2+ds.orig.tar.xz` (cmake, ninja install).
- Do not try: libsdl.org or github.com/libsdl-org (blocked). Fedora itself has `SDL3-devel`, users need none of this.
