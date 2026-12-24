// The skateboard, poses, walking and short movements that are played back from keys.
#pragma once

#include <cstdint>

#include "characters/person.h"
#include "core/math.h"
#include "render/mesh.h"

// ---- the board: deck with kicks and concave, grip, graphic, trucks, wheels ----
inline const float DECK_Y = .105f, BOARD_HALF = .405f;
void buildBoard(MB &m, vec4 graphic);

// ---- skater pose: a vector of parameters, every one eased toward a target ----
// Feet are given on the deck: along the board, height over the grip, across toward the toes, then yaw toward the nose, pitch (toe up) and roll.
enum PoseP {
  P_CROUCH,
  P_BEND,
  P_TILT,
  P_TWIST,
  P_HIPTW,
  P_SHX,
  P_SHZ,
  P_LX,
  P_LY,
  P_LZ,
  P_LYAW,
  P_LPIT,
  P_LROL,
  P_RX,
  P_RY,
  P_RZ,
  P_RYAW,
  P_RPIT,
  P_RROL,
  P_ALX,
  P_ALY,
  P_ALZ,
  P_ARX,
  P_ARY,
  P_ARZ,
  P_GRAB,
  P_N
};
struct Pose {
  float v[P_N] = {};
  float &operator[](int i) { return v[i]; }
  float operator[](int i) const { return v[i]; }
};
Pose restPose();
// Board frame: F toward the front (left) foot, U out of the deck, T = toe side. `body` is the up axis the rider balances around.
Skel skaterSkel(const Pose &p, vec3 board, quat bq, vec3 body, vec3 look, vec3 grabPt);

// ---- walking, jogging, sprinting ----
struct Move {
  float phase = 0, speed = 0, dir = 0, lean = 0, acc = 0, crouch = 0;
};  // dir: way of travel relative to the facing (strafing, backing up); lean: sideways into a turn; acc: -1 braking .. 1 setting off
// Metres covered by one cycle of two steps. Advance phase by speed * dt * TAU / strideOf(speed) and planted feet stay where they are.
inline float strideOf(float v) {
  static const float T[][2] = {{0, 1.32f}, {1.6f, 1.32f}, {2.4f, 1.72f}, {3.9f, 2.45f}, {5.5f, 3.2f}, {7.2f, 3.9f}, {9, 4.5f}};
  return v < 1.6f ? 1.32f : curve(T, 7, v);
}
inline vec3 shoulderAt(const BodyIn &b, int q) { return b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + b.shR * (q ? b.shW : -b.shW); }
BodyIn moveBody(vec3 p, float yaw, const Move &m, const Look &L, float tm);
inline Skel sized(Skel k, vec3 p, float s) {
  if (s != 1)
    for (auto &q : k.j) q = p + (q - p) * s;
  return k;
}  // a taller or shorter person, feet on the same spot

// ---- pedestrians ----
// Pose from a walk phase. react throws the hands up (0..1), cheer celebrates, sit folds the legs.
Skel walkSkel(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed);
// Wardrobe: a character type first, then colours and extras that suit it.
enum Role { RL_ANY, RL_COP, RL_WORKER, RL_TOURIST, RL_COOK, RL_NURSE, RL_DOORMAN, RL_COURIER, RL_CLERK, RL_N };
// Someone dressed for a job. Police wear a uniform of our own: dark blue, peaked cap, brass shield, blue and gold shoulder patch.
Look roleLook(int role, Rng &r);
Look randomLook(Rng &r);
Look citizenLook(Rng &r);
Look skaterLook();
// ---- keyframed poses -----------------------------------------------------------
// A clip is a table of keys. The body is described in its own frame: x forward, y up, z outwards on either side; metres and radians.
enum KeyP {
  KP_T,
  KP_X,
  KP_Y,
  KP_TILT,
  KP_BEND,
  KP_SIDE,
  KP_HTW,
  KP_STW,
  KP_LX,
  KP_LY,
  KP_LZ,
  KP_LP,
  KP_RX,
  KP_RY,
  KP_RZ,
  KP_RP,
  KP_AX,
  KP_AY,
  KP_AZ,
  KP_BX,
  KP_BY,
  KP_BZ,
  KP_LOOK,
  KP_N
};
struct PoseKey {
  float v[KP_N];
};  // time; pelvis forward and height, lean of the whole body, extra bend of the back, lean to the right, twist of hips and shoulders (right side forward);
    // left foot x, sole y, z, toe-up pitch; right foot; left hand from its shoulder along the torso; right hand; gaze
