#include "audio/mixer.h"

#include <chrono>

#include "audio/studio.h"

bool Radio::pump() {
  const int w = want.load(std::memory_order_acquire), st = w & 255;
  if (st == ST_OFF || st == ST_TAPE) return false;
  uint32_t h = head.load(std::memory_order_relaxed);
  if (h - tail.load(std::memory_order_acquire) >= QN) return false;
  if (w != have) {
    have = w;
    if (!band) band.reset(new Band);
    band->wipe();
    static const int8_t LEAD[ST_N] = {0, 14, 28, 26, 30, 0, 0, 0};
    double into, now = clock.load() + st * 61.7;
    Band::tune(st, now + boot, v, b, into);
    if (first && LEAD[st]) {
      boot += (LEAD[st] - b) * (double)Band::barLen(st, v) - into;
      Band::tune(st, now + boot, v, b, into);
    }
    first = false;  // the very first tune comes on just before its chorus
    band->bar(st, v, b, bar);
    at = std::min(bar.size() / 2, (size_t)(into * 44100));
  }
  if (at >= bar.size() / 2) {
    Band::Form f = Band::form(st, v);
    if (++b >= f.bars + f.brk) {
      b = 0;
      v = (v + 1) % 12;
    }
    band->bar(st, v, b, bar);
    at = 0;
  }
  Blk &o = q[h % QN];
  o.serial = w;
  o.n = (int)std::min<size_t>(BLK, bar.size() / 2 - at);
  memcpy(o.s, &bar[at * 2], o.n * 2 * sizeof(float));
  at += o.n;
  head.store(h + 1, std::memory_order_release);
  return true;
}

void Radio::start(double t0) {
  boot = t0;
  live = true;
  th = std::thread([this] {
    while (!quit)
      if (!pump()) std::this_thread::sleep_for(std::chrono::milliseconds((want & 255) == ST_OFF ? 30 : 8));
  });
}

void Radio::stop() {
  quit = true;
  if (th.joinable()) th.join();
}

bool Radio::fetch() {
  const int w = want.load(std::memory_order_relaxed);
  for (;;) {
    uint32_t t = tail.load(std::memory_order_relaxed);
    if (t == head.load(std::memory_order_acquire)) return false;
    Blk &k = q[t % QN];
    if (k.serial != w || pos >= k.n) {
      pos = 0;
      tail.store(t + 1, std::memory_order_release);
      continue;
    }
    c[0] = k.s[pos * 2];
    c[1] = k.s[pos * 2 + 1];
    pos++;
    return true;
  }
}

void Radio::read(float *l, float *r, int n, float step) {
  if (!live)
    while (pump()) {
    }
  for (int i = 0; i < n; i++) {
    fr += step;
    while (fr >= 1) {
      fr -= 1;
      p[0] = c[0];
      p[1] = c[1];
      if (!fetch()) {
        dry = true;
        c[0] *= .98f;
        c[1] *= .98f;
      } else if (dry) {
        dry = false;
        on = 0;
      }
    }
    on += (1 - on) * .002f;
    l[i] = (p[0] + (c[0] - p[0]) * fr) * on;
    r[i] = (p[1] + (c[1] - p[1]) * fr) * on;
  }
}

const Scene &Post::get() {
  if (mid.load(std::memory_order_relaxed) & 4) front = mid.exchange(front, std::memory_order_acq_rel) & 3;
  return s[front];
}

