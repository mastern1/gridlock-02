// CarBuild: the shape of every kind of car.

#include <algorithm>
#include <cmath>
#include <initializer_list>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/car_build.h"
#include "vehicles/car_signs.h"
#include "vehicles/car_skin.h"
#include "vehicles/vehicle.h"

// ---- the models ---------------------------------------------------------------
CarDef CarBuild::defOf(int k) {
  CarDef d;
  const VehSpec &s = VEH[k];
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.overF = .012f;
  d.overR = .03f;
  d.rs = .045f;
  d.flare = .012f;
  d.ra = s.wheelR + .055f;
  d.bowT = .06f;
  d.edge = .05f;
  d.bulge = .012f;
  auto shift = [](Tab &t, float mid_, float f, float r) {
    for (auto &p : t) p.x += p.x > mid_ ? f : r;
  };
  switch (k) {
    case VK_SEDAN:  // mid-nineties family four-door: soft corners, low nose, arched roof
      d.plan = {{2.64f, 0},    {2.62f, .28f},  {2.545f, .56f}, {2.39f, .76f},  {2.10f, .885f},  {1.56f, .94f},   {.6f, .965f},
                {-.5f, .967f}, {-1.42f, .95f}, {-2.1f, .905f}, {-2.43f, .80f}, {-2.575f, .58f}, {-2.625f, .28f}, {-2.64f, 0}};
      d.sh = {{-2.64f, .925f}, {-2.45f, .965f}, {-1.7f, .975f}, {0, .945f}, {1.0f, .91f}, {1.7f, .835f}, {2.1f, .760f}, {2.35f, .728f}, {2.64f, .715f}};
      d.ctr = {{-2.64f, .94f}, {-2.5f, 1.0f}, {-1.8f, 1.045f}, {1.0f, .985f}, {1.6f, .935f}, {2.2f, .825f}, {2.5f, .745f}, {2.64f, .715f}};
      d.side = {{.16f, .12f}, {.22f, .075f}, {.30f, .032f}, {.42f, .006f}, {.55f, 0}, {.68f, .006f}, {.80f, .022f}, {.92f, .046f}, {1.0f, .06f}};
      d.nose = {{.16f, .15f}, {.24f, .045f}, {.32f, .006f}, {.42f, 0}, {.52f, .018f}, {.56f, .045f}, {.60f, .06f}, {.68f, .095f}, {.75f, .13f}};
      d.tail = {{.18f, .13f}, {.28f, .035f}, {.40f, 0}, {.54f, .012f}, {.60f, .045f}, {.65f, .055f}, {.78f, .07f}, {.93f, .11f}};
      d.over = {{-2.05f, .085f}, {-1.80f, .014f}, {1.08f, .014f}, {1.22f, .070f}};
      d.y0 = .19f;
      d.yb = .275f;
      d.yF = .545f;
      d.yR = .585f;
      d.rs = .055f;
      d.A[0] = {1.08f, .91f};
      d.A[1] = {.60f, 1.245f};
      d.A[2] = {.13f, 1.355f};
      d.C[0] = {-1.86f, .975f};
      d.C[1] = {-1.34f, 1.30f};
      d.C[2] = {-.82f, 1.372f};
      d.roofUp = .040f;
      d.crown = .055f;
      d.roofW = .600f;
      d.bulge = .018f;
      d.bowF = .18f;
      d.bowR = .13f;
      d.edge = .06f;
      break;
    case VK_COMPACT:  // three-door hatchback
      d.plan = {{1.95f, 0},   {1.935f, .25f},  {1.87f, .50f},   {1.73f, .675f}, {1.48f, .775f},  {1.1f, .818f}, {.3f, .838f},
                {-.7f, .84f}, {-1.25f, .828f}, {-1.62f, .775f}, {-1.83f, .66f}, {-1.925f, .42f}, {-1.95f, 0}};
      d.sh = {{-1.95f, .935f}, {-1.6f, .955f}, {0, .93f}, {.85f, .90f}, {1.3f, .825f}, {1.55f, .772f}, {1.75f, .748f}, {1.95f, .740f}};
      d.ctr = {{-1.95f, .945f}, {-1.6f, .97f}, {.85f, .975f}, {1.3f, .905f}, {1.7f, .795f}, {1.95f, .740f}};
      d.side = {{.14f, .10f}, {.20f, .06f}, {.30f, .022f}, {.45f, .003f}, {.56f, 0}, {.70f, .008f}, {.82f, .022f}, {.95f, .045f}};
      d.nose = {{.14f, .13f}, {.22f, .035f}, {.32f, 0}, {.44f, .004f}, {.52f, .03f}, {.56f, .05f}, {.62f, .065f}, {.72f, .10f}};
      d.tail = {{.16f, .11f}, {.26f, .025f}, {.38f, 0}, {.52f, .008f}, {.57f, .04f}, {.7f, .048f}, {.93f, .075f}};
      d.over = {{-2, .016f}, {.90f, .014f}, {1.04f, .060f}};
      d.overR = .016f;
      d.y0 = .17f;
      d.yb = .25f;
      d.yF = .52f;
      d.yR = .555f;
      d.A[0] = {.90f, .90f};
      d.A[1] = {.47f, 1.24f};
      d.A[2] = {.06f, 1.375f};
      d.C[0] = {-1.82f, .945f};
      d.C[1] = {-1.68f, 1.25f};
      d.C[2] = {-1.42f, 1.385f};
      d.roofUp = .022f;
      d.crown = .05f;
      d.roofW = .555f;
      d.bowF = .15f;
      d.bowR = .075f;
      d.bowT = .045f;
      break;
    case VK_SPORT:  // mid-engined wedge
      d.plan = {{2.22f, 0},    {2.195f, .32f}, {2.10f, .59f},  {1.91f, .785f},  {1.66f, .890f}, {1.36f, .938f}, {.6f, .925f},
                {-.2f, .928f}, {-1.0f, .950f}, {-1.5f, .950f}, {-1.92f, .905f}, {-2.12f, .80f}, {-2.19f, .52f}, {-2.21f, 0}};
      d.sh = {{-2.22f, .80f}, {-1.9f, .835f}, {-1.24f, .845f}, {-.4f, .775f},  {.4f, .735f},
              {1.0f, .738f},  {1.38f, .752f}, {1.72f, .672f},  {2.05f, .535f}, {2.22f, .475f}};
      d.ctr = {{-2.22f, .82f}, {-2.0f, .855f}, {-1.4f, .905f}, {1.1f, .745f}, {1.5f, .668f}, {1.9f, .565f}, {2.12f, .505f}, {2.22f, .475f}};
      d.side = {{.10f, .12f}, {.16f, .07f}, {.24f, .02f}, {.34f, .002f}, {.42f, 0}, {.55f, .012f}, {.68f, .040f}, {.82f, .075f}};
      d.nose = {{.10f, .15f}, {.16f, .04f}, {.22f, 0}, {.32f, .006f}, {.40f, .040f}, {.46f, .085f}};
      d.tail = {{.18f, .14f}, {.28f, .03f}, {.40f, 0}, {.52f, .02f}, {.58f, .04f}, {.80f, .07f}};
      d.over = {{-1.52f, .085f}, {-1.32f, .014f}, {1.06f, .014f}, {1.16f, .125f}, {1.6f, .15f}};
      d.overF = .010f;
      d.y0 = .13f;
      d.yb = .225f;
      d.yF = .355f;
      d.yR = .515f;
      d.rs = .05f;
      d.flare = .014f;
      d.A[0] = {1.06f, .738f};
      d.A[1] = {.44f, .985f};
      d.A[2] = {-.04f, 1.052f};
      d.C[0] = {-1.42f, .85f};
      d.C[1] = {-.86f, 1.03f};
      d.C[2] = {-.46f, 1.062f};
      d.roofUp = .012f;
      d.crown = .045f;
      d.roofW = .50f;
      d.bulge = .010f;
      d.bowF = .20f;
      d.bowR = .06f;
      d.bowT = .06f;
      d.edge = .045f;
      break;
    case VK_MUSCLE:  // long hood, hips, fastback
      d.plan = {{2.46f, 0},    {2.455f, .40f}, {2.43f, .70f},   {2.36f, .85f},   {2.15f, .925f}, {1.5f, .95f},   {.7f, .935f},
                {-.2f, .940f}, {-1.2f, .970f}, {-1.85f, .950f}, {-2.25f, .895f}, {-2.40f, .78f}, {-2.445f, .5f}, {-2.455f, 0}};
      d.sh = {{-2.46f, .865f}, {-2.2f, .900f}, {-1.35f, .915f}, {-.55f, .872f}, {.3f, .855f}, {1.0f, .855f}, {1.8f, .828f}, {2.3f, .790f}, {2.46f, .765f}};
      d.ctr = {{-2.46f, .875f}, {-2.25f, .93f}, {-1.9f, .945f}, {.5f, .945f}, {1.2f, .920f}, {1.9f, .878f}, {2.35f, .812f}, {2.46f, .765f}};
      d.side = {{.16f, .14f}, {.24f, .08f}, {.34f, .035f}, {.48f, .008f}, {.60f, 0}, {.67f, .001f}, {.72f, .010f}, {.80f, .020f}, {.92f, .038f}};
      d.nose = {{.16f, .20f}, {.26f, .10f}, {.36f, .035f}, {.40f, .01f}, {.52f, .01f}, {.555f, .045f}, {.62f, .050f}, {.74f, .025f}, {.80f, .02f}};
      d.tail = {{.18f, .16f}, {.28f, .06f}, {.38f, .02f}, {.52f, .015f}, {.56f, .05f}, {.70f, .055f}, {.86f, .03f}};
      d.over = {{-2.22f, .11f}, {-2.02f, .014f}, {.60f, .014f}, {.74f, .10f}};
      d.y0 = .19f;
      d.yb = .28f;
      d.yF = .545f;
      d.yR = .555f;
      d.rs = .035f;
      d.flare = .010f;
      d.ra = .40f;
      d.A[0] = {.58f, .857f};
      d.A[1] = {.22f, 1.120f};
      d.A[2] = {-.08f, 1.205f};
      d.C[0] = {-2.06f, .905f};
      d.C[1] = {-1.22f, 1.200f};
      d.C[2] = {-.76f, 1.225f};
      d.roofUp = .012f;
      d.crown = .055f;
      d.roofW = .575f;
      d.bulge = .012f;
      d.bowF = .17f;
      d.bowR = .07f;
      break;
    case VK_SUV:  // truck-based wagon
      d.plan = {{2.52f, 0},     {2.51f, .38f}, {2.47f, .70f},   {2.36f, .875f}, {2.12f, .955f}, {1.5f, .995f},  {.5f, 1.01f},
                {-1.0f, 1.01f}, {-1.8f, 1.0f}, {-2.22f, .965f}, {-2.43f, .87f}, {-2.50f, .68f}, {-2.52f, .35f}, {-2.52f, 0}};
      d.sh = {{-2.52f, 1.13f}, {-1.5f, 1.145f}, {0, 1.135f}, {.9f, 1.12f}, {1.6f, 1.075f}, {2.2f, 1.02f}, {2.52f, .995f}};
      d.ctr = {{-2.52f, 1.14f}, {.9f, 1.205f}, {1.6f, 1.160f}, {2.2f, 1.085f}, {2.42f, 1.03f}, {2.52f, .995f}};
      d.side = {{.28f, .12f}, {.36f, .06f}, {.46f, .018f}, {.60f, 0}, {.85f, 0}, {.98f, .010f}, {1.12f, .035f}};
      d.nose = {{.30f, .12f}, {.40f, .03f}, {.47f, 0}, {.62f, 0}, {.68f, .02f}, {.72f, .06f}, {.85f, .075f}, {.98f, .10f}};
      d.tail = {{.32f, .12f}, {.42f, .03f}, {.50f, 0}, {.64f, 0}, {.69f, .02f}, {.73f, .06f}, {.9f, .065f}, {1.13f, .085f}};
      d.over = {{-3, .016f}, {1.02f, .014f}, {1.18f, .080f}};
      d.overR = .016f;
      d.y0 = .36f;
      d.yb = .46f;
      d.yF = .705f;
      d.yR = .705f;
      d.ra = .475f;
      d.flare = .022f;
      d.A[0] = {1.02f, 1.117f};
      d.A[1] = {.68f, 1.52f};
      d.A[2] = {.36f, 1.745f};
      d.C[0] = {-2.38f, 1.132f};
      d.C[1] = {-2.31f, 1.55f};
      d.C[2] = {-2.17f, 1.765f};
      d.roofUp = .015f;
      d.crown = .065f;
      d.roofW = .72f;
      d.bulge = .015f;
      d.bowF = .17f;
      d.bowR = .07f;
      d.bowT = .05f;
      d.edge = .06f;
      break;
    case VK_VAN:  // full-size panel van
      d.plan = {{2.72f, 0},     {2.70f, .36f},  {2.63f, .66f},  {2.47f, .84f},  {2.18f, .93f},  {1.74f, .965f}, {.8f, .985f},
                {-1.5f, .985f}, {-2.3f, .980f}, {-2.6f, .955f}, {-2.69f, .87f}, {-2.715f, .5f}, {-2.72f, 0}};
      d.sh = {{-2.72f, 1.18f}, {1.5f, 1.18f}, {1.95f, 1.145f}, {2.2f, 1.045f}, {2.42f, .965f}, {2.72f, .935f}};
      d.ctr = {{-2.72f, 1.18f}, {1.8f, 1.245f}, {2.2f, 1.140f}, {2.52f, 1.005f}, {2.72f, .935f}};
      d.side = {{.24f, .10f}, {.32f, .045f}, {.44f, .010f}, {.60f, 0}, {.9f, 0}, {1.05f, .008f}, {1.18f, .022f}};
      d.nose = {{.24f, .12f}, {.34f, .02f}, {.42f, 0}, {.56f, 0}, {.61f, .02f}, {.65f, .06f}, {.80f, .08f}, {.92f, .12f}};
      d.tail = {{.28f, .10f}, {.36f, .01f}, {.42f, 0}, {.54f, 0}, {.58f, .02f}, {.62f, .04f}, {1.18f, .045f}};
      d.over = {{-3, .010f}, {1.98f, .014f}, {2.12f, .070f}};
      d.overR = .010f;
      d.y0 = .30f;
      d.yb = .40f;
      d.yF = .625f;
      d.yR = .60f;
      d.ra = .43f;
      d.A[0] = {1.98f, 1.140f};
      d.A[1] = {1.66f, 1.62f};
      d.A[2] = {1.34f, 1.955f};
      d.C[0] = {-2.64f, 1.18f};
      d.C[1] = {-2.62f, 1.6f};
      d.C[2] = {-2.54f, 1.985f};
      d.roofUp = .012f;
      d.crown = .085f;
      d.roofW = .845f;
      d.bulge = .020f;
      d.bowF = .19f;
      d.bowR = .02f;
      d.bowT = .07f;
      d.edge = .09f;
      break;
    case VK_TRUCK:  // the cab only; the box is a separate thing
      d.plan = {{3.72f, 0},    {3.70f, .5f},   {3.62f, .84f}, {3.42f, 1.0f}, {3.0f, 1.045f}, {2.3f, 1.06f},
                {1.6f, 1.06f}, {1.40f, 1.02f}, {1.33f, .85f}, {1.31f, .5f},  {1.31f, 0}};
      d.sh = {{1.31f, 1.50f}, {3.0f, 1.49f}, {3.45f, 1.44f}, {3.72f, 1.37f}};
      d.ctr = {{1.31f, 1.50f}, {3.0f, 1.56f}, {3.45f, 1.505f}, {3.72f, 1.37f}};
      d.side = {{.5f, .09f}, {.62f, .04f}, {.75f, .008f}, {.95f, 0}, {1.25f, 0}, {1.5f, .02f}};
      d.nose = {{.46f, .10f}, {.52f, .02f}, {.56f, 0}, {.74f, 0}, {.79f, .02f}, {.83f, .05f}, {1.1f, .065f}, {1.4f, .11f}};
      d.tail = {{.5f, .02f}, {1.5f, .02f}};
      d.over = {{0, .012f}, {3.36f, .014f}, {3.5f, .04f}};
      d.y0 = .62f;
      d.yb = .80f;
      d.yF = .80f;
      d.yR = .80f;
      d.ra = .53f;
      d.flare = .014f;
      d.axR = -9;
      d.A[0] = {3.40f, 1.446f};
      d.A[1] = {3.26f, 1.98f};
      d.A[2] = {3.02f, 2.36f};
      d.C[0] = {1.40f, 1.50f};
      d.C[1] = {1.40f, 2.0f};
      d.C[2] = {1.42f, 2.38f};
      d.roofUp = .015f;
      d.crown = .075f;
      d.roofW = .90f;
      d.bulge = .015f;
      d.bowF = .20f;
      d.bowR = .02f;
      d.bowT = .07f;
      d.edge = .08f;
      break;
    case VK_BUS:
      d.plan = {{5.65f, 0},     {5.64f, .6f},    {5.58f, .98f},   {5.42f, 1.17f}, {5.15f, 1.25f}, {4.15f, 1.268f}, {0, 1.27f},
                {-4.6f, 1.27f}, {-5.35f, 1.25f}, {-5.55f, 1.16f}, {-5.63f, .95f}, {-5.65f, .6f},  {-5.65f, 0}};
      d.sh = {{-5.65f, 1.30f}, {5.0f, 1.30f}, {5.4f, 1.22f}, {5.65f, 1.14f}};
      d.ctr = {{-5.65f, 1.30f}, {5.0f, 1.30f}, {5.4f, 1.22f}, {5.65f, 1.14f}};
      d.side = {{.28f, .05f}, {.36f, .012f}, {.5f, 0}, {1.0f, 0}, {1.3f, .004f}};
      d.nose = {{.30f, .06f}, {.40f, .01f}, {.46f, 0}, {.72f, 0}, {.77f, .02f}, {1.14f, .035f}};
      d.tail = {{.30f, .04f}, {.42f, 0}, {.70f, 0}, {.74f, .02f}, {1.3f, .02f}};
      d.over = {{-6, .006f}, {6, .006f}};
      d.overF = .006f;
      d.overR = .006f;
      d.rs = .02f;
      d.y0 = .30f;
      d.yb = .40f;
      d.yF = .76f;
      d.yR = .76f;
      d.ra = .60f;
      d.flare = .006f;
      d.A[0] = {5.50f, 1.19f};
      d.A[1] = {5.46f, 2.1f};
      d.A[2] = {5.26f, 2.90f};
      d.C[0] = {-5.56f, 1.30f};
      d.C[1] = {-5.56f, 2.1f};
      d.C[2] = {-5.50f, 2.92f};
      d.roofUp = .005f;
      d.crown = .13f;
      d.roofW = 1.06f;
      d.bulge = .055f;
      d.bowF = .10f;
      d.bowR = .04f;
      d.bowT = .10f;
      d.edge = .22f;
      break;
    default:  // body-on-frame four-door, long, wide and upright: taxi, police car and, stretched, the limousine
      d.plan = {{2.64f, 0},    {2.63f, .30f},  {2.585f, .60f},  {2.47f, .79f},  {2.22f, .895f},  {1.56f, .945f}, {.6f, .965f},
                {-.5f, .967f}, {-1.42f, .95f}, {-2.10f, .915f}, {-2.45f, .82f}, {-2.585f, .62f}, {-2.63f, .30f}, {-2.64f, 0}};
      d.sh = {{-2.64f, .90f}, {-2.45f, .935f}, {-1.7f, .955f}, {-.3f, .947f}, {1.0f, .925f}, {1.7f, .872f}, {2.15f, .800f}, {2.4f, .772f}, {2.64f, .762f}};
      d.ctr = {{-2.64f, .915f}, {-2.5f, .97f}, {-1.75f, 1.02f}, {1.0f, 1.0f}, {1.6f, .960f}, {2.2f, .870f}, {2.5f, .795f}, {2.64f, .762f}};
      d.side = {{.16f, .115f}, {.22f, .075f}, {.30f, .035f}, {.45f, .010f}, {.60f, 0}, {.70f, .002f}, {.80f, .012f}, {.92f, .036f}, {1.0f, .05f}};
      d.nose = {{.18f, .13f},   {.25f, .05f},  {.31f, .018f}, {.36f, .004f}, {.50f, 0},
                {.535f, .010f}, {.56f, .040f}, {.60f, .055f}, {.70f, .078f}, {.78f, .110f}};
      d.tail = {{.20f, .14f},   {.27f, .055f},  {.33f, .018f}, {.38f, .004f}, {.51f, 0},
                {.545f, .010f}, {.572f, .040f}, {.62f, .052f}, {.75f, .068f}, {.90f, .10f}};
      d.over = {{-1.95f, .085f}, {-1.70f, .014f}, {.98f, .014f}, {1.12f, .075f}};
      d.y0 = .19f;
      d.yb = .275f;
      d.yF = .555f;
      d.yR = .565f;
      d.A[0] = {.98f, .925f};
      d.A[1] = {.56f, 1.235f};
      d.A[2] = {.20f, 1.355f};
      d.C[0] = {-1.76f, .955f};
      d.C[1] = {-1.34f, 1.25f};
      d.C[2] = {-1.00f, 1.365f};
      d.roofUp = .030f;
      d.crown = .055f;
      d.roofW = .615f;
      d.bowF = .16f;
      d.bowR = .10f;
      if (k == VK_LIMO) {
        shift(d.plan, 0, 1.41f, -1.41f);
        shift(d.sh, 0, 1.41f, -1.41f);
        shift(d.ctr, 0, 1.41f, -1.41f);
        shift(d.over, 0, 1.52f, -1.36f);
        for (auto &a : d.A) a.x += 1.52f;
        for (auto &a : d.C) a.x -= 1.36f;
        d.roofUp = .012f;
      }
      break;
  }
  return d;
}

