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

## After looking around, the pointer jumped and a false mouse movement hit the menu or map
- Cause: SDL keeps moving its own idea of the pointer while it is hidden, and puts the real one there on release.
- Fix: `Window::grab` remembers the place and warps there before leaving relative mode; movements of 0,0 are ignored.

## X11: a click that only brought the window to the front pressed the menu item under it
- Cause: the window flags are already "active" when the click is read, although the focus event comes after it.
- Fix: `Window::ours` follows the focus events in their order. Do not use `active()` for judging an event.

## No display (ssh): crash after the right message
- Cause: SDL's message box crashes when video never started. Fix: only show it after `SDL_WasInit(SDL_INIT_VIDEO)`.

## GCC 13 rejects `(int[]){...}[i]` inside `?:`
- Fix: a named table. GCC 16 accepts it, so this only shows on older compilers.

## Same code, but a wall or a sound differs in the last digits after moving code
- Symptom: `--parts` differs in city tiles (3.16000009 instead of 3.16000056), 151 of 882,000 sound samples off by one step.
- Cause: what the compiler can work out beforehand it rounds differently: `a * b + c` in one go, sines with its own
  library. What it can work out changes when code moves to another file. No C++ mistake in the code.
- Fix: compare builds made with `-ffp-contract=off -fno-builtin` on both sides (`GRIDLOCK_EXACT`).
- Do not try: searching for a changed function. All functions are the same machine code without optimization.

## Drawing people on several threads crashes (double free)
- Cause: `drawPerson` keeps ready-made shapes in static variables; the game only calls it on one thread. Not a bug of the game.
- Fix: the test program draws people on one thread, sounds and tiles on four.

## The jobs test divided by zero in `Race::g`
- Cause: the test jumped into a race that no stage before had set up. Cannot happen in the game.
- Fix: the test calls `raceStart` first for jobs 4 and 9.

## Section 9 did not link: `Garage::people` undefined
- Cause: a method written outside its class was still marked `inline` in the rest of gridlock.cpp while a module called it.
- Fix: `split.py` removes `static`/`inline` there too.

## Tests end with "Killed" / exit 137
- Cause: out of memory. A test process needs 1.2 GB (software OpenGL keeps everything in main memory), `scenes.sh` runs
  four; three such runs at once do not fit into 16 GB.
- Fix: one full run at a time (during phase 2 a lock file took care of it). Not a fault of the game.

## AddressSanitizer ends with "2792 bytes leaked"
- Cause: the software OpenGL driver never frees them (first seen under `glGenerateMipmap`). Not the game's memory.
- Fix: run with `ASAN_OPTIONS=detect_leaks=0`.

## The game quit by itself in a very slow test (exit code 0, no save)
- Cause: the menu reads keys once per picture. With two games at once a picture took seconds, so the test's ENTER and W fell
  into the same one: W moves from PLAY up to QUIT, ENTER confirms. The original menu does the same. Not a crash.
- Fix: run one game at a time on a virtual screen. Nothing to change in the game.

## Trying the README on Fedora
- `docker run --network host fedora:45` with the proxy variables and the CA file; dnf needs a repo file with
  `baseurl=https://dl.fedoraproject.org/pub/fedora/linux/releases/45/Everything/x86_64/os/` (and `updates/45/...`), because the
  normal mirror list sends it to hosts all over the world. The cloud environment "gridlock-02" allows this one host.
- World hashes differ from Ubuntu's: another maths library. Pictures look the same.

## Blender: a piece comes out empty after several boolean cuts (2026-12-27)
Each cut alone worked, the chain of six with the EXACT solver lost the right front door frame. Fix: one cut at a time with the MANIFOLD
solver (`boolean` in `art/taxi.py`), EXACT only as a fallback. Strips laid on strongly curved places also sank in or got stair edges: project
them along the diagonal of the corner (`corner`), with shorter steps, not straight from the front.

## Yellow specks on the taxi's grille and roof number from afar
Things lying 3 mm above the paint sink into it at a distance (depth steps of the picture, flat pieces on curved metal). Fix: 6-12 mm for whatever
lies on the paint, twice that in the light version (`LIFT` in `art/taxi.py`).

