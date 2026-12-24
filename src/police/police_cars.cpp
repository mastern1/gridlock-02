// Police: patrol cars, road blocks, the dispatcher, the helicopter and spike strips.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <utility>
#include <vector>

#include "audio/synth.h"
#include "core/math.h"
#include "game/snap.h"
#include "life/life.h"
#include "map/map.h"
#include "map/roads.h"
#include "physics/bend.h"
#include "player/player.h"
#include "police/police.h"
#include "render/fx.h"
#include "skate/skater.h"
#include "traffic/traffic.h"
#include "ui/dash.h"
#include "vehicles/garage.h"
#include "vehicles/pilot.h"
#include "vehicles/vehicle.h"
#include "world/world.h"
#include "world/world_types.h"

// ---- cars ----
int Police::unit(int kind, vec3 p, float yaw, int crew, int task) {
  int i = 0;
  while (i < UNITS && u[i].on) i++;
  if (i == UNITS) return -1;
  if (kind == VK_VAN)
    while (((cars.gens + 1) * 2654435761u) >> 17 & 3) cars.gens++;  // a plain van without a plumber's name on it
  int c = cars.spawn(kind, p, yaw, task == Squad::BLOCK ? VM_PARKED : VM_SIM, kind == VK_POLICE ? vec3{-1, 0, 0} : vec3{.016f, .018f, .024f});
  if (c < 0) return -1;
  Vehicle &v = cars.v[c];
  v.driver = DR_COP;
  v.mission = true;
  v.engine = true;
  v.siren = task != Squad::PATROL;
  if (task != Squad::BLOCK) v.v = v.fwd() * 11;
  for (float &w : v.wv) w = 11 / v.s().wheelR;
  Squad n;
  n.on = true;
  n.car = c;
  n.gen = v.gen;
  n.crew = crew;
  n.task = task;
  n.fire = r.r(1, 3);
  n.weapon = kind == VK_POLICE ? WP_PISTOL : WP_SMG;
  u[i] = n;
  return i;
}
int Police::gang(int kind, vec3 p, float yaw, int crew, int weapon) {
  int i = unit(kind, p, yaw, crew, Squad::CHASE);
  if (i < 0) return -1;
  u[i].law = false;
  u[i].weapon = weapon;
  Vehicle &c = cars.v[u[i].car];
  c.driver = DR_GANG;
  c.siren = false;
  c.col = cars.paintFor(kind);
  return u[i].car;
}
void Police::enlist(int car, int crew) {
  for (auto &q : u)
    if (!q.on) {
      Squad n;
      n.on = true;
      n.law = false;
      n.boots = true;
      n.car = car;
      n.gen = cars.v[car].gen;
      n.crew = crew;
      n.weapon = WP_FISTS;
      n.fire = 9;
      q = n;
      cars.v[car].driver = DR_GANG;
      return;
    }
}
void Police::callOff() {
  for (auto &q : u)
    if (q.on && !q.law) {
      q.on = false;
      Vehicle &c = cars.v[q.car];
      if (c.on && c.gen == q.gen && c.driver == DR_GANG) {
        c.driver = DR_NONE;
        c.in = VehCtl();
        c.in.brk = 1;
      }
    }
  for (auto &n : a)
    if (n.on && n.role == AR_THUG) {
      n.job = Actor::FLEE;
      n.unit = -1;
    }
}
// Makes room in the pool of vehicles: the farthest one nobody would miss goes.
int Police::room() {
  int n = 0, b = -1;
  float bd = 60;
  for (auto &c : cars.v) {
    if (!c.on) {
      n++;
      continue;
    }
    if (c.mission || c.driver == DR_PLAYER || c.id == hero.veh || c.stolen) continue;
    float d = len(c.p - hero.p);
    if (d > bd && ::unseen(c.p, 60)) {
      bd = d;
      b = c.id;
    }
  }
  if (n < 4 && b >= 0) {
    cars.remove(b);
    n++;
  }
  return n;
}
// A place on the road between r0 and r1 metres from the player that he cannot see. side: 1 on the way he is going, -1 behind him and heading the same way, 0
// anywhere.
bool Police::spot(float r0, float r1, int side, vec3 &p, float &yaw) {
  const vec3 o = hero.heat > 0 && unseen > 1.2f ? hero.p + slower(last - hero.p, std::max(20.f, 100 - 14.f * hero.stars()))
                                                : hero.p;  // reinforcements are sent more or less to where he was seen, the fewer stars the more
  static std::vector<int> ln;
  gMap.around(o, r1, ln);
  if (ln.empty()) return false;
  vec3 f = norm(flat(hero.v) + vec3{1e-3f, 0, 0});
  for (int k = 0; k < 24; k++) {
    int l = ln[(size_t)r.i((int)ln.size())];
    const Lane &q = gMap.lane[l];
    if (q.link || q.len < 12) continue;
    vec3 d;
    p = gMap.at(l, r.r(4, q.len - 4), &d);
    vec3 e = p - o;
    float m = len(flat(e));
    if (m < r0 || m > r1 || fabsf(e.y) > 14 || (side > 0 && dot(e, f) < m * .35f) || (side < 0 && (dot(e, f) > m * -.8f || dot(d, f) < .5f)) ||
        cars.nearest(p, 6) >= 0 || !tileReady(p) || !::unseen(p, side < 0 ? 42 : 60))
      continue;
    if (side >= 0 && dot(d, e) > 0 && r.chance(.7f)) {
      const Road &w = gMap.road[q.road];
      if (!w.fwd.empty() && !w.back.empty()) continue;
    }
    yaw = atan2f(d.z, d.x);
    return true;
  }
  return false;
}
bool Police::adopt() {  // a cruiser on its rounds joins in
  for (auto &c : cars.v)
    if (c.on && c.kind == VK_POLICE && c.mode == VM_RAIL && !c.mission && len(c.p - (unseen < 1.2f ? hero.p : last)) < 130) {
      bool mine = false;
      for (auto &q : u) mine |= q.on && q.car == c.id;
      if (mine) continue;
      for (auto &q : u)
        if (!q.on) {
          Squad n;
          n.on = true;
          n.car = c.id;
          n.gen = c.gen;
          n.task = Squad::CHASE;
          n.fire = 2;
          q = n;
          c.mode = VM_SIM;
          c.driver = DR_COP;
          c.mission = true;
          c.siren = true;
          return true;
        }
    }
  return false;
}
void Police::getOut(int i) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  int left = 0;
  for (int k = 0; k < m.crew; k++) {
    vec3 q = c.s().door;
    if (k & 1) q.z = -q.z;
    if (k > 1) q.x = -c.s().half.x - .7f, q.z = k == 2 ? -.4f : .4f;
    q = c.at(q);
    int n = person(m.law ? c.kind == VK_POLICE ? AR_COP : AR_SWAT : AR_THUG, q, c.yaw() + (k & 1 ? PI / 2 : -PI / 2), m.weapon, i);
    if (n < 0) {
      left++;
      continue;
    }
    a[n].probe = 0;
    if (m.task == Squad::BLOCK) a[n].job = Actor::POST;
    if (!m.law) {
      dress(n, m.boots ? bootLook(r) : thugLook(r, i));
    }
    if (m.task == Squad::CROOK) a[n].hostile = false, a[n].job = Actor::FLEE, a[n].post = c.p, a[n].unit = -1;
    if (m.task == Squad::ANSWER) {
      a[n].hostile = false;
      a[n].job = Actor::BEAT;
      a[n].beat = r.r(16, 27);
      a[n].post = m.to + turned({1.6f, 0, 0}, r.r(-PI, PI));
    }
  }
  m.crew = left;
  m.still = 0;
  if (!left) {
    c.driver = DR_NONE;
    c.in = VehCtl();
    c.in.hand = true;
    c.door = .8f;
    noiseAt(SX_DOOR, c.p, .6f);
  }
}
void Police::drive(int i, float dt) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  if (!c.on || c.gen != m.gen || c.driver == DR_PLAYER) {
    m.on = false;
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    if (c.on && c.gen == m.gen) c.siren = false;
    return;
  }
  m.t += dt;
  const float d = len(c.p - hero.p), v = len(c.v), hv = len(hero.v);
  m.over = c.up().y < .35f ? m.over + dt : 0;
  int wheels = 0;
  for (int w = VP_WHEEL_FL; w <= VP_WHEEL_RR; w++) wheels += c.broken >> w & 1;
  const bool dead = c.wrecked || c.health < .10f || m.over > 2 || wheels > 1 || (wheels && c.s().cls != VC_CAR);
  if ((i + tick) % 30 == 0 &&
      (d > (m.task == Squad::BLOCK ? 420
            : hv > 10 && m.law     ? 145
                                   : 215) ||
       !tileReady(c.p) ||
       ((m.task == Squad::BLOCK ? m.t > 60 : m.crew == 0 || dead || m.task == Squad::LEAVE || (m.law && m.foe < 0 && !hero.stars())) && d > 70)) &&
      ::unseen(c.p, 60)) {
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    cars.remove(m.car);
    m.on = false;
    return;
  }
  if (dead) {
    if (m.crew > 0 && !c.wrecked) getOut(i);
    m.crew = c.wrecked ? 0 : m.crew;
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    if (c.driver == DR_COP || c.driver == DR_GANG) c.driver = DR_NONE;
    return;
  }
  if (m.crew <= 0) {
    c.in = VehCtl();
    c.in.hand = true;
    m.still = 0;
    return;
  }
  if (c.driver == DR_NONE) {
    const int out = insiders(i);
    if (out && m.still < 5 && d > 12) {
      m.still += dt;
      return;
    }
    c.driver = m.law ? DR_COP : DR_GANG;
    c.mode = VM_SIM;
    c.engine = true;
    c.door = 0;
    m.still = 0;
    m.pilot.reset();
    if (m.task == Squad::BLOCK) m.task = Squad::CHASE;
  }
  if (m.task == Squad::BLOCK) return;
  if (c.mode == VM_PARKED) c.mode = VM_SIM;
  const int st = m.law ? hero.stars() : 3;
  m.pilot.way = Pilot::GO;
  m.pilot.prey = -1;
  if (m.law && st == 0 && m.task == Squad::CHASE && m.foe < 0) {
    m.task = Squad::LEAVE;
    c.siren = false;
    m.t = 0;
  }
  if (m.task == Squad::PATROL || m.task == Squad::LEAVE) return cruise(i, v, st, dt);
  if (m.task == Squad::ANSWER) return toCaller(i, v, st, dt);
  if (m.task == Squad::CROOK) return onTheRun(i, v, dt);
  if (m.foe >= 0) return afterFoe(i, d, st, dt);
  afterPlayer(i, d, v, st, dt);
}