// ---- shared assemblies ----
void CarBuild::side4(const Edge &a, const Edge &b, const Edge &c, const Edge &d_, float xNose, float xTail, Finish rockerF) {
  wing(o.body, a(.9f), xNose, a, false);
  wing(o.body, xTail, d_(.9f), d_, true);
  arches(rockerF);
  door(0, b, a, inner, b(.8f) + .16f, sh.sh(sh.uOf(b(.8f))) - .155f);
  if (d_ != nullptr && c != nullptr) door(1, d_, c, inner, d_(.8f) + .15f, sh.sh(sh.uOf(d_(.8f))) - .150f);
  o.pivot[VP_DOOR_FL] = {a(.6f), .6f, -sh.side(a(.6f), .6f).z + .03f};
  o.pivot[VP_DOOR_FR] = o.pivot[VP_DOOR_FL] * vec3{1, 1, -1};
  o.pivot[VP_DOOR_RL] = {c ? c(.6f) : 0, .6f, -sh.side(c ? c(.6f) : 0, .6f).z + .03f};
  o.pivot[VP_DOOR_RR] = o.pivot[VP_DOOR_RL] * vec3{1, 1, -1};
}

void CarBuild::arches(Finish rockerF) {
  lipAndWell(o.body, false);
  if (sh.d.axR > -8) lipAndWell(o.body, true);
  rocker(o.body, rockerF);
}