struct Clip {
  const PoseKey *k;
  int n;
  float len() const { return k[n - 1].v[0]; }
};
inline const PoseKey CK_JAB[] = {
    {{0, 0, .87f, .05f, .10f, 0, .15f, .25f, .16f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.09f, .06f, .86f, .08f, .10f, 0, -.05f, -.55f, .22f, 0, .10f, 0, -.18f, 0, .13f, -.35f, .53f, .03f, -.10f, .16f, -.06f, -.08f, 0}},
    {{.15f, .06f, .86f, .08f, .10f, 0, -.05f, -.50f, .22f, 0, .10f, 0, -.18f, 0, .13f, -.35f, .51f, .02f, -.10f, .16f, -.06f, -.08f, 0}},
    {{.32f, .02f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}}};
inline const PoseKey CK_CROSS[] = {
    {{0, .02f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.05f, .02f, .86f, .04f, .08f, 0, -.15f, -.15f, .20f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .22f, -.05f, -.05f, .05f, -.12f, .02f, -.02f}},
    {{.13f, .12f, .85f, .12f, .14f, 0, .55f, .80f, .24f, 0, .10f, 0, -.14f, 0, .12f, -.75f, .18f, -.08f, -.06f, .54f, .04f, -.16f, 0}},
    {{.19f, .12f, .85f, .12f, .14f, 0, .55f, .74f, .24f, 0, .10f, 0, -.14f, 0, .12f, -.75f, .18f, -.08f, -.06f, .52f, .03f, -.16f, 0}},
    {{.38f, .04f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}}};
inline const PoseKey CK_HOOK[] = {
    {{0, .04f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.10f, .04f, .80f, .10f, .20f, .10f, -.30f, -.45f, .20f, 0, .11f, 0, -.18f, 0, .13f, -.3f, .20f, -.05f, -.03f, .02f, -.22f, .16f, -.05f}},
    {{.20f, .16f, .90f, .02f, .02f, -.05f, .60f, .85f, .26f, 0, .10f, 0, -.10f, 0, .11f, -.85f, .12f, -.15f, .02f, .40f, .14f, -.20f, .10f}},
    {{.28f, .16f, .90f, .02f, .02f, -.05f, .60f, .90f, .26f, 0, .10f, 0, -.10f, 0, .11f, -.85f, .12f, -.15f, .02f, .34f, .24f, -.24f, .10f}},
    {{.55f, .06f, .88f, .03f, .08f, 0, .10f, .15f, .14f, 0, .10f, 0, -.12f, 0, .12f, -.1f, .18f, -.16f, -.02f, .14f, -.18f, -.03f, -.02f}}};
inline const PoseKey CK_KICK[] = {
    {{0, 0, .88f, .03f, .08f, 0, 0, 0, .10f, 0, .09f, 0, -.16f, 0, .12f, -.3f, .20f, -.12f, 0, .16f, -.14f, 0, -.02f}},
    {{.13f, .05f, .88f, -.08f, .18f, -.05f, .30f, -.10f, .06f, 0, .06f, 0, .26f, .42f, .08f, -.35f, .24f, -.05f, .06f, .06f, -.18f, .14f, 0}},
    {{.21f, .14f, .91f, -.46f, .14f, -.12f, .70f, -.35f, .04f, 0, .05f, 0, .93f, 1.00f, .02f, .75f, .28f, -.02f, .14f, -.05f, -.25f, .22f, .02f}},
    {{.27f, .14f, .91f, -.42f, .14f, -.12f, .65f, -.30f, .04f, 0, .05f, 0, .90f, .95f, .02f, .70f, .28f, -.02f, .14f, -.05f, -.25f, .22f, .02f}},
    {{.40f, .04f, .88f, -.02f, .12f, 0, .15f, 0, .04f, 0, .08f, 0, .26f, .22f, .10f, 0, .18f, -.20f, .06f, .10f, -.28f, .08f, -.02f}},
    {{.56f, 0, .90f, .01f, .06f, 0, 0, 0, .05f, 0, .10f, 0, .05f, 0, .11f, 0, .10f, -.40f, .06f, .10f, -.40f, .06f, -.03f}}};