void Police::cruise(int i, float v, int st, float dt) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  if (st > 0 && m.law && (len(c.p - hero.p) < 60 || unseen < 1)) {
    m.task = Squad::CHASE;
    c.siren = true;
    m.pilot.reset();
    return;
  }
  if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 25) {
    m.toT = 40;
    vec3 e = turned({1, 0, 0}, r.r(-PI, PI)) * r.r(m.task == Squad::LEAVE ? 260 : 90, 320);
    static std::vector<int> ln;
    gMap.around(hero.p + e, 60, ln);
    if (!ln.empty()) {
      int l = ln[(size_t)r.i((int)ln.size())];
      m.to = gMap.at(l, gMap.lane[l].len * .5f);
    }
  }
  c.in = m.pilot.drive(c, m.to, {0, 0, 0}, 14, false, dt);
  if (c.kind == VK_POLICE && m.t > 2 && c.health > .8f && !insiders(i) && fmodf(m.t, 7) > 4.5f) {  // pulls into a lane and becomes one of many again
    c.in = VehCtl();
    c.in.brk = .6f;
    c.siren = c.mission = false;
    if (v < 1 && traffic.adopt(m.car)) {
      m.on = false;
      return;
    }
    c.mission = true;
  }
}

// somebody has rung up: there with the siren, out for a look round, and off again
void Police::toCaller(int i, float v, int st, float dt) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  if (st > 0) {
    m.task = Squad::CHASE;
    m.pilot.reset();
    return;
  }
  const float D = len(flat(c.p - m.to));
  m.still = v < 1 ? m.still + dt : 0;
  if (D < 15 || (D < 45 && m.still > 2) || m.still > 9 || m.t > 50) {
    c.in = VehCtl();
    c.in.brk = 1;
    c.siren = false;
    if (v < .7f) {
      if (D < 45) getOut(i);
      m.task = Squad::LEAVE;
      m.t = 0;
      m.pilot.reset();
    }
    return;
  }
  c.in = m.pilot.drive(c, m.to, {0, 0, 0}, std::min(21.f, 5 + D * .35f), true, dt);
}

