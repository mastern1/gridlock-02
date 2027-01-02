// Measures falling bodies: every fall from 24 angles, one line each. Part of tests/look.py:
// BUILD/look --no-draw --out DIR falls (numbers), fallpics (pictures). To compare with an older version, copy this file and look.py into its tests folder.
// "slides" and "still" are the way and the time until the body lies; "bones" is how far the 33 bones are off their length (average of the worst bone);
// "neck" the shortest chest-to-head distance, 1 = as standing; "limps" how many knocks were above 5 m/s (a passer-by limps afterwards); "torn" in how
// many falls a bone was twice as long for a moment; "turn" how much of the turning is left after half a second (weighed as in the game / all joints alike).
#pragma once

namespace falls {
static const float LIGHT[J_SOL] = {.35f, .35f, .5f, .5f, 1, .6f, 1, 1.5f, .6f, 1, 1.5f, .5f, .7f, 1, .5f, .7f, 1, 1.5f, 1.5f};
struct Sum {
  int n = 0, k = 0, limps = 0, torn = 0, last = -1;
  float dist = 0, time = 0, off = 0, worst = 0, neck = 9, slam = 0, turn = 0, turn1 = 0, hp = 0, v0 = 0;
  void body(const vec3 *p, const float *L) {
    const int(*C)[2] = Ragdoll::bones();
    float m = 0;
    for (int i = 0; i < 33; i++) m = std::max(m, fabsf(len(p[C[i][0]] - p[C[i][1]]) / L[i] - 1));
    if (m > 1 && last != n) torn++, last = n;
    off += m, worst = std::max(worst, m), k++;
    neck = std::min(neck, len(p[J_HEAD] - p[J_CHEST]) / (L[1] + L[2]));
  }
  void line(const char *name) const {
    const float N = (float)n;
    printf("FALL %-15s start %5.2f m/s  slides %5.2f m  still %4.2f s  ", name, v0 / N, dist / N, time / N);
    printf("bones %4.2f%% worst %3.0f%%  neck %.2f  ", off / k * 100, worst * 100, neck);
    printf("slam %4.1f limps %3.0f%%  turn %3.0f / %3.0f%%  hurt %.3f  torn %d\n", slam / N, limps / N * 100, turn / N * 100, turn1 / N * 100, hp / N, torn);
  }
};
// How a body is bent, against what people can do. Legs: wring is the turn between the thigh as it hangs from the pelvis and the plane in which the knee bends (the
// skin of the thigh has to take it up: past 90 degrees it collapses), knee and hip the bend (0 = straight), back how far a thigh points behind the trunk,
// out to the side; waist the bend and twist of the trunk.
struct Shape {
  double n = 0, wrung = 0, wring = 0, knee = 0, back = 0, belly = 0, twist = 0, cross_ = 0;
  float worst = 0, tight = 0, far_ = 0, turned = 0;
  static float ang(vec3 a, vec3 b) { return acosf(clampf(dot(norm(a), norm(b)), -1, 1)) * 57.2958f; }
  void see(const vec3 *j) {
    const vec3 hr = norm(j[J_HIPR] - j[J_HIPL]), up = norm(projPlane(j[J_CHEST] - (j[J_HIPL] + j[J_HIPR]) * .5f, hr)), fw = cross(up, hr);
    for (int q = 0; q < 2; q++) {
      const vec3 a = j[q ? J_HIPR : J_HIPL], k = j[q ? J_KNR : J_KNL], c = j[q ? J_ANR : J_ANL], u = norm(k - a), f = norm(c - k), m = cross(u, f);
      n++;
      if (len(m) > .25f) {
        // the shortest turn that takes "down" to the thigh, applied to the axis of the knee
        const vec3 d = up * -1.f, x = cross(d, u);
        const float g = dot(d, u);
        vec3 h = hr * -1.f;
        h = g < -.999f ? h : h + cross(x, h) + cross(x, cross(x, h)) * (1 / (1 + g));
        const float w = ang(h, m);
        wring += w, wrung += w > 75, worst = std::max(worst, w);
      }
      const float kn = ang(u, f), bk = asinf(clampf(-dot(u, fw), -1, 1)) * 57.2958f;
      knee += kn > 140, tight = std::max(tight, kn);
      back += bk > 25 && dot(u, up) < 0, far_ = std::max(far_, dot(u, up) < 0 ? bk : 0.f);
      const vec3 ch = j[J_CHEST], t = (a + k) * .5f;
      belly += std::min(len(k - ch), len(t - ch)) < .27f;
    }
    const float tw = ang(projPlane(hr, up), projPlane(j[J_SHR] - j[J_SHL], up));
    twist += tw > 45, turned = std::max(turned, tw);
    const vec3 a = j[J_KNL] - j[J_HIPL], b = j[J_KNR] - j[J_HIPR];
    cross_ += dot(j[J_KNR] - j[J_KNL], hr) < -.10f && len(a - b) > .1f;
  }
  void line(const char *name) const {
    printf("SHAPE %-15s thigh wrung %5.2f%% of the time (mean %2.0f, worst %3.0f deg)  knee past 140: %5.2f%% (%3.0f)  thigh behind 25: %5.2f%% (%2.0f)  knee in the belly %5.2f%%  trunk twisted past 45: %5.2f%% (%3.0f)  legs crossed %5.2f%%\n",
           name, wrung / n * 100, wring / n, worst, knee / n * 100, tight, back / n * 100, far_, belly / n * 100, twist / n * 200, turned, cross_ / n * 200);
  }
};
static Shape shape;  // of everything that falls until it is printed
static vec3 middle(const Ragdoll &r) {
  vec3 c;
  for (int i = 0; i < J_SOL; i++) c += r.p[i] / (float)J_SOL;
  return c;
}
static float turning(const Ragdoll &r, bool light) {  // size of the angular momentum
  vec3 c, v, L;
  float M = 0;
  auto m = [&](int i) { return light ? 1 / LIGHT[i] : 1.f; };
  for (int i = 0; i < J_SOL; i++) c += r.p[i] * m(i), v += (r.p[i] - r.q[i]) * m(i), M += m(i);
  for (int i = 0; i < J_SOL; i++) L += cross(r.p[i] - c / M, (r.p[i] - r.q[i]) - v / M) * m(i);
  return len(L);
}
static Sum fall(int N, vec3 v, vec3 spin, vec3 dv, int joint, float lift, float at_ = 0) {
  Sum s;
  for (int a = 0; a < N; a++) {
    Look l;
    vec3 at{300, 0, -226};
    at.y = W.ground(300, -226, 3).y + lift;
    const Skel sk = walkSkel(at, a * TAU / N, a * .7f, 1.2f, 0, 0, false, l, a);
    Ragdoll r;
    r.start(sk, v, spin);
    if (joint >= 0 || at_ > 0) r.hit(joint >= 0 ? r.p[joint] : at + vec3{0, at_, 0}, dv);
    const vec3 c0 = middle(r);
    vec3 v0;
    for (int i = 0; i < J_SOL; i++) v0 += (r.p[i] - r.q[i]) * (120.f / J_SOL);
    s.v0 += len(v0);
    const float t0 = turning(r, true), t1 = turning(r, false);
    int i = 0;
    for (; i < 1200 && !r.settled(); i++) {
      r.step(1 / 120.f);
      shape.see(r.p);
      s.body(r.p, r.L);
      if (i == 59) s.turn += turning(r, true) / std::max(t0, 1e-3f), s.turn1 += turning(r, false) / std::max(t1, 1e-3f);
    }
    s.n++, s.time += i / 120.f, s.slam += r.slam, s.limps += r.slam > 5;
    s.dist += len(flat(middle(r) - c0));
  }
  return s;
}
static void bare() {
  for (auto &c : cars.v)
    if (c.on && c.id != hero.veh) cars.remove(c.id);
  for (auto &q : life.npc) q.on = false;
}
// The player himself in the running game: off the board (left to himself, or getting up early with the board key) and off a motorcycle
// that is knocked away under him at this speed.
static void own(Stage &s, Sum &m, int what, float speed, float off = 0) {
  for (int a = 0; a < 24; a++) {
    const float yaw = a * TAU / 24 + off;
    const vec3 at{470, 0, 0}, go = yawDir(yaw);
    hero.hp = 1;
    if (what < 2) {
      s.board(at, yaw, 13), bare(), s.run(.3f, 0);
      sk8.vel = go * speed, sk8.yaw = yaw;
      s.step(false);
      sk8.bail("test");
    } else {
      s.drive(VK_SPORTBIKE, at, 13), bare(), s.run(.3f, 0);
      Vehicle &c = cars.v[hero.veh];
      c.q = qaxis({0, 1, 0}, -yaw), c.v = go * speed;
      s.step(false);
      if (hero.mode != PM_RAGDOLL) printf("FALL he is still on the motorcycle\n"), bad++;
    }
    const vec3 c0 = hero.p;
    float L[33], slam = 0, t = 0;
    for (int i = 0; i < 33; i++) L[i] = len(sk8.sk.j[Ragdoll::bones()[i][0]] - sk8.sk.j[Ragdoll::bones()[i][1]]);
    vec3 end = c0;
    for (int i = 0; i < 60 * 9; i++) {
      if (what == 1 && i == 20) s.hold(K_BOARD, true);
      if (what == 1 && i == 22) s.hold(K_BOARD, false);
      bare();
      s.step(false);
      if (hero.mode == PM_RAGDOLL && player.rag.upT < 0)
        m.body(player.rag.p, player.rag.L), shape.see(player.rag.p), slam = std::max(slam, player.rag.slam), end = player.rag.p[0];
      else if (hero.mode == PM_BOARD && sk8.st == SK_BAIL)
        m.body(sk8.rag.p, L), shape.see(sk8.rag.p), end = sk8.rag.p[0];
      else
        break;
      t += 1 / 60.f;
    }
    m.n++, m.time += t, m.dist += len(flat(end - c0)), m.slam += slam, m.limps += slam > 5, m.hp += 1 - hero.hp, m.v0 += speed;
  }
}
// What the falls do to the game: damage of the player when a car throws him (without that of the blow itself), the way of a passer-by whom a real cab hits and
// goes on pushing, and how far a body that lies still creeps in ten seconds.
static void hurt(Stage &s, float v, int N) {
  double sum = 0, sq = 0;
  int any = 0;
  for (int a = 0; a < N; a++) {
    const vec3 f = yawDir(a * TAU / N);
    s.play({300, 0, -226}, a * 2.4f, 13), bare(), s.run(.1f, 0);
    hero.hp = 1;
    player.thrown(f * (v * 1.3f) + vec3{0, 1.2f + v * .16f, 0}, cross(f, vec3{0, 1, 0}) * -(.8f + v * .22f));
    for (int i = 0; i < 480 && hero.mode == PM_RAGDOLL && player.rag.upT < 0; i++) bare(), s.step(false);
    const double d = 1 - hero.hp;
    sum += d, sq += d * d, any += d > 0;
  }
  printf("HURT thrown by a car at %2.0f m/s: %.4f +- %.4f, hurt at all %3.0f%%\n", v, sum / N, sqrt((sq / N - sum * sum / N / N) / N), any * 100. / N);
  hero.hp = 1;
}
static void cab(Stage &s, float v, int N) {
  std::vector<float> way;
  double sum = 0, sq = 0;
  int limp = 0, up = 0;
  for (int a = 0; a < N; a++) {
    s.drive(VK_CAB, {300, 0, -226}, 13), bare(), s.run(.1f, 0);
    const vec3 f = cars.v[hero.veh].fwd(), side = cross(f, vec3{0, 1, 0});
    const float j1 = fmodf(a * .618034f, 1.f), j2 = fmodf(a * .754878f, 1.f);  // no two cases alike, or the spread is a lie
    const vec3 at = hero.p + f * (3.5f + j2) + side * ((j1 - .5f) * 1.5f);
    Look l;
    const int i = life.stepOut({at.x, W.ground(at.x, at.z, hero.p.y + 1).y, at.z}, a * 2.4f, l, 0);
    if (i < 0) continue;
    auto &n = life.npc[i];
    cars.v[hero.veh].v = f * (v * (.95f + .1f * fmodf(a * .569840f, 1.f)));
    int down = 0;
    vec3 c = at;
    for (int k = 0; k < 480; k++) {
      if (!down) n.p = {at.x, n.p.y, at.z};
      for (auto &q : cars.v)
        if (q.on && q.id != hero.veh) cars.remove(q.id);
      s.step(false);
      if (!n.on) break;
      if (n.rag >= 0) down = 1, c = life.rag[n.rag].p[0];
      if (down && (n.rag < 0 || life.rag[n.rag].settled())) break;
    }
    if (!down) continue;
    for (int k = 0; k < 150 && n.on && n.rag >= 0 && n.hp > 0; k++) s.step(false);
    if (n.on && n.rag < 0) up++, limp += n.limp > 0;
    const float d = len(flat(c - at));
    way.push_back(d), sum += d, sq += d * d;
  }
  std::sort(way.begin(), way.end());
  const double m = way.empty() ? 0 : sum / way.size();
  printf("CAB at %2.0f m/s: %zu hit, way %.2f +- %.2f m, half of them below %.2f; %d got up, %d of them limping\n", v, way.size(), m,
         sqrt((sq / way.size() - m * m) / way.size()), way[way.size() / 2], up, limp);
}
static void creep() {
  const vec3 P[] = {{300, 0, -226}, {470, 0, 0}, {140, 0, -40}};
  for (vec3 at : P) {
    W.stream(at, {0, 0, 0}, true);
    at.y = W.ground(at.x, at.z, 3).y;
    double sum = 0, most = 0;
    for (int a = 0; a < 120; a++) {
      Look l;
      Ragdoll r;
      r.start(walkSkel(at, a * TAU / 120, a * .7f, 1.2f, 0, 0, false, l, a), yawDir(a * 1.1f) * 5.f + vec3{0, 2, 0});
      for (int i = 0; i < 600; i++) r.step(1 / 120.f);
      const vec3 c = middle(r);
      for (int i = 0; i < 1200; i++) r.step(1 / 120.f);
      const double d = len(middle(r) - c);
      sum += d, most = std::max(most, d);
    }
    printf("CREEP at %.0f %.0f: %.1f cm in 10 s, %.1f at most\n", at.x, at.z, sum / 120 * 100, most * 100);
  }
}
static void bodies(int N) {
  fall(N, {0, 0, 0}, {0, 0, 0}, {4, .8f, 0}, J_HEAD, 0).line("punch");
  fall(N, {0, 0, 0}, {0, 0, 0}, {7, 1.5f, 0}, J_CHEST, 0).line("bat");
  fall(N, {0, 0, 0}, {0, 0, 0}, {4, .6f, 0}, J_KNL, 0).line("shot in leg");
  fall(N, {6, 2, 0}, {0, 0, 0}, {}, -1, 0).line("thrown 6");
  fall(N, {14, 4, 0}, {0, 0, -5}, {}, -1, .3f).line("thrown 14");
  fall(N, {12, 4, 0}, {0, 0, 3}, {}, -1, 0).line("car hit 12");
  fall(N, {0, 0, 0}, {0, 0, 0}, {}, -1, 0).line("collapse");
  fall(N, {0, 0, 0}, {0, 0, 5}, {}, -1, 30).line("free fall spin");
  // the blows as the game deals them out (Player::strike, Player::bullet, Life::struck)
  fall(N, {0, 0, 0}, {0, 0, 0}, {4.2f, .92f, 0}, -1, 0, 1.4f).line("game: hook");
  fall(N, {0, 0, 0}, {0, 0, 0}, {5.5f, 1.21f, 0}, -1, 0, 1.4f).line("game: bat");
  fall(N, {0, 0, 0}, {0, 0, 0}, {5.3f, .6f, 0}, -1, 0, 1.2f).line("game: bullet");
  fall(N, {0, 0, 0}, {0, 0, 0}, {8.f, 2.2f, .5f}, -1, 0, .7f).line("game: car 8");
  fall(N, {0, 0, 0}, {0, 0, 0}, {15.f, 3.1f, .9f}, -1, 0, .7f).line("game: car 15");
}
static void effects(Stage &s) {
  for (float v : {6.f, 10.f, 14.f, 18.f}) hurt(s, v, 360);
  for (float v : {8.f, 12.f, 18.f}) cab(s, v, 700);
  s.play({300, 0, -226}, 0, 13), s.run(.2f, 0), bare();
  creep();
}
// The bends alone, half a minute.
static void shapes(Stage &s) {
  s.play({300, 0, -226}, 0, 13), s.run(.5f, 0), bare();
  const int N = 120;
  shape = Shape(), fall(N, {0, 0, 0}, {0, 0, 0}, {4.2f, .92f, 0}, -1, 0, 1.4f).line("punch"), shape.line("punch");
  shape = Shape(), fall(N, {0, 0, 0}, {0, 0, 0}, {}, -1, 0).line("collapse"), shape.line("collapse");
  shape = Shape(), fall(N, {14, 4, 0}, {0, 0, -5}, {}, -1, .3f).line("thrown"), shape.line("thrown");
  shape = Shape(), fall(N, {0, 0, 0}, {0, 0, 0}, {15.f, 3.1f, .9f}, -1, 0, .7f).line("car 15"), shape.line("car 15");
  for (int k = 0; k < 2; k++) {
    Sum m;
    shape = Shape(), own(s, m, k ? 2 : 0, k ? 18 : 7), own(s, m, k ? 2 : 0, k ? 24 : 5, .1f);
    m.line(k ? "motorcycle" : "off the board"), shape.line(k ? "motorcycle" : "off the board");
  }
}
static void cabs(Stage &s) {
  const float v = getenv("V") ? atof(getenv("V")) : 12;
  cab(s, v, 400);
}
static void all(Stage &s) {
  s.play({300, 0, -226}, 0, 13), s.run(.5f, 0), bare();
  printf("FALL -- 24 angles\n"), bodies(24);
  printf("FALL -- 480 angles, for averages without luck\n"), bodies(480);
  printf("FALL -- the player, 24 angles\n");
  static const struct {
    const char *name;
    int what;
    float speed;
  } OWN[] = {{"skate bail", 0, 7}, {"skate, get up", 1, 7}, {"motorcycle 18", 2, 18}, {"motorcycle 28", 2, 28}};
  for (auto &o : OWN) {
    Sum m;
    own(s, m, o.what, o.speed);
    m.line(o.name);
  }
  Sum m;
  for (int i = 0; i < 15; i++) own(s, m, 2, 14.f + i % 5 * 4, i / 5 * .07f);
  m.line("motorcycle x360");
  effects(s);
}
// A passer-by run over by a cab, punched and hit with the bat, all as in the game: NAME0.. are moments after he went down, seen from the side.
static void film(Stage &s, const char *name, int what) {
  s.play({300, 0, -226}, 0, 13), s.run(.5f, 0), bare();
  if (what == 0) s.drive(VK_CAB, {300, 0, -226}, 13), bare(), s.run(.3f, 0);
  const vec3 f = what == 0 ? cars.v[hero.veh].fwd() : yawDir(hero.yaw), side = cross(f, vec3{0, 1, 0});
  Rng r{4};
  Look l;
  l.top = {.75f, .12f, .10f}, l.pants = {.12f, .16f, .32f}, l.skin = {.72f, .5f, .38f}, l.hair = {.1f, .07f, .05f}, l.shoe = {.9f, .9f, .9f};
  const vec3 at = hero.p + f * (what == 0 ? 4.f : .8f);
  const int i = life.stepOut({at.x, W.ground(at.x, at.z, hero.p.y + 1).y, at.z}, atan2f(-f.z, -f.x), l, 0);
  if (i < 0) return;
  auto &n = life.npc[i];
  hero.weapon = what == 2 ? WP_BAT : WP_FISTS;
  if (what == 0) cars.v[hero.veh].v = f * 12.f;
  int down = -1;
  static const int WHEN[] = {4, 12, 22, 36, 60, 100};
  for (int k = 0, shot = 0; k < 600 && shot < 6; k++) {
    if (down < 0) {
      s.hold(K_KICK, what > 0 && k % 14 == 2);
      n.p = {at.x, n.p.y, at.z}, n.hp = 1;
    }
    s.step(false);
    if (down < 0 && n.rag >= 0) down = k, s.hold(K_KICK, false);
    if (down < 0 || k - down < WHEN[shot]) continue;
    const vec3 c = n.rag >= 0 ? life.rag[n.rag].p[J_PELVIS] : n.p;
    View v = s.v;
    v.eye = vec3{c.x, at.y + 1.1f, c.z} + side * 3.6f + f * .6f, v.at = {c.x, at.y + .65f, c.z}, v.fov = .75f, v.live = false, v.dof = 0, v.roll = 0;
    for (int q = 0; q < 5; q++) game.draw(v, 1 / 60.f, {s.fb, s.w, s.h}, 1);
    s.shot((name + std::to_string(shot++)).c_str());
  }
  hero.weapon = WP_FISTS;
}
// The player himself, close up from two sides: off the board, thrown by a car, knocked down, off a motorcycle. NAME0..7: moments of the fall.
static void hero4(Stage &s, const char *name, int what) {
  const vec3 at{470, 0, 0}, go{1, 0, 0}, side{0, 0, 1};
  hero.hp = 1;
  if (what == 0) {
    s.board(at, 0, 13), bare(), s.run(.3f, 0), sk8.vel = go * 7.f, sk8.yaw = 0, s.step(false), sk8.bail("test");
  } else if (what == 3) {
    s.drive(VK_SPORTBIKE, at, 13), bare(), s.run(.3f, 0);
    Vehicle &c = cars.v[hero.veh];
    c.q = qaxis({0, 1, 0}, 0), c.v = go * 18.f, s.step(false);
  } else {
    s.play(at, 0, 13), bare(), s.run(.3f, 0);
    if (what == 1) player.thrown(go * 11.f + vec3{0, 2.8f, 0}, cross(go, vec3{0, 1, 0}) * -2.9f);
    if (what == 2) player.thrown(go * 3.f + vec3{0, 1.f, 0}, {0, 0, 0});
  }
  static const int WHEN[] = {3, 10, 18, 28, 40, 55, 75, 110};
  for (int k = 0, shot = 0; k < 400 && shot < 8; k++) {
    bare(), s.step(false);
    if (k < WHEN[shot]) continue;
    const vec3 c = game.shown.sk.j[J_PELVIS];
    for (int e = 0; e < 2; e++) {
      View v = s.v;
      v.eye = c + (e ? vec3{-.5f, 1.9f, .7f} : side * 1.9f + vec3{0, .5f, 0}), v.at = c, v.fov = .75f, v.live = false, v.dof = 0, v.roll = 0;
      for (int q = 0; q < 4; q++) game.draw(v, 1 / 60.f, {s.fb, s.w, s.h}, 1);
      s.shot((std::string(name) + (e ? "_t" : "_s") + std::to_string(shot)).c_str());
    }
    shot++;
  }
}
static void heroes(Stage &s) {
  hero4(s, "board", 0), hero4(s, "car", 1), hero4(s, "punch", 2), hero4(s, "moto", 3);
}
static void pictures(Stage &s) {
  film(s, "car", 0);
  film(s, "punch", 1);
  film(s, "bat", 2);
}
}  // namespace falls