## At high speed the car hops forward and back, like an online game with a bad connection (2026-12-27, also in the original)
- Cause: the camera follows with `damp()`, which lags by a distance that depends on how long the picture took. On the user's 144 Hz laptop screen
  about every 18th picture lasts a beat longer; at 40 m/s the car then moved up to 21.6 cm against the camera. Car, physics and blending were smooth (0.1 cm).
- Fix: `follow()` in `core/math.h`, same lag at any rhythm (now 1.9 cm at worst). Use it for whatever tracks something fast; `damp()` only for resting targets.

## Feet sank into cars, or floated above them (also in the original)
- Cause: `bodyTop()` is a rough formula along the length, up to 11 cm off, and the feet were not fitted to the ground on a car at all.
- Fix: `CarArt::survey` measures every model from above at the start, `CarArt::top` + `latticeAt` (dents) give the height in `carsGround`; `player_draw`
  asks for each foot. Collisions, camera and people lying on cars still use `bodyTop()`.

## Feet and doormats look sunk into the ground (2026-12-27)
- Cause 1: flat things are drawn above the ground that `W.ground()` knows (paving 6-12 mm, plazas 20, mats 30). `BUILD/look sunk` lists them all. Fix: `World::drawn`.
- Cause 2: at the end of every step the stiff shoe turned around the ball of the foot and pushed its tip 6 cm into the street. Fix: the toes bend.
- Cause 3: the black mats were a rectangle without thickness.

## Long beams coming out of people after moving `hips()` behind `leg()` (2026-12-27)
- Cause: the methods of `Figure` share the counter `n`; `hips()` relied on being first. It sets `n = 0` itself now.

## The hero looks like a bodybuilder (2026-12-27)
- MakeHuman's `proportions` and `muscle` change the chest by 1-2 cm only (measured one by one). The width came from the game's shoulder joints (37 cm apart, high),
  which pull the muscles of the neck up, and from a tee blown up around them. The depth of the chest needed `flat()` on top: no slider makes it flat enough. Fix: `SHOULDER_IN/DOWN` in `hero_body.cpp` together with `J["sh_"]` in `hero_body.py`.

## A small rectangle of the shop front sinks into the wall at the door, or flickers above it (2026-12-27, also in the original)
- Cause: two boxes of different colour end in exactly the same plane (panel and door jamb, header and soffit). Fix: let one lap over by `LAP` (`kit.h`), 15 mm.
- Find more: `BUILD/look fight`. My own first fix had the same fault at the top of the new stone strip; the scan showed it.

## Installing the game removed the user's limit on the graphics card (2026-12-27, noticed by the user on 2026-12-28)
- Cause: the user had pointed `Exec=` of the menu entry at `~/.local/bin/gridlock-cool`; `cmake --install` wrote the entry anew. Fix: `CMakeLists.txt` keeps the `Exec=` line of an entry that exists.
  Look at a file in the user's home before an install replaces it.

## Falling bodies: what does not work (2027-01-01, measured with `tests/falls.h`)
- Weights in some bone constraints and equal shares in others of the same body part: the body pushes itself along (a collapse slid 3.2 m instead of 0.4). All 33 bones use `EASE`.
- Braking joints against each other without leaving out the common turning stops somersaults. Fix: `Ragdoll::brake` takes the turning out and puts back what is lost.
- A short neck in hard crashes is not bending: the ground lifts the head out by a whole step's way after the bones were solved. A bending limit or a chest-to-head distance makes it shorter still. A heavier head helps.
- Weights also in `hinge` and `apart`: no gain, and far more knocks above 5 m/s, so more people limp.
- Weights make a blow stronger unless it is corrected by the weighed average (`Ragdoll::hit`).
- Measuring a blow alone is not enough: a real cab goes on pushing the body and threw it 17-23% farther with weights. Grip on cars and ground put that right. Ways scatter a lot: at least 500 runs, +-5%.