void Police::onTheRun(int i, float v, float dt) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  m.still = v < 1.5f ? m.still + dt : 0;
  if (m.still > 4 || (m.t > 40 && m.still > .5f)) {
    getOut(i);
    m.on = false;
    c.mission = false;
    traffic.stray.push_back({m.car, m.gen, gTime});
    return;
  }
  if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 40) {
    m.toT = 60;
    vec3 e = norm(flat(m.to - c.p) + vec3{.01f, 0, 0}) * 420.f;
    static std::vector<int> ln;
    gMap.around(c.p + e, 90, ln);
    if (!ln.empty()) {
      int l = ln[(size_t)r.i((int)ln.size())];
      m.to = gMap.at(l, gMap.lane[l].len * .5f);
    }
  }
  c.in = m.pilot.drive(c, m.to, {0, 0, 0}, 25, true, dt);
}

void Police::afterFoe(int i, float d, int st, float dt) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  const Vehicle &f = cars.v[m.foe];
  if (!f.on || (m.law && st > 0)) {
    m.foe = -1;
    return;
  }
  if (f.driver != DR_GANG) {
    m.over = 0;
    if (d > 40 || (m.toT -= dt) < -5) {
      m.foe = -1;
      m.toT = 0;
      return;
    }
    c.in = VehCtl();
    c.in.brk = 1;
    return;
  }
  m.pilot.way = Pilot::BEHIND;
  m.pilot.prey = m.foe;
  c.in = m.pilot.drive(c, f.p, f.v, 27, true, dt);
}

// after the player
void Police::afterPlayer(int i, float d, float v, int st, float dt) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  const float hv = len(hero.v);
  const bool car = hero.riding() && hero.veh >= 0;
  vec3 goal = hero.p, gv = hero.v;
  float top = 26;
  static const float cap[] = {20, 21, 25, 29, 33, 42};
  top = clampf(hv * (st > 4 ? 1.12f : 1.f) + 3 + std::min(d, 110.f) * (st > 4 ? .18f : .07f), 16, cap[st]);
  if (!m.law) top = clampf(hv + 5, 18, 34);
  const bool hot = !m.law || unseen < 1.2f;
  const float vis = m.law ? 40.f + 4 * st : 200;
  if ((i + tick) % 26 == 0 && d < vis) {
    const bool odd = car && known != cars.v[hero.veh].gen + 1;
    if (m.law && (!odd || d < 16) && W.clear(c.p + vec3{0, 1.3f, 0}, hero.p + vec3{0, 1.1f, 0})) spotted();
  }
  if (!hot) {
    search(i, dt);
    goal = m.to;
    gv = {0, 0, 0};
    top = 17;
  } else
    m.toT = 0;
  const bool slow = !car || hv < 2.6f;
  if (hot && !slow)
    tactics(i, d, st, dt);
  else if (hot) {
    const float gap = car ? 7.5f : 9;
    top = std::min(top, 5 + sqrtf(2 * 5.f * std::max(0.f, d - gap)));
    m.still = v < 2.2f && (d < 24 || m.pilot.jams > 1) && d < 60 ? m.still + dt : 0;
    if (d < gap + v * .25f && W.clear(c.p + vec3{0, 1, 0}, hero.p + vec3{0, 1, 0})) {
      c.in = VehCtl();
      c.in.brk = 1;
      c.in.hand = v < 4;
      if (v < 1.6f) {
        getOut(i);
        return;
      }
      return;
    }
    if (m.still > 1.3f) {
      getOut(i);
      return;
    }
  } else if (len(flat(c.p - goal)) < 60 && v < 1.5f && m.pilot.jams > 2)
    m.toT = 0;
  c.in = m.pilot.drive(c, goal, gv, top, true, dt);
}