void CarBuild::hood(float xCorner, float xBase, float bow) {
  Pen k(&o.part[VP_HOOD]);
  k.m.st = paint;
  k.hy = 0;
  auto f = lid(false, xCorner, xBase, bow, .004f);
  k.grid(lin(0, 1, std::max(n(8), (int)((xCorner - xBase) / step))), lin(-1, 1, n(14)), f, hi ? 15 : 0);
  if (hi) {
    k.in = true;
    k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
    k.grid(lin(.05f, .95f, 8), lin(-.80f, .80f, 12), [&](float a, float b) {
      vec3 p = f(a, b);
      p.y -= .034f;
      return p;
    });
  }
  o.pivot[VP_HOOD] = {xBase, sh.topY(xBase, 0) - .02f, 0};
  Pen c(&o.body);
  c.hy = 0;
  c.m.st = S(0x101112, M_PLAIN, .8f);
  float zc = lidZ(xBase);
  c.grid({0, .5f, 1}, lin(-1, 1, n(10)), [&](float a, float b) {
    float q_ = 1 - powf(fabsf(b), 2.4f), x0 = xBase + bow * q_, x1 = sh.screen(false, b, 0).x + .012f;
    vec3 p = sh.top(lerp(x0, x1, a), b * zc);
    p.y -= .012f * sinf(a * PI);
    return p;
  });
  wipers(sh.d.A[0].x + sh.d.bowF, .52f, sh.topY(xBase - .03f, 0) + .012f);
}

