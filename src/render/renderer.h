// Draws one picture of the world: sun shadow cascades, the mirrored scene (puddles, water), the HDR scene, fog, bloom and grading.
//
// Frame: sun shadow cascades -> mirrored scene (puddles, water) -> HDR MSAA scene -> ambient occlusion, bloom, sun shafts -> grade (or VHS look).
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "core/math.h"
#include "render/bodies.h"
#include "render/environment.h"
#include "render/device.h"
#include "render/gpu.h"

struct Renderer {
  static const int SM = 2048, CASC = 4, GRID = 96, LMAX = 480, DMAX = 80;
  static constexpr float CELL = 7;  // shadow map size and cascades, light grid cells and their size in metres, lights and bent vehicles per frame
  Prog scene[FM_N], low[FM_N], depth, depthCut, sky, part, rainP, linz, ssr, ssrMix, air, copy, meter, ao, blur, down, up, post, ui;
  GpuMesh dyn;    // all that moves and is made anew for every picture,
  Bodies bodies;  // but for people
  std::vector<const GpuMesh *> statics, glassy;
  struct Fade {
    const GpuMesh *m;
    float k;
    bool rest;
  };
  std::vector<Fade> fades;  // fades: pairs of meshes changing places in the main view. The first covers k of each pixel's samples, the other the rest
  std::vector<Light> lights;
  int statVer = 0;
  dev::Texture noise, wear, wave, atlas, font, words, defTex, leaf, surf, surfN, lDat, lIdx, smTex, keepTex, roofTex, msCol, msDep;
  dev::Surface smFb[CASC], keepFb[2], roofFb, msFb;
  dev::Buffer ubo, ivb, partVb, uiVb;
  int W = 0, H = 0;
  static const int BL = 5;
  Target hdr, refl, zT, ssrT, aoT, aoB, airT, eyeT, bloom[BL];
  vec3 lastEye{1e9f, 0, 0};
  float lastHour = -9, lastT = 0;
  vec3 sun{0, 1, 0}, sunCol, shSun{0, 0, 0};
  float exposure = .94f, scale = 1;
  std::vector<Puddle> pud;
  vec4 rip[8];
  const float nearZ = .16f, farZ = 6000;
  FrameU fr;
  std::vector<PartV> parts;
  struct Inst {
    const GpuMesh *m;
    mat4 x;
    vec4 tint;
    int def, thin;
  };
  std::vector<Inst> insts;
  int thin = 0;  // thin: how many of a pixel's four samples to leave out, for things that stand in the way of the camera
  // Queue a mesh for this frame. tint.rgb multiplies car paint (tint.w > 0 turns it on); def is a row of the deformation texture, or -1.
  void inst(const GpuMesh *m, const mat4 &x, vec4 tint = {1, 1, 1, 0}, int def = -1) { insts.push_back({m, x, tint, def, thin}); }
  // Uploads one vehicle's lattice for this frame (displacement of each node in the body frame, metres; node (i, j, k) is at index (i * LY + j) * LZ + k) and
  // returns the row to pass to inst(), or -1 when the frame is full.
  std::vector<vec4> defs;
  int defN = 0;
  int defRow(vec3 half, float cy, const vec3 *d);
  // Queue a light for this frame. col: linear light on a surface close to it (1 is a pool under a street lamp, daylight is about 3; it falls to a third a
  // quarter of the way out). r: reach in metres. d, cone: spot direction and cosine of its half angle; leave out for a point light.
  void light(vec3 p, vec3 col, float r, vec3 d = {0, 0, 0}, float cone = 0) { lights.push_back({p, col, r, d, cone}); }

  std::vector<vec3> bulbs;
  void lamp(vec3 p) { bulbs.push_back(p); }  // the standard sodium street lamp; p: its bulb
  void lampLights(vec3 eye);                 // farther away lampGlow in the shaders takes over

  void init(const std::function<void(float)> &show);  // show: told now and then how far it has come, 0 .. 1 of the whole start
  void makeNoise();                                   // R,G: tiling fbm   B: fine grain   A: fbm for cracks
  void makeWear();                                    // tiling road wear, 12 m across.  R: cracks  G: tar sealant  B: alligator cracking  A: drips
  void makeWaves();   // tiling wind waves. RG: slope  B: slope squared, so that mip levels know how rough the water inside a pixel is  A: height
  void makeLeaves();  // R: light and shade on each leaf  G: its hue  B: how near the front it lies  A: cover. See LEAF_GLSL for the layers
  void makeSurfaces();
  // Height of the mirror plane: the street, the raised park or the fountain pool, whichever water is closest in view.
  float mirrorPlane(vec3 eye, vec3 fwd) const;
  // Screen rectangle, in mirror-texture pixels, that covers the skate block's visible puddles. Returns false when there are none within sight.
  bool mirrorRect(const mat4 &VP, vec3 eye, int *rc) const;
  static Target makeTarget(int w, int h, dev::Format fmt, bool dep, int levels = 1, bool smooth = true);
  static void freeTarget(Target &t);
  void resize(int w, int h);
  static void common(Prog &p, vec3 cam, float w, float h);

  // ---- light and weather of this moment -----------------------------------
  static float byHour(const float (*k)[2], int n, float h);
  void environment();
  // Lights go into a texture, and each 7 m cell of a grid around the camera lists the ones that reach it.
  void gridLights(vec3 eye);

  // Picks the twenty lights that glow most in the air in front of the camera.
  void airLights(vec3 eye, vec3 fwd);