void Mixer::spawn(int t, float vol, float pan, float pitch, int wait, int var, float dull, bool near) {
  if (t < 0 || t >= SX_N || vol < .004f || !up[t].load(std::memory_order_acquire) || bank[t].empty()) return;
  const Wave &w = bank[t][var >= 0 ? var % bank[t].size() : (turn[t] = (turn[t] + 1 + (nz() > .3f)) % (int)bank[t].size())];
  Voice *b = &vs[0];
  float best = 1e9f;
  for (auto &v : vs) {
    float left = v.d ? (v.n - v.pos) / v.step : -1;
    if (left < best) {
      best = left;
      b = &v;
    }
  }
  if (b->d) {
    popL += b->last * b->gl;
    popR += b->last * b->gr;
  }
  static const float loudEcho[] = {1.f, .8f, .55f, .30f, .25f};
  if (vol > .3f)
    punch = std::max(punch, sat(vol * (t == SX_BOOM                      ? 1.3f
                                       : t == SX_CRASH                   ? .9f
                                       : t == SX_SHOT || t == SX_SMG     ? .55f
                                       : t == SX_THUNDER || t == SX_BAIL ? .5f
                                                                         : 0)));  // the rest of the world steps back for a moment
  *b = Voice();
  b->d = w.data();
  b->n = (int)w.size() - 1;
  b->step = clampf(pitch, .2f, 3);
  b->wait = wait;
  b->gl = vol * (pan > 0 ? 1 - .75f * pan : 1);
  b->gr = vol * (pan < 0 ? 1 + .75f * pan : 1);
  b->a = 1 - .95f * sqrtf(sat(dull));
  b->near = near;
  b->echo = t == SX_BOOM                                                         ? loudEcho[0]
            : t == SX_SHOT || t == SX_SMG                                        ? loudEcho[1]
            : t == SX_CRASH || t == SX_BACKFIRE                                  ? loudEcho[2]
            : t == SX_SCREAM || t == SX_WHISTLE || t == SX_GLASS || t == SX_RICO ? loudEcho[3]
                                                                                 : 0;
}

const Mixer::Ground6 &Mixer::under(int i) {
  static const Ground6 t[6] = {{165, .62f, 700, .80f, 2300, .40f, .55f, 0, 0, 1},
                               {120, .66f, 480, .46f, 1800, .13f, .12f, 1.52f, 1.35f, 1},
                               {140, .66f, 640, .60f, 2200, .26f, .30f, .285f, .62f, 1.35f},
                               {96, 1.35f, 290, .80f, 1300, .10f, .06f, 1.22f, .45f, .72f},
                               {240, .50f, 1250, .60f, 4100, .34f, .15f, 0, 0, 1},
                               {150, .60f, 820, .80f, 2500, .42f, .60f, .215f, .36f, 1.2f}};
  return t[i];
}

void Mixer::render(float *L, float *Rr, int n) {
  in = post.get();
  uint32_t tl = tail.load(std::memory_order_relaxed), hd = head.load(std::memory_order_acquire);
  for (; tl != hd; tl++) {
    const Ev &e = ring[tl % QN];
    spawn(e.sfx, e.vol, e.pan, e.pitch, e.wait, e.var, e.dull, e.near);
  }
  tail.store(tl, std::memory_order_release);
  for (int i = 0; i < n; i += CH) chunk(L + i, Rr + i, std::min<int>(CH, n - i));
  radio.clock.store(radio.clock.load(std::memory_order_relaxed) + n / (double)SR, std::memory_order_relaxed);
}

void Mixer::add(const float *x, int n, float g0, float g1, float pan, float rev, float *l, float *r) {
  const float a = pan > 0 ? 1 - .75f * pan : 1, b = pan < 0 ? 1 + .75f * pan : 1, d = (g1 - g0) / n;
  for (int i = 0; i < n; i++) {
    float s = x[i] * (g0 + d * (i + 1));
    l[i] += s * a;
    r[i] += s * b;
    send[i] += s * rev;
  }
}