void CarBuild::trunk(float xCorner, float xBase, float bow, float faceT, float faceY) {
  const CarDef &c = sh.d;
  Pen k(&o.part[VP_TRUNK]);
  k.m.st = paint;
  k.hy = 0;
  auto f = lid(true, xCorner, xBase, -bow, .004f);
  k.grid(lin(0, 1, n(8)), lin(-1, 1, n(12)), f, hi ? 14 : 0);
  if (hi) {
    k.in = true;
    k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
    k.grid(lin(.05f, .97f, 6), lin(-.92f, .92f, 10), [&](float a, float b) {
      vec3 p = f(a, b);
      p.y -= .024f;
      return p;
    });
  }
  o.pivot[VP_TRUNK] = {xBase, sh.topY(xBase, 0) - .02f, 0};
  if (faceT > 0)
    both(o.part[VP_TRUNK], [&](Pen &h) {
      h.m.st = paint;
      h.grid(
          cuts(0, faceT, step), hi ? Cuts{0, .3f, .6f, .85f, .95f, 1.1f} : Cuts{0, .9f, 1.1f},
          [&](float t, float v) {
            float u = sh.L - t, y1 = sh.sh(u) - c.rs, a = PI / 2 * c.rs;
            float w = v < .85f ? lerp(faceY, y1, v / .85f) : y1 + (v - .85f) / .25f * (a + sh.over(u) - .002f);
            return sh.tub(u, w);
          },
          2 | 4);
    });
  Pen b(&o.body);
  b.hy = 0;
  b.m.st = paint;
  float zd = lidZ(xBase);
  b.grid({0, 1}, lin(-1, 1, n(10)), [&](float a, float t) {
    float q_ = 1 - powf(fabsf(t), 2.4f), x0 = xBase - bow * q_, x1 = sh.screen(true, t, 0).x;
    return sh.top(lerp(x0, x1, a), t * lerp(zd, sh.G(1, 0).z, a));
  });
}