// searching: from one road inside the circle to the next
void Police::search(int i, float dt) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 14) {
    m.toT = 11;
    static std::vector<int> ln;
    gMap.around(last, gDash.searchR * .8f, ln);
    m.to = last;
    if (!ln.empty() && (m.rank > 0 || m.t > 6))
      for (int q = 0; q < 6; q++) {
        int l = ln[(size_t)r.i((int)ln.size())];
        if (gMap.lane[l].link) continue;
        m.to = gMap.at(l, gMap.lane[l].len * r.f());
        break;
      }
  }
}

// on wheels: the closest stays on him, the others come alongside or get in front
void Police::tactics(int i, float d, int st, float dt) {
  Squad &m = u[i];
  m.pilot.prey = hero.veh;
  m.pilot.side = i & 1 ? 1.f : -1.f;
  const float g = fmodf(m.t, 9);
  m.pilot.way = m.law && st <= 2        ? (m.rank == 0 && g > 6.5f ? Pilot::RAM
                                           : m.rank == 1           ? Pilot::BESIDE
                                                                   : Pilot::BEHIND)
                : m.rank == 0           ? (g > 3 ? Pilot::RAM : Pilot::BEHIND)
                : m.rank == 1           ? (g < 6 ? Pilot::BESIDE : Pilot::RAM)
                : m.rank == 2 && st > 4 ? Pilot::AHEAD
                : g < 4.5f              ? Pilot::RAM
                                        : Pilot::BEHIND;
  m.still = 0;
  fromWindow(i, d, st, dt);
}

// whoever sits beside the driver shoots from the window
void Police::fromWindow(int i, float d, int st, float dt) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  const bool car = hero.riding() && hero.veh >= 0;
  if (m.crew > 1 && m.weapon >= WP_PISTOL && st >= 3 && d < 24 && (m.fire -= dt) <= 0 && shooters < st - 1 && !hero.dead && hero.mode != PM_RAGDOLL) {
    shooters++;
    const bool tyre = st >= 4 && m.law;
    float s = c.local(hero.p).z > 0 ? 1.f : -1.f;
    vec3 o = c.at({.25f, c.s().cy + c.s().half.y * .55f, s * (c.s().half.z + .32f)}), to = mark(tyre);
    m.fire = m.weapon == WP_SMG ? r.r(.12f, .5f) : r.r(1.0f, 2.2f);
    if (r.chance(m.weapon == WP_SMG ? .22f : .12f)) m.fire += 1.8f;
    if (lineFree(o, to, -1)) {
      vec3 e = norm(to - o + r.dir() * .85f);
      fx.flash(o + e * .3f, e);
      noiseAt(m.weapon == WP_SMG ? SX_SMG : SX_SHOT, o, .7f, r.r(.9f, 1));
      gEvents.push(EV_SHOT, o, 1, m.car, m.law ? DR_COP : DR_GANG);
      float t = player.bullet(o, e, 60, m.weapon == WP_SMG ? .055f : .10f, m.law ? DR_COP : DR_GANG, -1);
      if (tyre && car)
        for (int w = 0; w < 4; w++)
          if (len(o + e * t - cars.v[hero.veh].at(wheelHub(cars.v[hero.veh].kind, w, .4f, nullptr))) < .5f && r.chance(.25f)) puncture(hero.veh, w);
    }
  }
}