inline const PoseKey CK_BAT[] = {
    {{0, 0, .87f, .04f, .08f, 0, .05f, -.35f, .16f, 0, .12f, 0, -.16f, 0, .14f, -.1f, .30f, -.05f, -.24f, .10f, .04f, .02f, -.02f}},
    {{.14f, -.04f, .85f, 0, .06f, .05f, -.35f, -1.0f, .20f, 0, .13f, 0, -.18f, 0, .15f, -.1f, .26f, .06f, -.34f, .0f, .12f, .12f, -.02f}},
    {{.25f, .12f, .86f, .10f, .16f, 0, .45f, .55f, .30f, 0, .13f, 0, -.16f, 0, .14f, -.75f, .42f, -.10f, .02f, .50f, -.08f, -.22f, -.05f}},
    {{.33f, .12f, .86f, .10f, .18f, -.05f, .60f, 1.05f, .30f, 0, .13f, 0, -.16f, 0, .14f, -.85f, .20f, -.06f, .24f, .34f, .0f, -.40f, -.05f}},
    {{.62f, .02f, .89f, .03f, .07f, 0, .05f, .0f, .12f, 0, .11f, 0, -.10f, 0, .12f, 0, .14f, -.34f, .03f, .12f, -.40f, .06f, -.03f}}};
inline const PoseKey CK_LAND[] = {
    {{0, 0, .80f, .10f, .28f, 0, 0, 0, .10f, 0, .13f, 0, -.06f, 0, .13f, -.1f, .22f, -.12f, .24f, .22f, -.12f, .24f, -.20f}},
    {{.09f, -.02f, .58f, .22f, .55f, 0, 0, .05f, .10f, 0, .14f, 0, -.08f, 0, .14f, -.35f, .24f, -.34f, .22f, .26f, -.36f, .20f, -.30f}},
    {{.40f, 0, .90f, .02f, .08f, 0, 0, 0, .05f, 0, .11f, 0, -.04f, 0, .11f, 0, .10f, -.47f, .08f, .10f, -.47f, .08f, -.05f}}};
inline const PoseKey CK_ROLL[] = {
    {{0, 0, .70f, .35f, .55f, 0, 0, 0, .10f, 0, .12f, 0, -.10f, 0, .12f, -.3f, .38f, -.10f, .02f, .38f, -.10f, .02f, -.5f}},
    {{.14f, .10f, .42f, 1.35f, .95f, .10f, 0, .2f, -.22f, .02f, .11f, -.9f, -.30f, .06f, .12f, -1.1f, .34f, .16f, .04f, .30f, .10f, .0f, -1.0f}},
    {{.29f, .18f, .31f, 2.95f, .95f, .10f, 0, .2f, -.02f, .68f, .10f, -2.3f, .06f, .72f, .12f, -2.5f, .28f, -.15f, -.02f, .26f, -.16f, -.02f, -2.4f}},
    {{.43f, .10f, .17f, 4.45f, .80f, 0, 0, 0, .42f, .46f, .10f, -4.6f, .36f, .40f, .12f, -4.8f, .30f, -.22f, 0, .28f, -.22f, 0, -4.4f}},
    {{.56f, -.02f, .36f, 5.60f, .70f, 0, 0, 0, .20f, .02f, .11f, -6.1f, .08f, 0, .12f, -6.28f, .30f, -.18f, .06f, .28f, -.2f, .05f, -5.9f}},
    {{.80f, 0, .90f, 6.283f, .10f, 0, 0, 0, .05f, 0, .11f, -6.283f, -.04f, 0, .11f, -6.283f, .10f, -.45f, .08f, .10f, -.45f, .08f, -6.33f}}};