  // ---- geometry -------------------------------------------------------------
  struct Run {
    const GpuMesh *m;
    uint32_t first, n;
  };
  std::vector<Run> runs[FM_N];
  // Collects the index ranges of whatever a view can see, one list per family, neighbours joined. Detail finer than fine metres, or than small times its
  // distance from eye, is left out.
  void see(const Cull &cu, const std::vector<const GpuMesh *> &src, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr);
  static int level(float size);                  // the coarsest level whose losses stay below this size
  static dev::State::Sides solidSides(int f, bool mirrored);  // walls and roads are closed bodies: their far sides need no drawing
  void play(int f) const;
  struct Batch {
    const GpuMesh *m;
    int at, n, lod;
  };
  std::vector<InstV> iv;  // the first one stands still: the place of every mesh that is not an instance
  std::vector<vec4> sph;
  // Sorts the queue by mesh so that every pass can draw each mesh once.
  void sortInsts();
  Veil veil;
  std::vector<vec4> air_;                               // what FS_AIR needs: the lights in view that show in the air
  void hang(const Cull &cu, const mat4 &vp, vec3 eye);  // draws the veil from the walls that fill most of the view
  bool hung = false;                                    // it is already there for this picture
  bool hiding = true;                                   // for tests: false draws everybody
  static mat4 facing(const View &v);
  void behold(const View &v);  // hangs the veil before anybody asks behind(); the still meshes of this picture must be known
  // Is somebody who stands at p, with all he carries and his shadow, wholly behind buildings? Then nobody can tell whether he is drawn.
  bool behind(vec3 p) const;
  // Instances inside a view, grouped by mesh and detail. small and fine as in see(); whole things below these sizes go as well.
  std::vector<Batch> pick(const Cull &cu, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr, int only = -1);
  void play(const std::vector<Batch> &b, int f) const {
    for (auto &q : b) q.m->instances(ivb, q.at, q.n, f, q.lod);
  }

  // ---- shadows ---------------------------------------------------------------
  // Cascade 0 hugs the player and is drawn afresh. The still parts of 1 and 2 are kept and only the moving things added; 3 covers the skyline and holds nothing
  // that moves.
  bool farTurn = false;
  struct Casc {
    mat4 M;
    vec3 at{1e9f, 0, 0}, sun;
    int ver = -1, age = 0;
  };
  Casc cs[CASC];
  static mat4 sunView(vec3 ctr, vec3 sn, float r);  // orthographic, snapped to whole texels so that edges hold still while the camera moves
  void cast(const mat4 &vp, bool still_, const std::vector<Batch> *moving, float fine);

  // ---- profiling, and the resolution the main loop should use ----------------
  // scale follows the GPU's own time: down in steps when a frame needs more than the budget, back up when there is plenty to spare.
  dev::Stopwatch tq[4];
  int tqAt = 0;
  float gpuMs = 0;
  int calm = 0;
  float budget = 13.5f;
  bool dozing = false;  // dozing: only a few pictures a second are made and the chip runs at its slowest, which says nothing about what it can do
  int tqTurn = 0;       // only one picture in four is timed: asking costs a break in the GPU's work
  void clockStart();
  void clockStop();
  bool lite =
      false;  // the last resort for slow graphics: coarser meshes sooner, no mirrored scene, no beams of light, no reflections of the screen on dry ground
  bool fixed = false, screenMirrors = true;  // chosen by the player: fixed: the resolution stays as it is; screenMirrors: wet ground and water show what is on the screen
  void pace();

  void render(const View &v, vec3 focus, const dev::Surface &out);
  // The passes of one picture, in this order. VP: the camera's matrix, px: the size of a pixel one metre away, in..: the instances each pass draws.
  void planShadows(const View &v, vec3 focus, vec3 fwd, bool lit, bool *redo);
  void upload();  // the instances, bent vehicles, light and weather of this picture, and the textures that stay bound all through it
  void drawShadows(bool lit, const bool *redo, const std::vector<Batch> *inSh, bool raining, vec3 ra);
  void drawMirror(const mat4 &RVP, vec3 rcam, const int *rc, float px, const std::vector<Batch> &inMirror);
  void mainView(const View &v, const mat4 &VP, const Cull &view, float px, const std::vector<Batch> &inMain, const std::vector<Batch> *inThin, bool any);
  void reflectionsAndBeams(const View &v, const mat4 &VP, vec3 fwd, vec3 upv, bool raining);  // on wet ground and water, in misty air
  void adapt(const View &v);                                                                  // the eye gets used to how bright it is
  void occlusion(const View &v, const mat4 &P, vec3 ss);                                      // the shade in corners. ss: the sun on the screen
  void glow();
  void grade(const View &v, vec3 ss, const dev::Surface &out);
  // What several passes draw.
  void drawParts(const mat4 &vp, vec3 cam, float w, float h);  // both leave the state as they find it
  void drawSky(const mat4 &vp, vec3 cam, float w, float h);
  void opaque(Prog *pr, const mat4 &vp, vec3 cam, float w, float h, const std::vector<Batch> &b, uint8_t samples = 15);
  float TX(int c) const;             // the detail worth drawing into shadow map c, in metres
  float plane = 0;                   // height of the mirror plane in this picture
  std::vector<const GpuMesh *> all;  // the meshes of this picture that are not changing places with others
  vec3 roofAt{1e9f, 0, 0};
  int roofVer = -1;
};
inline Renderer R;