// Cruisers across the road where he is heading, barriers in the gaps, a spike strip on the open lane.
// left: metres of road between him and the roadblock. It is built where he cannot see it: round a corner or far down the avenue. The radio tells him, so he can
// turn off, look for the gap or put his foot down.
void Police::barricade(float left) {
  if (room() < 3) return;
  float s;
  int w = streets.nearest(hero.p, s);
  if (w < 0) return;
  vec3 d, f = norm(flat(hero.v));
  streets.at(2 * w, s, &d);
  if (fabsf(dot(d, f)) < .8f) {
    blockT = .3f;
    return;
  }
  int leg = 2 * w + (dot(d, f) < 0);
  if (leg & 1) s = streets.way[w].len - s;
  for (int k = 0; k < 8; k++) {
    const Streets::Way &q = streets.way[leg >> 1];
    float to = s + left;
    if (to < q.len - q.hw - 9 && to > 16) {
      s = to;
      left = 0;
      break;
    }
    if (to < q.len && q.len > 45) {
      s = std::max(17.f, q.len - q.hw - 14);
      left = 0;
      break;
    }
    left = std::max(6.f, left - (q.len - s));
    vec3 e, u0;
    streets.at(leg, q.len, &e);
    int b = -1;
    float bd = .6f;
    for (int n : streets.out[streets.end(leg)]) {
      streets.at(n, 0, &u0);
      float x = dot(flat(e), flat(u0));
      if (x > bd) {
        bd = x;
        b = n;
      }
    }
    if (b < 0) return;
    leg = b;
    s = 0;
  }
  if (left > 0) return;
  vec3 p = streets.at(leg, s, &d);
  d = norm(flat(d));
  const Streets::Way &q = streets.way[leg >> 1];
  if (!tileReady(p) || !::unseen(p, 75) || len(p - hero.p) < 70 || q.hw < 4) return;
  vec3 rt{-d.z, 0, d.x};
  const bool split = q.split;
  const float lo = split ? 1.5f : -q.hw, W_ = q.hw - lo;
  for (float o = lo + 1; o < q.hw; o += 1.5f)
    if (!::unseen(p + rt * o, 75)) return;  // all of it out of his sight, not only the middle
  for (auto &c : cars.v)
    if (c.on && len(c.p - p) < 11 + W_ * .3f) {
      if (c.mission || c.driver == DR_PLAYER || !::unseen(c.p, 60)) return;
      cars.remove(c.id);
    }
  traffic.sweep(p, 11 + W_ * .3f);
  const float gap = W_ > 13 ? 4.6f : 3.4f, at = lo + (r.chance(.5f) ? .22f : .78f) * W_;
  std::vector<float> x;
  for (float o = at - gap * .5f - 2.5f; o > lo + .9f; o -= 5.5f) x.push_back(o);
  for (float o = at + gap * .5f + 2.5f; o < q.hw - .9f; o += 5.5f) x.push_back(o);
  if (x.empty()) x.push_back(at > lo + W_ * .5f ? lo + 2.2f : q.hw - 2.2f);
  int n = 0;
  for (float o : x) {
    if (n >= 4) break;
    int i = unit(hero.stars() >= 5 && n == 0 ? VK_VAN : VK_POLICE, p + rt * o + d * (n & 1 ? .8f : -.5f),
                 atan2f(rt.z, rt.x) + r.r(.10f, .26f) * (n & 1 ? 1 : -1) + (r.chance(.5f) ? PI : 0), n < 2 ? 2 : 1, Squad::BLOCK);
    if (i >= 0) {
      n++;
      getOut(i);
    }
  }
  if (!n) return;
  {
    const size_t w = (size_t)(leg >> 1);
    const int far = std::max(1, (int)(len(p - hero.p) / ST_P + .5f));
    static const char *N[] = {"", "one block", "two blocks", "three blocks", "four blocks", "five blocks"};
    gDash.talk("DISPATCH", fmt("Roadblock is up%s%s, %s ahead of him.", w < gMap.road.size() ? " on " : "", w < gMap.road.size() ? gMap.road[w].name : "",
                               N[std::min(far, 5)]));
  }
  for (auto &m : a)
    if (m.on && m.job == Actor::POST && m.t < DT && len(m.p - p) < 14) {
      m.p += d * 2.2f;
      m.p = outOfCars(m.p, .35f);
      m.yaw = atan2f(-d.z, -d.x);
    }
  for (float o = lo + .9f; o < q.hw; o += 2.7f) {
    bool car = false;
    for (float y : x) car |= fabsf(o - y) < 3.2f;
    if (car || fabsf(o - at) > gap * .5f + 1.4f) continue;
    vec3 b = p + rt * o - d * 4.4f;
    debris.add(PR_SAWHORSE, b, qaxis({0, 1, 0}, -atan2f(rt.z, rt.x)), {0, .47f, 0}, {1.3f, .47f, .16f}, 24, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}, -1);
  }
  for (float o : {lo + .5f, q.hw - .5f, at - 1.5f, at + 1.5f})
    debris.add(PR_CONE, p + rt * o - d * 9.f, quat(), {0, .33f, 0}, {.17f, .33f, .17f}, 3, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}, -1);
  int k = 0;
  for (int i = 1; i < STRIPS; i++)
    if (stripT[i] < stripT[k]) k = i;
  const bool all = hero.stars() > 3;
  strip[k].p = p + rt * (all ? at : at + gap * (r.chance(.5f) ? .3f : -.3f)) - d * 7.f;
  strip[k].yaw = atan2f(rt.z, rt.x);
  strip[k].half = all ? gap * .5f + .9f : gap * .3f;  // at three stars a steady hand can pass beside it
  stripT[k] = 40;
  blockT = hero.stars() >= 5 ? 19 : hero.stars() == 4 ? 34 : 42;
}
// Somebody else is having a bad day: a getaway car with a cruiser behind it goes past.
void Police::crooks() {
  vec3 p;
  float yaw;
  if (room() < 6 || !spot(80, 135, 0, p, yaw)) return;
  vec3 f = yawDir(yaw), b = p - f * 17.f;
  if (cars.nearest(b, 5) >= 0 || !tileReady(b) || !::unseen(b, 60)) return;
  static const int K[] = {VK_MUSCLE, VK_SEDAN, VK_SPORT, VK_VAN};
  int i = unit(K[r.i(4)], p, yaw, 2, Squad::CROOK);
  if (i < 0) return;
  Squad &m = u[i];
  m.law = false;
  Vehicle &c = cars.v[m.car];
  c.siren = false;
  c.driver = DR_GANG;
  c.col = cars.paintFor(c.kind);
  c.v = f * 17.f;
  m.to = hero.p + norm(flat(hero.p - p)) * 260.f;
  m.toT = 40;
  int k = unit(VK_POLICE, b, yaw, 2, Squad::CHASE);
  if (k >= 0) {
    u[k].foe = m.car;
    cars.v[u[k].car].v = f * 17.f;
  }
}
// Somebody has rung up about something that happened at p: a car comes to have a look, the one on patrol nearby or a new one.
void Police::answer(vec3 p) {
  for (auto &q : u)
    if (q.on && q.task == Squad::ANSWER) return;
  answerT = 40;
  int n = -1;
  for (int i = 0; i < UNITS; i++) n = u[i].on && u[i].law && u[i].task == Squad::PATROL ? i : n;
  vec3 q;
  float yaw;
  if (n < 0 && adopt())
    for (int i = 0; i < UNITS; i++)
      if (u[i].on && u[i].task == Squad::CHASE && u[i].foe < 0) n = i;
  if (n < 0 && room() > 3 && spot(80, 150, 0, q, yaw)) n = unit(VK_POLICE, q, yaw, 2, Squad::ANSWER);
  if (n < 0) {
    answerT = 3;
    life.calls.push_back({p, gTime - 5});
    return;
  }
  Squad &m = u[n];
  m.task = Squad::ANSWER;
  m.to = p;
  m.t = m.still = 0;
  m.pilot.reset();
  cars.v[m.car].siren = true;
  float s;
  if (int l = gMap.nearest(p, &s, {0, 0, 0}, false, 40); l >= 0) m.to = gMap.at(l, s);
  gDash.talk("DISPATCH", r.chance(.5f) ? "We have a caller. Nearest car, please respond." : "Caller reports a disturbance. One unit, check it out.");
}
void Police::dispatch(float dt) {
  const int st = hero.stars();
  spawnT -= dt;
  heliT -= dt;
  if ((beatT -= dt) <= 0) {
    beatT = 1.2f;
    int n = 0;
    for (auto &q : a) n += q.on && !q.out && q.role != AR_THUG && q.unit < 0 && len(q.p - hero.p) < 110;
    if (n < (st < 2 ? 2 : 0) && !hero.busted) {
      vec3 c = hero.p + turned({1, 0, 0}, r.r(-PI, PI)) * r.r(45, 85);
      if (const Block *b = gMap.blockAt(c.x, c.z)) {
        vec3 q{r.chance(.5f) ? b->x0 + 2.4f : b->x1 - 2.4f, CURB, clampf(c.z, b->z0 + 4, b->z1 - 4)};
        if (r.chance(.6f)) q = {clampf(c.x, b->x0 + 4, b->x1 - 4), CURB, r.chance(.5f) ? b->z0 + 2.4f : b->z1 - 2.4f};
        vec3 nn, w = q;
        if (len(q - hero.p) > 28 && tileReady(q) && ::unseen(q, 28) && !W.collide(w, .4f, .4f, 1.6f, nn)) {
          int k = person(AR_COP, q, r.r(-PI, PI), WP_PISTOL);
          if (k >= 0) a[k].job = Actor::BEAT;
        }
      }
    }
  }
  if ((crookT -= dt) <= 0) {
    crookT = r.r(260, 480);
    if (st == 0 && !hero.busted) {
      crooks();
      bool ok = false;
      for (auto &q : u) ok |= q.on && q.task == Squad::CROOK;
      if (!ok) crookT = 12;
    }
  }
  if ((answerT -= dt) <= 0 && !life.calls.empty()) {
    const Life::Call q = life.calls.back();
    life.calls.clear();
    if (st == 0 && !hero.busted && gTime - q.t < 30)
      answer(q.p);
    else if (st > 0 && unseen > 1.2f && len(q.p - hero.p) < 40)
      last = q.p, evade = std::max(0.f, evade - .25f);
  }  // while he is being looked for a call tells them where he was
  if (hero.busted || hero.dead) return;
  if ((rankT -= dt) <= 0) {
    rankT = .3f;
    std::vector<std::pair<float, int>> q;
    for (int i = 0; i < UNITS; i++)
      if (u[i].on && u[i].law && u[i].task == Squad::CHASE && u[i].crew > 0 && u[i].foe < 0) q.push_back({len(cars.v[u[i].car].p - hero.p), i});
    std::sort(q.begin(), q.end());
    for (size_t i = 0; i < q.size(); i++) u[q[i].second].rank = (int)i;
  }
  if (st == 0) return;
  blockT -= dt * (unseen < 1.5f);
  static const int cars_[] = {0, 1, 2, 3, 4, 7}, suvs[] = {0, 0, 0, 0, 1, 2}, vans[] = {0, 0, 0, 0, 0, 2};
  int n = unseen > 5 ? std::max(0, cars_[st] - 3) : 0, big = 0, van = 0;
  for (auto &q : u)
    if (q.on && q.law && q.task == Squad::CHASE) {
      n += q.crew > 0 || insiders((int)(&q - u)) > 0;
      big += cars.v[q.car].kind == VK_SUV;
      van += cars.v[q.car].kind == VK_VAN;
    }
  if (spawnT <= 0) {
    spawnT = .5f;
    if (n < cars_[st]) {
      vec3 p;
      float yaw;
      if (adopt())
        spawnT = 1.5f;
      else if (room() > 1) {
        const float hv = hero.riding() ? len(hero.v) : 0;
        const int side = hv < 8 || unseen > 1.2f ? 0 : quick > 0 && r.chance(.5f) ? -1 : 1;
        if (!spot(side < 0 ? 44 : 75, side < 0 ? 95 : 145, side, p, yaw)) return;
        int k = van < vans[st] ? VK_VAN : big < suvs[st] ? VK_SUV : VK_POLICE;
        int i = unit(k, p, yaw, k == VK_VAN ? 4 : 2, Squad::CHASE);
        if (i >= 0 && side < 0) {
          Vehicle &c = cars.v[u[i].car];
          c.v = c.fwd() * std::min(hv + 3, 32.f);
          for (float &w : c.wv) w = len(c.v) / c.s().wheelR;
        }
        quick--;
        spawnT = (quick > 0 ? 1.f : st > 4 ? 3.f : (float)(12 - st)) * r.r(.7f, 1.5f);
      }
    }
  }
  if (st >= 3 && blockT <= 0 && hero.riding() && len(hero.v) > 9) {
    blockT = .8f;
    for (float left : {std::min(170.f, 95 + len(hero.v) * 2.2f), 268.f, 330.f})
      if (blockT < 1) barricade(left);
  }
  if (st >= 4 && !heli.on && heliT <= 0) {
    heli = Chopper();
    heli.on = true;
    vec3 e = turned({1, 0, 0}, r.r(-PI, PI)) * 190.f;
    heli.p = hero.p + e;
    float s;
    int w = streets.nearest(heli.p, s);
    if (w >= 0) heli.p = streets.at(2 * w, s);
    heli.p.y = hero.p.y + 60;
    heli.beam = heli.via = hero.p;
    gDash.talk("AIR 4", "Air Four on station. We have eyes on him.");
  }
}

