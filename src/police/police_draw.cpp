// Police: what is drawn of them.

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "characters/person.h"
#include "characters/ragdoll.h"
#include "core/math.h"
#include "game/snap.h"
#include "player/player.h"
#include "police/police.h"
#include "render/environment.h"
#include "render/fx.h"
#include "render/gpu.h"
#include "render/mesh.h"
#include "render/renderer.h"
#include "vehicles/car_signs.h"
#include "vehicles/garage.h"
#include "vehicles/vehicle.h"

// ---- pictures ----
void Police::write(Snap &s) const {
  for (int k = 0; k < LAW_N; k++) {
    const Actor &n = a[k];
    NpcS o;
    if (n.on) {
      o.id = (int16_t)n.id;
      o.p = n.p;
      o.yaw = n.yaw;
      o.phase = n.phase;
      o.speed = n.sp;
      o.react = n.react;
      o.gaze = 0;
      const bool drawn = n.role == AR_THUG ? n.hostile || !n.gun() : n.aim > .05f || (n.role == AR_SWAT) || (hero.stars() >= 3 && n.job != Actor::BEAT);
      o.item = drawn || n.swing >= 0 ? (int16_t)((n.swing >= 0 && n.blow == 4 ? WP_BAT : n.weapon) | (n.flash > 0 ? 16 : 0)) : (int16_t)0;
      if (n.rag >= 0) {
        o.pose = PK_RAGDOLL;
        o.a = (float)(RAG_N + n.rag);
        s.rag[RAG_N + n.rag].npc = (int16_t)(NPC_N + k);
        s.rag[RAG_N + n.rag].k = rag[n.rag].skel(n.look);
        o.item = 0;
      } else if (n.out) {
        o.pose = PK_FALLEN;
        o.a = n.downT;
        o.item = 0;
      } else if (n.swing >= 0) {
        o.pose = PK_PUNCH;
        o.a = n.swing;
        o.b = (float)n.blow;
      } else if (n.aim > .25f) {
        o.pose = PK_AIM;
        o.a = n.pitch - (1 - smooth(.25f, .85f, n.aim)) * .9f;
        o.b = n.kick;
        o.cheer = n.crouch;
      } else if (n.job == Actor::FLEE) {
        o.pose = PK_RUN;
        o.b = .5f;
      }
    }
    s.npc[NPC_N + k] = o;
  }
  for (auto &c : cars.v)
    if (c.on && holes[c.id] && holesGen[c.id] == c.gen && !c.wrecked && c.up().y > .8f) {
      VehS &o = s.veh_[c.id];
      float roll = 0, nose = 0;
      for (int w = 0; w < 4; w++)
        if (holes[c.id] >> w & 1) o.p.y -= .018f, roll += w & 1 ? 1 : -1, nose += w < 2 ? -1 : 1;
      const VehSpec &q = c.s();
      o.q = qmul(o.q, qmul(qaxis({1, 0, 0}, roll * .018f / q.track), qaxis({0, 0, 1}, nose * .036f / (q.axF - q.axR))));
    }  // a corner that sits on its rim
  LawS &l = s.law;
  l.heli = heli.on;
  l.p = heli.p;
  l.q = heli.q;
  l.rotor = heli.t * 31;
  l.beam = heli.beam;
  for (int i = 0; i < STRIPS; i++) l.strip[i] = strip[i];
  int n = 0;
  for (auto &m : u)
    if (m.on && m.law && n < 6 && cars.v[m.car].on && cars.v[m.car].gen == m.gen && cars.v[m.car].kind != VK_POLICE) l.armour[n++] = (int16_t)m.car;
}
static void chopperMesh(Mesh &o, Mesh &blades, Mesh &strip) {
  MB m(&o);
  const vec3 navy = rgb(0x16233f), white = rgb(0xdadde2);
  auto ring = [&](float x, float y, float h, float w, vec3 c) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, c, M_CARPAINT, .28f}; };
  const Ring body[] = {ring(2.75f, 1.02f, .10f, .12f, navy), ring(2.5f, 1.06f, .36f, .42f, navy),   ring(1.9f, 1.18f, .62f, .74f, navy),
                       ring(1.0f, 1.32f, .84f, .94f, navy),  ring(.1f, 1.42f, .95f, 1.0f, navy),    ring(-.9f, 1.5f, .90f, .96f, navy),
                       ring(-1.7f, 1.68f, .62f, .66f, navy), ring(-2.4f, 1.92f, .34f, .32f, white), ring(-3.1f, 1.98f, .29f, .27f, white),
                       ring(-3.3f, 2.0f, .28f, .26f, navy),  ring(-4.6f, 2.1f, .22f, .20f, navy),   ring(-6.4f, 2.28f, .15f, .13f, navy)};
  m.loft(body, 12, 18, true, .82f);
  m.st = S(0x0a0f16, M_CARPAINT, .06f);
  m.ball({1.45f, 1.52f, 0}, {1.12f, .66f, .82f}, 18, 10);
  for (float z : {-1.f, 1.f}) {
    m.quad({.75f, 1.35f, z * 1.012f}, {-.75f, 1.42f, z * 1.02f}, {-.75f, 1.98f, z * .86f}, {.75f, 1.95f, z * .84f});
    m.quad({.75f, 1.95f, z * .84f}, {-.75f, 1.98f, z * .86f}, {-.75f, 1.42f, z * 1.02f}, {.75f, 1.35f, z * 1.012f});
  }
  m.st = S(navy, M_CARPAINT, .3f);
  m.box({-.35f, 2.42f, 0}, {.85f, .24f, .36f});
  m.st = S(0x24272c, M_METAL, .4f, 0, .6f);
  m.cyl({0, 2.5f, 0}, {0, 3.02f, 0}, .10f, .08f, 10);
  m.ball({0, 3.02f, 0}, {.2f, .1f, .2f}, 10, 6);
  m.cyl({-1.0f, 2.45f, .28f}, {-1.6f, 2.5f, .34f}, .12f, .14f, 10);
  m.st = S(0x2a2d33, M_METAL, .45f, 0, .5f);
  for (float z : {-1.08f, 1.08f}) {
    m.tube({{-1.75f, .06f, z}, {1.55f, .06f, z}, {2.0f, .14f, z}, {2.25f, .34f, z}}, .045f, 8);
    for (float x : {-.95f, .85f}) m.cyl({x, .06f, z}, {x, .72f, z * .55f}, .04f, .05f, 8, false);
  }
  m.st = S(navy, M_CARPAINT, .3f);
  m.box({-6.25f, 2.9f, 0}, {.32f, .72f, .035f});
  m.box({-6.05f, 1.86f, 0}, {.22f, .34f, .03f});
  m.box({-5.2f, 2.2f, 0}, {.22f, .025f, 1.05f});
  m.st = S(0x1a1c20, M_METAL, .4f, 0, .5f);
  for (int i = 0; i < 6; i++) {
    float t = i * PI / 3;
    m.box({-6.3f + cosf(t) * .45f, 2.75f + sinf(t) * .45f, .2f}, {.06f + .38f * fabsf(cosf(t)), .06f + .38f * fabsf(sinf(t)), .01f});
  }
  m.st = S(0x15171b, M_METAL, .4f, 0, .5f);
  m.cyl({1.9f, .48f, 0}, {2.15f, .36f, 0}, .17f, .2f, 14);
  m.st = S(0xfff4d8, M_GLOW, .5f, 5);
  m.cyl({2.15f, .36f, 0}, {2.16f, .355f, 0}, .17f, .17f, 14);
  for (float z : {-1.f, 1.f}) {
    m.st = S(0xffffff, M_SIGN, .45f);
    vec3 a{-.35f - .8f * z, 1.02f, z * 1.03f}, b{-.35f + .8f * z, 1.02f, z * 1.03f}, up{0, .36f, -z * .012f};
    m.quadUV(a, b, b + up, a + up, LawSigns::side);
    vec3 c{-4.0f - .5f * z, 2.0f, z * .235f}, d{-4.0f + .5f * z, 2.0f, z * .235f};
    m.quadUV(c, d, d + vec3{0, .24f, 0}, c + vec3{0, .24f, 0}, LawSigns::tail);
  }
  MB r(&blades);
  r.st = S(0x17191d, M_METAL, .5f, 0, .4f);
  for (int i = 0; i < 4; i++) {
    r.X = mQuat(qaxis({0, 1, 0}, i * PI / 2));
    r.box({2.7f, 0, 0}, {2.35f, .018f, .13f});
    r.st = S(i & 1 ? 0xd8b020 : 0x17191d, M_METAL, .5f, 0, .4f);
    r.box({4.95f, 0, 0}, {.12f, .019f, .132f});
    r.st = S(0x17191d, M_METAL, .5f, 0, .4f);
  }
  MB s(&strip);
  s.st = S(0x202226, M_RUBBER, .8f);
  s.box({0, .012f, 0}, {.5f, .012f, .16f});
  s.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
  for (int i = 0; i < 16; i++)
    for (float z : {-.09f, .09f}) s.cyl({-.47f + i * .0627f, .02f, z}, {-.47f + i * .0627f, .085f, z}, .004f, .0005f, 5, false);
}
void Police::draw(MB &b, const Snap &s, const View &v) {
  static GpuMesh body, blades, spikes, side[2];
  if (!body.n) {
    Mesh o, r, k;
    chopperMesh(o, r, k);
    body.upload(o);
    blades.upload(r);
    spikes.upload(k);
    for (int van = 0; van < 2; van++) {  // lettering for the armoured trucks, in body axes and fine enough to buckle with the door it is on
      Mesh t;
      MB m(&t);
      m.st = S(0xffffff, M_SIGN, .45f);
      const VehSpec &sp = VEH[van ? VK_VAN : VK_SUV];
      const vec3 c{van ? -1.0f : -.15f, sp.cy + (van ? .22f : -.07f), sp.half.z + (van ? .05f : .02f)}, h{van ? 1.42f : .95f, van ? .345f : .23f, 0};
      const vec4 u = LawSigns::side;
      const int NX = 14, NY = 4;
      for (float z : {-1.f, 1.f})
        for (int i = 0; i < NX; i++)
          for (int j = 0; j < NY; j++) {
            const float a = (float)i / NX, b_ = (float)(i + 1) / NX, d = (float)j / NY, e = (float)(j + 1) / NY;
            auto P = [&](float s_, float t_) { return vec3{c.x + (s_ * 2 - 1) * h.x * z, c.y + (t_ * 2 - .87f) * h.y, c.z * z}; };
            m.quadUV(P(a, d), P(b_, d), P(b_, e), P(a, e), {lerp(u.x, u.z, a), lerp(u.y, u.w, d), lerp(u.x, u.z, b_), lerp(u.y, u.w, e)});
          }
      side[van].upload(t);
    }
  }
  const vec3 f = norm(v.at - v.eye);
  const float night = gEnv.night();
  int crowd = 0;
  for (int i = NPC_N; i < NPC_ALL; i++) crowd += s.npc[i].id >= 0 && len(s.npc[i].p - v.eye) < 22;
  const float coarse = 1 + .12f * std::max(0, crowd - 5);  // a dozen men around him need not all be drawn in full detail
  for (int i = NPC_N; i < NPC_ALL; i++) {
    const NpcS &n = s.npc[i];
    if (n.id < 0) continue;
    vec3 d = n.p + vec3{0, 1, 0} - v.eye;
    float L = len(d);
    if (L > 130 || (dot(d, f) < -3 && L > 14)) continue;
    const Look &k = faces[n.id & 63];
    Skel q = npcSkel(n, k, s);
    if (n.pose == PK_RAGDOLL || !R.behind(n.p)) {
      drawPerson(b, q, k, lodFor(L * coarse));
      fx.feet(q, L);
    }
    if (L < 60) player.drawItem(q, n.item, n.pose == PK_AIM ? yawDir(n.yaw) * cosf(n.a) + vec3{0, sinf(n.a), 0} : vec3{0, 0, 0});
  }
  for (auto &t : s.law.strip)
    if (t.half > 0 && len(t.p - v.eye) < 90)
      for (int i = 0, n = std::max(1, (int)(t.half * 2)); i < n; i++)
        R.inst(&spikes, mTrans(t.p + yawDir(t.yaw) * ((i + .5f) - n * .5f)) * mQuat(qaxis({0, 1, 0}, -t.yaw)));
  for (int i : s.law.armour)
    if (i >= 0 && s.veh_[i].kind >= 0 && s.veh_[i].burn < .5f) {  // the armoured trucks: lettering and a light bar bolted on
      const VehS &o = s.veh_[i];
      const VehSpec &sp = VEH[o.kind];
      float D = len(o.p - v.eye);
      if (D > 220) continue;
      mat4 X = mTrans(o.p) * mQuat(o.q);
      const bool van = o.kind == VK_VAN;
      const vec3 *dn = o.dent >= 0 ? gDents.d[o.dent].d : nullptr;
      R.inst(&side[van], X, {1, 1, 1, 0}, dn && D < 90 ? R.defRow(sp.half, sp.cy, dn) : -1);
      const float x = van ? .35f : .0f, top = sp.cy + sp.half.y - (van ? .07f : .05f);
      const vec3 sunk = dn ? latticeAt(sp, dn, {x, sp.cy + sp.half.y, 0}) : vec3{0, 0, 0};
      const float fl = fmodf(s.t * 2.3f + i * .37f, 1.f);
      const bool on = o.lights & VL_SIREN && fmodf(fl * 6, 1.f) < .55f;
      mat4 k = b.X;
      b.X = X * mTrans(sunk) *
            (dn ? mQuat(qbasis(norm(vec3{1, latticeAt(sp, dn, {x + .4f, sp.cy + sp.half.y, 0}).y - sunk.y, 0}),
                               norm(vec3{0, 1, latticeAt(sp, dn, {x, sp.cy + sp.half.y, -.5f}).y - latticeAt(sp, dn, {x, sp.cy + sp.half.y, .5f}).y})))
                : mat4());
      b.st = S(0x16181c, M_METAL, .5f, 0, .3f);
      b.box({x, top + .05f, 0}, {.13f, .045f, .62f});
      for (float z : {-1.f, 1.f}) {
        const bool lit = on && (fl < .5f) == (z < 0);
        b.st = S(z < 0 ? 0xff2418 : 0x2a60ff, lit ? M_GLOW : M_PLAIN, .3f, lit ? 6 : 0);
        b.box({x, top + .12f, z * .36f}, {.11f, .05f, .22f});
      }
      b.X = k;
      if (on && D < 90)
        R.light(o.p + qrot(o.q, vec3{x, top + .4f, fl < .5f ? -.4f : .4f}), (fl < .5f ? vec3{1, .08f, .06f} : vec3{.10f, .22f, 1}) * lerp(1.2f, 5.f, night),
                17);
    }
  if (s.law.heli) {
    const LawS &l = s.law;
    mat4 X = mTrans(l.p) * mQuat(l.q);
    R.inst(&body, X);
    R.inst(&blades, X * mTrans({0, 3.04f, 0}) * mQuat(qaxis({0, 1, 0}, l.rotor)));
    vec3 o = l.p + qrot(l.q, {2.1f, .4f, 0}), d = norm(l.beam - o);
    float day = 1 - night, bl = fmodf(s.t, 1.1f);
    R.light(o, vec3{1, .96f, .86f} * (night * 21 + day * 4), len(l.beam - o) * 1.5f + 12, d, .9925f);
    if (bl < .09f) R.light(l.p + vec3{0, -.2f, 0}, {5, .3f, .2f}, 14);
  }
}