## No mouse in the menus after the drawing layer (2027-01-01, found by a review, never installed)
- Cause: `Ink::begin` no longer set `pw` and `ph`, but `Front::point` still read them; they were still declared, so it compiled. No picture shows it. Fix: use `ink.W`, delete the two. When a member loses its last writer, delete it, then the compiler finds its readers.

## A rucksack changes its colour with who is drawn before its owner (2027-01-01, also in the original)
- Cause: `MB::loft` takes colour and roughness from its rings but glow and `param` from `m.st`, and the rucksack, far people, dogs and pigeons never set it. Fix: set `st` before each loft. Found by drawing the same picture with and without hidden people.

## Far things come and go while the camera moves: ship, shutters, shop fronts (2027-01-02, found by the user, also in the original)
- Cause: the depth scale ran from 0 near to 1 far, where a floating point number has no fine steps left: 4 mm at 100 m, 15 mm at 200 m. Fix: turned around, 1 near and 0 far (`mPersp`, `glClipControl`, GEQUAL); shadow maps stay 0 near.
  Posters and paint are a ten-thousandth nearer (`gl_Position.z*=1.0001`). `BUILD/look clash` counts and paints what still fights: seen from the river 4,990 -> 131 pixels.

## Black dots in rows on pavements, broken black lines around windows (2027-01-02, also in the original)
- Not the photo of the ground and not cracks between its pieces, as we had guessed: the shader works out NaN there, which is drawn black. Cause: `dFdx`, `bump()` and `texture()` compare a pixel with its neighbours in a 2 x 2 block; inside an `if`
  that only some of the four enter the card returns rubbish. Fix: `block4()` makes the condition the same for all four, or no condition at all. How to find such pixels: let `out_` return a bright colour for `isnan(c)`.

## 72 pictures a second on automatic, 110 by hand, on a 144 Hz screen (2027-01-02)
- Cause 1: `SDL_HINT_VIDEO_DOUBLE_BUFFER`. With two pictures processor and card wait for each other, so their times add up. With three: 144 everywhere under the 1200 MHz limit, and the even 72 is evener too (0.18 instead of 0.45 ms from picture to picture).
- Cause 2: the automatic wanted 120 good pictures in a row; one slow one started the count anew. Now the average decides (`Pacer::cost`).
- How it was measured: the real program on `mutter --headless --virtual-monitor 1920x1080@144`, started through `gridlock-cool` with another HOME, a loop of its own in `Window::run` (not in the repository).

## No ladder could be climbed from the water (2027-01-02, also in the original)
- Cause: each stood on a flight of invisible steps that reached up to 13 m into the water, the lowest just out of a swimmer's reach; beside the ladder he climbed the bare wall. Fix: one solid per ladder (`Solid::rungs`), `Player::climbOut` climbs it however high. `BUILD/look ladders` tries all 181.
- The barge off pier 50 had no solids: its tile ended 150 m before it (`World::listTiles`).

## The hero stands up to his chest in the flight deck (2027-01-02, also in the original)
- Cause: `solidPoly` only knows outlines without a corner turning inwards; two pieces of the deck had one. There he stood on the hull, 1.4 m lower. Fix: the same five pieces as are drawn. `BUILD/look deck`.

## The legs of the falling hero shrink in the middle (2027-01-02, found by the user)
- Cause: knees were kept bending "to the front" of the chest, not of their own thigh. As soon as a thigh was raised the shin could fold sideways or the wrong way; the drawn body then turned the knee end of the thigh by up to 180 degrees against the
  hip end, and the skin between collapsed like a wrung towel: 26-53% of the time of every fall. Fix: `Ragdoll::leg` (knee axis carried along with the thigh, room to either side, knees on their own sides) and `pose()` in `hero_body.cpp` (the whole thigh turns).
- `BUILD/look shapes` measures it (now 0-2%), `fallhero` shows it. Stronger correction than `MOST`, `STIFF` tears bones and throws the body farther; moving the joints without giving them speed brought nothing.
- Legs that do not fold any more were pushed along by a cab 30% farther; less grip on cars (.12) put that right. The cab test repeated 100 cases seven times, so its +- was too small: now every case differs (`cabs`, env V = m/s).