// ---- the helicopter ----
// It keeps above the streets, because the houses are taller than it dares to climb, and hangs back about twenty metres with its light on him.
void Police::fly(float dt) {
  Chopper &c = heli;
  c.t += dt;
  c.rotor = fmodf(c.rotor + dt * 31, TAU);
  const float D = len(c.p - hero.p);
  if (c.down) {
    c.v.y -= 7 * dt;
    c.v = damp(c.v, vec3{0, c.v.y, 0}, .5f, dt);
    c.yaw += 5.5f * dt;
    c.p += c.v * dt;
    c.q = qmul(qaxis({0, 1, 0}, -c.yaw), qmul(qaxis({0, 0, 1}, -.35f), qaxis({1, 0, 0}, .3f)));
    if (fmodf(c.t, .05f) < dt) fx.smoke(c.p + vec3{0, 1.6f, 0}, {0, 2, 0}, 1.4f, .9f, 2.2f);
    if (c.p.y < W.ground(c.p.x, c.p.z, c.p.y + 1).y + .8f || W.ray(c.p + vec3{0, 1, 0}, norm(c.v), 2.5f) < 2.5f) {
      fx.explode(c.p, 1.7f);
      noiseAt(SX_BOOM, c.p, 1.1f);
      gEvents.push(EV_EXPLODE, c.p, 1, -1, 0);
      c.on = false;
      heliT = 70;
    }
    return;
  }
  if (c.hp <= 0) {
    c.down = true;
    c.t = 0;
    fx.explode(c.p + vec3{0, 1.5f, 0}, .6f);
    gDash.talk("AIR 4", "We're hit! Going down, going down!");
    gDash.say("HELICOPTER DOWN", "The city would like a word about the bill.", 0xffb52e, 3);
    return;
  }
  const bool dry = hero.stars() == 4 && c.t > 40, away = hero.stars() < 4 || hero.dead || hero.busted || dry;
  if (dry && c.t - dt <= 40) gDash.talk("AIR 4", "Air Four, low on fuel. Heading back to the pad.");
  if (away && c.t > 3 && (c.p.y > hero.p.y + 150 || (D > 160 && !W.clear(hero.p + vec3{0, 2, 0}, c.p)))) {
    c.on = false;
    heliT = dry ? 70 : 8;
    return;
  }
  const vec3 who = unseen < 1.2f ? hero.p : last;
  if ((c.think -= dt) <= 0) {
    c.think = .4f;
    float s = 0;
    int w = streets.nearest(who, s);
    vec3 d{1, 0, 0}, t = w >= 0 ? streets.at(2 * w, s, &d) : who;
    const bool open = w < 0 || len(flat(t - who)) > 45 || inRiver(who.x) || (w < (int)gMap.road.size() && gMap.road[w].kind == RK_BRIDGE);
    vec3 back = norm(flat(c.p - who) + vec3{.01f, 0, 0});
    if (open)
      c.via = who + back * 24.f + vec3{-d.z, 0, d.x} * 20.f;
    else {
      if (dot(d, back) < 0) d = -d;
      float go = std::min(22.f, streets.way[w].len * .4f);
      t = t + d * go;
      static std::vector<int> leg;
      float s0, s1;
      vec3 at{c.p.x, who.y, c.p.z};
      c.via = t;
      if (len(flat(at - t)) > 40 && streets.find(at, len(c.v) > 2 ? norm(flat(c.v)) : t - at, t, leg, s0, s1)) {
        float ahead = 16 + len(c.v) * .8f, q = s0;
        for (int l : leg) {
          float L = l == leg.back() ? s1 : streets.way[l >> 1].len;
          if (q + ahead < L || l == leg.back()) {
            c.via = streets.at(l, std::min(q + ahead, L));
            break;
          }
          ahead -= L - q;
          q = 0;
        }
      }
    }
    if (!away && D < 130 && len(c.beam - hero.p) < 11 && W.clear(c.p, hero.p + vec3{0, 1.3f, 0})) spotted();
  }
  vec3 to = c.via;
  to.y = away ? c.p.y + 30 : std::max(who.y, to.y) + 27 + 2 * sinf(c.t * .5f);
  vec3 v0 = c.v;
  c.v = damp(c.v, slower((to - c.p) * .95f, 47), 1.7f, dt);
  c.v.y = clampf(c.v.y, -9, 9);
  c.p += c.v * dt;
  vec3 e = flat(who - c.p), ac = (c.v - v0) / dt;
  c.yaw = lerpAng(c.yaw, len(c.v) > 16 ? atan2f(c.v.z, c.v.x) : atan2f(e.z, e.x), 1 - expf(-1.8f * dt));
  vec3 f = yawDir(c.yaw), rt{-f.z, 0, f.x};
  static float pt = 0, rl = 0;
  pt = damp(pt, clampf(dot(c.v, f) * .008f + dot(ac, f) * .025f, -.35f, .4f), 4, dt);
  rl = damp(rl, clampf(dot(c.v, rt) * .010f + dot(ac, rt) * .03f, -.35f, .35f), 4, dt);
  c.q = qmul(qaxis({0, 1, 0}, -c.yaw), qmul(qaxis({0, 0, 1}, -pt), qaxis({1, 0, 0}, rl)));
  vec3 aim = unseen < 1.2f ? hero.p + hero.v * .25f : last + vec3{cosf(c.t * .9f), 0, sinf(c.t * 1.3f)} * std::min(30.f, gDash.searchR * .4f);
  aim.y = hero.p.y;
  vec3 m = aim - c.beam;
  c.beam += slower(m * (3.5f * dt), (hero.stars() > 4 ? 26 : 21) * dt);
  if (hero.stars() >= 5 && D < 75 && unseen < 1 && !hero.dead && !hero.busted && hero.mode != PM_RAGDOLL && (c.fire -= dt) <= 0) {
    c.fire = fmodf(c.t, 6) < 1.6f ? .16f : 1.1f;
    vec3 o = c.p + rt * (dot(e, rt) > 0 ? 1.3f : -1.3f) + vec3{0, 1, 0}, to2 = mark(r.chance(.3f)) + r.dir() * r.r(.3f, 1.9f);
    if (W.clear(o, to2)) {
      vec3 k = norm(to2 - o);
      fx.flash(o + k * .4f, k);
      noiseAt(SX_SHOT, c.p, 1, .8f);
      player.bullet(o, k, 100, .2f, DR_COP, -1);
    }
  }
}