void Mixer::chunk(float *L, float *Rr, int n) {
  const float dt = n / SR, inv = 1.f / n;
  auto ease = [&](float &v, float t, float rate) {
    float o = v;
    v += (t - v) * (1 - expf(-rate * dt));
    if (fabsf(v) < 1e-5f && t == 0) v = 0;
    return o;
  };
  memset(wl, 0, sizeof wl);
  memset(wr, 0, sizeof wr);
  memset(nl, 0, sizeof nl);
  memset(nr, 0, sizeof nr);
  memset(send, 0, sizeof send);
  memset(ech, 0, sizeof ech);
  for (int i = 0; i < 6; i++) {
    static const float q[] = {.031f, .083f, .21f, .57f, .047f, .13f};
    lfo[i] += q[i] * dt;
    lfo[i] -= floorf(lfo[i]);
  }
  punch = std::max(0.f, punch - dt * .75f);
  duck0 = duck;
  duck += (1 - .55f * punch - duck) * (1 - expf(-(1 - .55f * punch < duck ? 60 : 6) * dt));
  air(n, ease);
  for (int i = 0; i < n; i++) {
    const float u = duck0 + (duck - duck0) * (i + 1) * inv;
    wl[i] *= u;
    wr[i] *= u;
  }
  board(n, ease);
  places(n, ease);
  chance(dt);
  vehicles(n);
  tunes(n, ease);
  shots(n);

  // the car around the listener keeps the world out
  ease(am.inside, in.inside, 7);
  if (am.inside > .002f) {
    const float a = 1 - expf(-TAU * lerp(15000, 1500, sqrtf(am.inside)) / SR), k = 1 - .38f * am.inside;
    for (int i = 0; i < n; i++) {
      inL[0] += (wl[i] - inL[0]) * a;
      inL[1] += (inL[0] - inL[1]) * a;
      inR[0] += (wr[i] - inR[0]) * a;
      inR[1] += (inR[0] - inR[1]) * a;
      wl[i] = lerp(wl[i], inL[1], std::min(1.f, am.inside * 8)) * k;
      wr[i] = lerp(wr[i], inR[1], std::min(1.f, am.inside * 8)) * k;
    }
  }
  // echo off real facades: one tap each for the walls around, at the time sound takes there and back
  ease(am.street, in.street, 3);
  float te[6], ge[6];
  for (int k = 0; k < 6; k++) {
    float d = in.wall[k];
    te[k] = clampf(d * 2 / 340 * SR * (1.0f + .07f * k), 900, ECHO - 600);
    ge[k] = d < 85 ? .55f * smooth(85, 60, d) / (1 + d * .035f) : 0;
    if (fabsf(te[k] - eTap[k]) > 500) {
      eGain[k] = std::max(0.f, eGain[k] - 6 * dt);
      if (eGain[k] <= 0) eTap[k] = te[k];
    } else {
      eGain[k] += (ge[k] - eGain[k]) * (1 - expf(-3 * dt));
      eTap[k] += (te[k] - eTap[k]) * .02f;
    }
  }  // a wall that jumps away fades out first
  float eSum = 0;
  for (float q : eGain) eSum += q;
  const float fb_ = .32f / std::max(1.f, eSum * 1.45f), mv0 = g[7], mv1 = (ease(g[7], in.master, 12), g[7]);
  float wetL[CH], wetR[CH];
  for (int i = 0; i < n; i++) {
    float el = 0, er = 0;
    for (int k = 0; k < 6; k++) {
      float p = (float)(ew & (ECHO - 1)) - eTap[k] + ECHO;
      int a = (int)p;
      float f = p - a, y = echo[a & (ECHO - 1)] + (echo[(a + 1) & (ECHO - 1)] - echo[a & (ECHO - 1)]) * f;
      y *= eGain[k];
      (k & 1 ? er : el) += y;
      (k & 1 ? el : er) += y * .45f;
    }
    eLp += (ech[i] + (el + er) * fb_ - eLp) * .55f;
    echo[ew++ & (ECHO - 1)] = eLp + 1e-18f;
    wetL[i] = el;
    wetR[i] = er;
  }
  // street reverb: eight damped lines bouncing between the facades. Their lengths breathe a little, so that no note of a horn or a siren finds a line that
  // sings along with it
  static const float D[LINES] = {1187, 1559, 1949, 2381, 2833, 3319, 3907, 4447};
  const float t60 = .45f + .65f * am.street, wetG = .30f + .30f * am.street;
  float keep[LINES], step[LINES];
  hallT += dt * .21f;
  hallT -= floorf(hallT);
  for (int k = 0; k < LINES; k++) {
    keep[k] = powf(10, -3 * D[k] / SR / t60);
    step[k] = (D[k] + 14 * osc(hallT * (1 + (k & 3)) + k * .27f) - hallAt[k]) * inv;
    if (hallAt[k] == 0) {
      hallAt[k] = D[k];
      step[k] = 0;
    }
  }
  for (int i = 0; i < n; i++) {
    float y[LINES], sum = 0;
    const float x = (send[i] + (wetL[i] + wetR[i]) * .25f) * .354f;
    for (int k = 0; k < LINES; k++) {
      hallAt[k] += step[k];
      const float p = hallW + HALL - hallAt[k];
      const int a = (int)p;
      const float f = p - a, *h = hall[k];
      y[k] = h[a & (HALL - 1)] + (h[(a + 1) & (HALL - 1)] - h[a & (HALL - 1)]) * f;
      hallLp[k] += (y[k] - hallLp[k]) * .55f;
      sum += hallLp[k];
    }
    sum *= .25f;
    static const int8_t sg[LINES] = {1, -1, 1, 1, -1, 1, -1, -1};
    for (int k = 0; k < LINES; k++) hall[k][hallW] = (hallLp[k] - sum) * keep[k] + x * sg[k] + 1e-18f;
    hallW = (hallW + 1) & (HALL - 1);
    wetL[i] += (y[0] - y[2] + y[4] + y[6]) * wetG;
    wetR[i] += (y[1] + y[3] - y[5] + y[7]) * wetG;
  }
  for (int i = 0; i < n; i++) {
    wl[i] += wetL[i];
    wr[i] += wetR[i];
  }
  for (Svf &q : rumble) q.set(34, .75f);
  for (int i = 0; i < n; i++) {
    const float u = (i + 1) * inv;
    float l = rumble[0].hp(wl[i] + nl[i]), r = rumble[1].hp(wr[i] + nr[i]);  // nothing below 34 Hz: no speaker plays it, it only makes the limiter work
    // master: ride the peaks down, then a soft ceiling just under -1 dB
    float m = (mv0 + (mv1 - mv0) * u) * 1.25f;
    l *= m;
    r *= m;
    float pk = std::max(fabsf(l), fabsf(r)) * lim;
    if (pk > .72f)
      lim *= 1 - .06f * std::min(1.f, pk - .72f);
    else
      lim += (1 - lim) * .00006f;
    auto ceil = [](float x) {
      float a = fabsf(x);
      return a < .70f ? x : (x < 0 ? -1.f : 1.f) * (.70f + .19f * tanhf((a - .70f) / .19f));
    };
    L[i] = ceil(l * lim);
    Rr[i] = ceil(r * lim);
  }
}