void CarBuild::tailgate(float faceT, float faceY, float my0) {
  const CarDef &c = sh.d;
  screen(true, o.part[VP_TRUNK], o.pane[VP_GLASS_R], 0, .05f, my0, .06f);
  both(o.part[VP_TRUNK], [&](Pen &h) {
    h.m.st = paint;
    h.grid(
        cuts(0, faceT, step), hi ? Cuts{0, .2f, .4f, .6f, .85f, .95f, 1.1f, 1.25f} : Cuts{0, .9f, 1.1f, 1.25f},
        [&](float t, float v) {
          float u = sh.L - t, y1 = sh.sh(u) - c.rs, a = PI / 2 * c.rs;
          if (v <= 1.1f) return sh.tub(u, v < .85f ? lerp(faceY, y1, v / .85f) : y1 + (v - .85f) / .25f * (a + sh.over(u) - .002f));
          vec3 p = sh.tub(u, y1 + a + sh.over(u) - .002f), q_ = sh.screen(true, clampf(p.z / sh.G(1, 0).z, -1, 1), 0);
          return lerp(p, q_, (v - 1.1f) / .15f);
        },
        2 | 4);
  });
  if (hi) {
    Pen k(&o.part[VP_TRUNK]);
    k.in = true;
    k.m.st = S(0x3a3a3c, M_PLAIN, .9f);
    k.grid(lin(-faceT * .95f, faceT * .95f, 5), {0, 1}, [&](float t, float v) { return sh.skin(sh.L - t, lerp(faceY + .02f, sh.sh(sh.L) - .06f, v), -.05f); });
  }
  vec3 r = sh.roof(1, 0);
  o.pivot[VP_TRUNK] = {r.x, r.y - .02f, 0};
}