// ---- tyres ----
void Police::puncture(int car, int w) {
  Vehicle &c = cars.v[car];
  if (holesGen[car] != c.gen) {
    holesGen[car] = c.gen;
    holes[car] = 0;
  }
  if (holes[car] >> w & 1) return;
  holes[car] |= 1 << w;
  c.health = std::min(c.health, .97f);
  vec3 p = c.at(wheelHub(c.kind, w, .4f, nullptr));
  noiseAt(SX_BLOWOUT, p, .8f, r.r(.92f, 1.08f));
  fx.burst(p, {0, 1, 0}, 8, 2, {.3f, .3f, .3f}, .5f, .09f, Fx::VAPOUR, .2f, .7f);
  if (car == hero.veh) {
    player.shake = std::max(player.shake, .2f);
    gDash.hint("You have a flat tire");
  }
}
void Police::tyres(float dt) {
  for (int i = 0; i < STRIPS; i++)
    if (strip[i].half > 0) {
      LawS::Strip &s = strip[i];
      if ((stripT[i] -= dt) < 0 && ::unseen(s.p, 40)) {
        s.half = 0;
        continue;
      }
      vec3 u = yawDir(s.yaw), n{-u.z, 0, u.x};
      for (auto &c : cars.v)
        if (c.on && c.mode == VM_SIM && c.driver != DR_COP && fabsf(c.p.x - s.p.x) < 9 && fabsf(c.p.z - s.p.z) < 9 && fabsf(c.p.y - s.p.y) < 1.5f)
          for (int w = 0; w < 4; w++) {
            vec3 d = c.at(wheelHub(c.kind, w, .4f, nullptr)) - s.p;
            if (fabsf(dot(d, u)) < s.half && fabsf(dot(d, n)) < .25f + len(c.v) * dt) puncture(c.id, w);
          }
    }
  for (auto &c : cars.v)
    if (c.on && holes[c.id]) {
      if (holesGen[c.id] != c.gen || c.health > .999f) {
        holes[c.id] = 0;
        continue;
      }
      if (c.mode != VM_SIM) continue;
      int n = 0;
      float pull = 0;
      for (int w = 0; w < 4; w++)
        if (holes[c.id] >> w & 1) {
          n++;
          pull += w & 1 ? 1.f : -1.f;
        }
      const float v = len(c.v);
      if (v < .5f) continue;
      c.in.steer = clampf(c.in.steer + pull * .07f + .05f * n * sinf(gTime * 11 + c.id), -1, 1);
      if (v > 28 - 3.f * n) {
        c.in.thr = std::min(c.in.thr, 0.f);
        c.v -= c.v * (dt * 1.1f * n / v);
      } else
        c.in.thr *= 1 - .08f * n;
      if (v > 4 && fmodf(gTime + c.id * .01f, .07f) < dt)
        for (int w = 0; w < 4; w++)
          if (holes[c.id] >> w & 1) {
            vec3 p = c.at(wheelHub(c.kind, w, .4f, nullptr));
            p.y = c.p.y + .05f;
            fx.sparks(p, c.v * -.25f + vec3{0, 1, 0}, 2);
          }
      if (fmodf(gTime + c.id * .03f, .33f) < dt) noiseAt(SX_SCRAPE_CAR, c.p, .25f, .7f);
    }
}