inline const PoseKey CK_UPBACK[] = {
    {{0, -.42f, .13f, -1.50f, .02f, 0, 0, 0, .40f, .05f, .12f, 1.30f, .38f, .06f, .14f, 1.25f, .05f, -.42f, .20f, .05f, -.42f, .20f, 1.3f}},
    {{.32f, -.40f, .13f, -1.05f, .30f, 0, 0, .15f, .26f, .0f, .13f, .45f, .36f, .02f, .15f, .8f, -.12f, -.36f, .24f, .10f, -.36f, .20f, .7f}},
    {{.60f, -.34f, .17f, -.38f, .45f, -.12f, 0, -.25f, .04f, 0, .14f, .05f, .20f, 0, .16f, .15f, -.16f, -.42f, .22f, .30f, -.26f, .10f, .2f}},
    {{.88f, -.15f, .42f, .25f, .50f, -.08f, 0, -.15f, .04f, 0, .13f, 0, -.06f, 0, .14f, -.45f, -.02f, -.48f, .18f, .30f, -.34f, .06f, 0}},
    {{1.12f, -.02f, .74f, .18f, .28f, 0, 0, 0, .05f, 0, .11f, 0, -.05f, 0, .12f, -.1f, .16f, -.44f, .10f, .20f, -.42f, .08f, -.05f}},
    {{1.36f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
inline const PoseKey CK_UPFRONT[] = {
    {{0, .02f, .12f, 1.50f, -.02f, 0, 0, 0, -.82f, .09f, .10f, -2.5f, -.80f, .09f, .13f, -2.5f, .16f, .14f, .14f, .16f, .14f, .14f, -.2f}},
    {{.30f, -.02f, .20f, 1.28f, -.22f, 0, 0, 0, -.72f, .03f, .10f, -1.7f, -.62f, .02f, .15f, -1.6f, .34f, .02f, .10f, .34f, .02f, .10f, .1f}},
    {{.58f, -.12f, .42f, .95f, -.02f, 0, 0, .10f, -.48f, 0, .11f, -1.2f, .02f, .06f, .15f, -.2f, .42f, -.22f, .06f, .40f, -.26f, .08f, .1f}},
    {{.84f, -.04f, .56f, .45f, .28f, 0, 0, .10f, -.34f, 0, .11f, -.95f, .16f, 0, .13f, 0, .30f, -.38f, .08f, .26f, -.36f, .04f, 0}},
    {{1.10f, .02f, .80f, .15f, .18f, 0, 0, 0, -.14f, 0, .11f, -.4f, .08f, 0, .12f, 0, .14f, -.46f, .08f, .16f, -.44f, .06f, -.05f}},
    {{1.36f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
// Climbing: the root is carried up the wall by the caller; 0..1 is progress, hands are pinned to the edge until about .8.
inline const PoseKey CK_CLIMB[] = {
    {{0, -.02f, .90f, .02f, .02f, 0, 0, 0, .10f, 0, .10f, 0, -.05f, 0, .11f, -.4f, .22f, .44f, .02f, .22f, .44f, .02f, .5f}},
    {{.22f, -.10f, .96f, -.05f, -.02f, 0, 0, .1f, .20f, .20f, .10f, .55f, -.02f, .02f, .11f, -.8f, .20f, .50f, .04f, .20f, .50f, .04f, .6f}},
    {{.48f, -.06f, .94f, .10f, .05f, .03f, .1f, -.1f, .06f, .12f, .10f, -.5f, .24f, .46f, .10f, .35f, .30f, .10f, .08f, .30f, .10f, .08f, .3f}},
    {{.70f, .04f, .86f, .50f, .28f, 0, 0, 0, .02f, .24f, .10f, -.9f, .28f, .42f, .14f, .1f, .28f, -.30f, .10f, .28f, -.30f, .10f, -.2f}},
    {{.86f, .02f, .60f, .42f, .40f, 0, 0, .1f, -.22f, .10f, .11f, -.9f, .14f, .02f, .13f, 0, .26f, -.40f, .10f, .26f, -.40f, .10f, -.1f}},
    {{1, 0, .90f, .03f, .08f, 0, 0, 0, -.05f, 0, .10f, -.1f, .06f, 0, .11f, 0, .10f, -.47f, .07f, .10f, -.47f, .07f, -.05f}}};
// Over a low wall or a fence: the left hand takes the weight while the legs swing across.
inline const PoseKey CK_VAULT[] = {
    {{0, 0, .86f, .14f, .14f, 0, .1f, -.2f, .20f, .05f, .09f, -.1f, -.30f, .05f, .10f, -.9f, .36f, -.20f, .06f, .05f, -.36f, .16f, -.15f}},
    {{.30f, .02f, .98f, .28f, .22f, -.20f, .3f, -.3f, .0f, .38f, .02f, -.9f, .12f, .60f, .26f, -.5f, .16f, -.44f, .06f, .10f, -.12f, .34f, -.15f}},
    {{.62f, .04f, 1.02f, .10f, .28f, -.22f, .35f, -.4f, .34f, .60f, .02f, -.1f, .42f, .66f, .26f, .1f, -.16f, -.44f, .10f, .24f, .0f, .34f, -.15f}},
    {{1, 0, .82f, .10f, .22f, 0, 0, 0, .20f, 0, .11f, .1f, -.08f, .06f, .12f, -.3f, .12f, -.26f, .24f, .22f, -.16f, .24f, -.2f}}};
inline const PoseKey CK_COWER[] = {
    {{0, -.02f, .60f, .16f, .62f, 0, 0, .05f, .10f, 0, .12f, 0, -.14f, 0, .12f, -.45f, .16f, .24f, -.06f, .14f, .28f, -.06f, -.7f}},
    {{1, -.06f, .36f, .22f, .86f, 0, 0, 0, .08f, 0, .12f, 0, -.16f, 0, .13f, -.8f, .06f, .20f, -.11f, .04f, .22f, -.11f, -1.0f}}};
inline const PoseKey CK_HANDSUP[] = {{{0, 0, .947f, 0, .03f, 0, 0, 0, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .10f, .40f, .14f, .10f, .40f, .14f, 0}},
                                     {{1, 0, .932f, .02f, .02f, 0, 0, .04f, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .07f, .43f, .10f, .07f, .43f, .10f, -.05f}}};
inline const PoseKey CK_FALLEN[] = {
    {{0, 0, .12f, -1.48f, .03f, 0, 0, .1f, .62f, .16f, .14f, .4f, .82f, .05f, .16f, 1.2f, .10f, -.38f, .24f, .20f, -.20f, .30f, 1.2f}},
    {{1, 0, .12f, -1.30f, .12f, .05f, 0, -.1f, .60f, .18f, .12f, .4f, .78f, .06f, .18f, 1.2f, .12f, -.30f, .20f, .24f, -.12f, .18f, 1.0f}}};
// What he does while nobody touches the controls.
inline const PoseKey CK_STRETCH[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.8f, 0, .954f, -.04f, -.02f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .12f, .30f, .10f, .12f, .30f, .10f, .15f}},
    {{1.5f, 0, .967f, -.07f, -.08f, .06f, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .02f, .52f, -.06f, .02f, .52f, -.06f, .45f}},
    {{2.2f, 0, .962f, -.06f, -.08f, -.07f, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .0f, .52f, -.06f, .02f, .52f, -.06f, .40f}},
    {{3.2f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
inline const PoseKey CK_WATCH[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.5f, 0, .947f, 0, .10f, .02f, 0, .05f, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .28f, -.16f, -.14f, .06f, -.50f, .06f, -.40f}},
    {{1.6f, 0, .947f, 0, .10f, .02f, 0, .05f, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .28f, -.15f, -.14f, .06f, -.50f, .06f, -.42f}},
    {{2.2f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
inline const PoseKey CK_SHAKE[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.5f, 0, .932f, 0, .08f, -.08f, .1f, -.1f, .04f, 0, .08f, 0, .16f, .14f, .12f, .3f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.35f}},
    {{.8f, 0, .932f, 0, .08f, -.08f, -.1f, .1f, .04f, 0, .08f, 0, .02f, .12f, .16f, -.5f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.35f}},
    {{1.1f, 0, .932f, 0, .08f, -.08f, .1f, -.1f, .04f, 0, .08f, 0, .16f, .14f, .12f, .3f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.30f}},
    {{1.7f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
#define CLIP(a) \
  Clip { a, (int)(sizeof(a) / sizeof(a[0])) }
inline const Clip CL_JAB = CLIP(CK_JAB), CL_CROSS = CLIP(CK_CROSS), CL_HOOK = CLIP(CK_HOOK), CL_KICK = CLIP(CK_KICK), CL_BAT = CLIP(CK_BAT),
                  CL_LAND = CLIP(CK_LAND), CL_ROLL = CLIP(CK_ROLL), CL_UPBACK = CLIP(CK_UPBACK), CL_UPFRONT = CLIP(CK_UPFRONT), CL_CLIMB = CLIP(CK_CLIMB),
                  CL_VAULT = CLIP(CK_VAULT), CL_COWER = CLIP(CK_COWER), CL_HANDSUP = CLIP(CK_HANDSUP), CL_FALLEN = CLIP(CK_FALLEN),
                  CL_STRETCH = CLIP(CK_STRETCH), CL_WATCH = CLIP(CK_WATCH), CL_SHAKE = CLIP(CK_SHAKE);
#undef CLIP

PoseKey keyAt(const Clip &c, float t);  // smooth through the keys, flat at both ends
inline PoseKey mixKey(const PoseKey &a, const PoseKey &b, float t) {
  PoseKey o;
  for (int i = 0; i < KP_N; i++) o.v[i] = lerp(a.v[i], b.v[i], t);
  return o;
}
BodyIn poseBody(vec3 p, float yaw, const PoseKey &key, const Look &L, float grip = 0);
inline Skel clipSkel(vec3 p, float yaw, const Clip &c, float t, const Look &L, float grip = 0) {
  return sized(solveBody(poseBody(p, yaw, keyAt(c, t), L, grip)), p, L.scale);
}
// Puts a hand somewhere definite. w 0..1 how much; pole: where the elbow points; palm: the way the palm faces (its length sets the grip, .11 is a fist).
inline void reachTo(BodyIn &b, int q, vec3 target, vec3 pole, float w, vec3 palm = {0, 0, 0}) {
  vec3 &h = q ? b.haR : b.haL, &e = q ? b.elbR : b.elbL;
  h = lerp(h, target, w);
  e = lerp(norm(e), norm(pole), w);
  if (len(palm) > .01f && w > .5f) (q ? b.pmR : b.pmL) = palm;
}
// Turns a closed hand so that what it holds sticks out of the thumb side along t.
inline void gripAlong(BodyIn &b, int q, vec3 t) {
  vec3 fd = norm((q ? b.haR : b.haL) - shoulderAt(b, q));
  vec3 pm = norm(cross(t, fd));
  (q ? b.pmR : b.pmL) = pm * (q ? .112f : -.112f);
}
// Both hands on a gun pointed along d. kick 0..1 is the recoil; small guns are held at arm's length, long ones close.
void aimPose(BodyIn &b, vec3 d, bool smg, float w, float kick);

// ---- working with finished skeletons ---------------------------------------------
inline const int8_t PARENT[J_N] = {-1,     J_PELVIS, J_CHEST,  J_NECK, J_HEAD, J_CHEST, J_SHL, J_ELL, J_CHEST, J_SHR, J_ELR, J_PELVIS,
                                   J_HIPL, J_KNL,    J_PELVIS, J_HIPR, J_KNR,  J_ANL,   J_ANR, J_ANL, J_ANR,   J_HAL, J_HAR};
// Between two poses, bone by bone, so that limbs keep their length on the way.
Skel blendSkel(const Skel &a, const Skel &b, float t);
inline Skel moved(Skel k, vec3 from, float y0, vec3 to, float y1) {
  quat q = qaxis({0, 1, 0}, y0 - y1);
  for (auto &p : k.j) p = to + qrot(q, p - from);
  return k;
}  // carries a pose along with a body that has moved and turned