// ---- the skateboard ----
// ---- water, steam and people that stand somewhere ----
// ---- the city, the weather, the park, the river ----
void Mixer::copter(float *x, int n) {
  const float d = rotD, near = rotN;
  fh[0].set(290 * d, .9f);
  fh[1].set(850 * d, .7f);
  fh[2].set(700 * d, .8f);
  for (int i = 0; i < n; i++) {
    blade += 12.4f * d / SR;
    blade -= floorf(blade);
    tailR += 87 * d / SR;
    tailR -= floorf(tailR);
    turb += 2140 * d / SR;
    turb -= floorf(turb);
    const float w = nz(), e = expf(-blade * 8.5f) * sat(blade * 40), a = expf(-(blade < .5f ? blade + .5f : blade - .5f) * 7);
    x[i] = (osc(blade * 6.2f) * .85f + fh[0].bp(w) * 1.5f) * e + fh[1].bp(w) * (.06f + .55f * e + .20f * a) * (.35f + .65f * near) +
           fh[2].bp(tailR < .5f ? tailR : tailR - 1) * .20f * (.3f + .7f * near) + (osc(turb) + .5f * osc(turb * 2.01f)) * .012f * near;
  }
}

// ---- things that happen by chance: distant horns, birds, trains, trouble ----
void Mixer::chance(float dt) {
  const float c = in.core * in.master;
  auto far = [&](int s, float v, float p, float dull, float spread = .9f) { spawn(s, v, nz() * spread, p * in.slow, 0, -1, dull); };
  if ((hornT -= dt * (.4f + in.hum) * (.4f + .7f * in.day)) < 0) {
    hornT = 11 + 21 * uni();
    if (c > .1f) {
      float v = (.020f + .035f * uni()) * c * 1.3f;
      far(SX_HORN, v, .78f + .3f * uni(), .25f);
      if (uni() < .25f) spawn(SX_HORN, v * .8f, nz() * .9f, .8f + .3f * uni(), (int)(SR * (.5f + uni())), -1, .3f);
    }
  }
  if ((farT -= dt * (1.8f - in.day)) < 0) {
    farT = 50 + 70 * uni();
    farE = 17;
  }
  if ((heliT -= dt) < 0) {
    heliT = 130 + 160 * uni();
    if (in.day > .3f && in.rain < .3f) {
      heliE = 22;
      heliP = nz() > 0 ? 1 : -1;
    }
  }
  if (in.birds > .01f && (birdT[0] -= dt * in.birds) < 0) {
    birdT[0] = .5f + 3.2f * uni();
    far(SX_BIRD, (.05f + .09f * uni()) * sqrtf(in.birds), .85f + .3f * uni(), .1f);
  }
  if (in.pigeons > .01f && (birdT[1] -= dt * in.pigeons) < 0) {
    birdT[1] = 1.5f + 5 * uni();
    far(SX_PIGEON, .10f * sqrtf(in.pigeons), .9f + .2f * uni(), 0, .6f);
  }
  if (in.gulls > .01f && (birdT[2] -= dt * in.gulls) < 0) {
    birdT[2] = 2 + 7 * uni();
    far(SX_GULL, (.05f + .10f * uni()) * sqrtf(in.gulls), .9f + .22f * uni(), .15f);
  }
  if (in.gulls > .15f && (ferryT -= dt) < 0) {
    ferryT = 70 + 90 * uni();
    spawn(SX_FERRY, .16f * sqrtf(in.gulls), -.3f, (.94f + .1f * uni()) * in.slow, 0, -1, .3f);
  }
  if (in.day < .5f && in.core < .7f && (barkT -= dt) < 0) {
    barkT = 14 + 30 * uni();
    far(SX_BARK, .07f, .8f + .4f * uni(), .5f);
  }
  if (in.rain > .55f && (thunT -= dt) < 0) {
    thunT = 25 + 45 * uni();
    far(SX_THUNDER, (.25f + .35f * uni()) * in.rain, .8f + .3f * uni(), .2f, .4f);
  }
  if (in.works > .01f && (workT -= dt) < 0) {
    if (uni() < .35f) workKind = (int)(uni() * 2.99f);
    workT = workKind == 0 ? 2.7f + 2 * uni() * (uni() < .4f ? 4 : 0) : 2.2f + 3 * uni();
    spawn(workKind == 0   ? SX_JACKHAMMER
          : workKind == 1 ? SX_HAMMER
                          : SX_SAW,
          .30f * in.works, clampf(in.worksPan + nz() * .1f, -1, 1), (.94f + .1f * uni()) * in.slow, 0, -1, .55f - .4f * in.works);
  }
  // a train under the pavement: it swells, clatters over the joints and is gone
  if ((subT -= dt) < 0) {
    subT = 38 + 50 * uni();
  }
  float k = 13 - (subT > 13 ? 13 : subT);
  subE = subT < 13 ? sinf(PI * k / 13) * sinf(PI * k / 13) : 0;
  if (subE * in.subway > .05f && (rail -= dt) < 0) {
    float v = .22f * subE * in.subway;
    rail = .92f;
    for (float t : {0.f, .10f, .34f, .44f}) spawn(SX_JOINT, v * (t > .3f ? .7f : 1), 0, .55f * in.slow, (int)(t * SR), -1, .6f);
  }
}