void CarBuild::seats(std::initializer_list<vec3> rows, float w) {
  if (hi)
    for (auto &r : rows) {
      if (r.x == s.seat.x)
        for (float z : {s.seat.z, -s.seat.z}) seat(o.body, {r.x, r.y, z}, .235f, seatF);
      else
        bench(o.body, {r.x, r.y, 0}, w, seatF);
    }
}

void CarBuild::shelf(float x0, float y, float w) {
  if (!hi) return;
  Pen k(&o.body);
  k.m.st = S(seatF.col * .6f, M_CLOTH, .95f);
  k.grid({0, 1}, lin(-1, 1, 4), [&](float a, float b) {
    vec3 r = sh.screen(true, b * .95f, .02f);
    return vec3{lerp(x0, r.x + .02f, a), y, b * w};
  });
  k.m.bbox({x0 - .04f, .27f, -w}, {x0, y, w});
}

void CarBuild::plates(float yF, float yR, int partR, float offF, float offR) {
  o.plate[0] = on(0, yF, offF);
  o.plate[1] = on(sh.L, yR, offR);
  o.plateOn[1] = partR;
}

void CarBuild::badge(Mesh &d, float u, float w, float W, int i) {
  if (hi) {
    decal(d, u, w, W, W * .21f, CarSigns::badge[i]);
  }
}