// ---- traffic, sirens ----
void Mixer::vehicles(int n) {
  for (int k = 0; k < RIDES; k++) {
    Ride &q = ride[k];
    q.in = in.ride[k];
    float g0 = q.gain, x[CH];
    const bool own = q.in.own;
    const float slow = in.slow, pan = own ? 0 : q.pan, gain = q.gain;
    if (!q.run_(x, n, [&](const Ride::Cue &c) {
          if (c.sfx == SX_JOINT && !own && gain < .30f) return;
          spawn(c.sfx, c.vol * std::min(1.f, gain * 1.2f), pan, c.pitch * slow, 0, -1, q.dull, own);
        }))
      continue;
    const float a = 1 - .955f * sqrtf(sat(q.dull));
    if (q.dull > .004f)
      for (int i = 0; i < n; i++) {
        q.lp1 += (x[i] - q.lp1) * a;
        q.lp2 += (q.lp1 - q.lp2) * a;
        x[i] = q.lp2;
      }
    else {
      q.lp1 = q.lp2 = x[n - 1];
    }
    add(x, n, g0, q.gain, pan, own ? .08f : .20f, own ? nl : wl, own ? nr : wr);
    if (q.hornE > .01f)
      for (int i = 0; i < n; i++) ech[i] += x[i] * q.gain * .25f * q.hornE;
  }
  for (int k = 0; k < 3; k++) {
    Siren &s = siren[k];
    s.in = in.siren[k];
    float x[CH];
    if (!s.run(x, n)) continue;
    const float a = 1 - .955f * sqrtf(sat(s.dull));
    for (int i = 0; i < n; i++) {
      s.lp1 += (x[i] - s.lp1) * a;
      x[i] = s.lp1;
      ech[i] += x[i] * .30f;
    }
    add(x, n, 1, 1, s.pan, .30f, wl, wr);
  }
}

// ---- boom box and car radio ----
// ---- one-shots ----
void Mixer::shots(int n) {
  for (int i = 0; i < n; i++) {
    float dl = popL, dr = popR;
    popL *= .985f;
    popR *= .985f;
    float ol = 0, orr = 0, ec = 0;
    for (auto &q : vs)
      if (q.d) {
        if (q.wait > 0) {
          q.wait--;
          continue;
        }
        int p = (int)q.pos;
        if (p >= q.n) {
          q.d = nullptr;
          continue;
        }
        float f = q.pos - p, s = q.d[p] + (q.d[p + 1] - q.d[p]) * f;
        q.lp += (s - q.lp) * q.a;
        s = q.lp;
        q.last = s;
        q.pos += q.step;
        ec += s * (q.gl + q.gr) * q.echo;
        if (q.near) {
          dl += s * q.gl;
          dr += s * q.gr;
        } else {
          ol += s * q.gl;
          orr += s * q.gr;
        }
      }
    dl *= .62f;
    dr *= .62f;
    ol *= .62f;
    orr *= .62f;
    nl[i] += dl;
    nr[i] += dr;
    wl[i] += ol;
    wr[i] += orr;
    ech[i] += ec * .62f;
    float m = dl + dr + ol + orr;
    send[i] += m * .20f;
  }
}
