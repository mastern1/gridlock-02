#include "audio/engines.h"

void Motor::reset(uint32_t seed) {
  *this = Motor();
  nz = Hiss(seed * 2654435761u | 1);
  Rng r(seed);
  for (float &t : tilt) t = r.r(-1, 1);
  ph = r.f();
}

void Motor::run(const MotorSpec &m, float *o, int n, float r0, float r1, float load, float g0, float g1, float dop) {
  if (!m.cyl) return;
  const float SR = 44100, inv = 1.f / n;
  const float rev = clampf((r1 - m.idle) / (m.red - m.idle), 0, 1.15f), calm = sat(1 - rev * 4);
  walk = walk * .996f + nz() * .05f;
  wob += n / SR * (r1 / 120) * .5f;
  float shake = 1 + (walk * .5f + .35f * osc(wob)) * m.lope * (.25f + .75f * calm);
  const float a = 1 - expf(-TAU * lerp(m.shut, m.open, load) * (.75f + .5f * rev) / SR),
              sil = 1 - expf(-TAU * lerp(m.silOff, m.silOn, load * (.55f + .45f * rev)) / SR), kd = 1 - .0009f * (m.knockF / 1000),
              push = (.30f + .70f * load) * 34;
  const int len_ = std::min(CAP - 2, std::max(8, (int)(m.pipe * .001f * SR))), len2 = std::min(CAP - 2, (int)(len_ * 1.13f));
  box.set(m.body, 1.6f);
  air.set(m.intake * (1 + .5f * rev), 1.5f);
  tap.set(m.knockF, 1.1f);
  shell.set(m.knockF * 2.3f, 1.4f);
  const float inG = m.intakeG * load * load * (.3f + .7f * rev) * 1.4f, bg = m.bodyG * .55f, wh = m.whine * (.25f + .75f * load) * sat(rev * 2.5f), rs = m.rasp,
              irs = 1 / (.4f + .6f * rs), two = m.bank ? 1.f : 0.f, breath = (.05f + .13f * load) * (.4f + rev),
              kg = m.knock * (.65f + .35f * calm + .3f * load);
  for (int i = 0; i < n; i++) {
    float u = (i + 1) * inv, d = (r0 + (r1 - r0) * u) * shake * dop / 120 / SR;
    float x[2] = {carry[0], carry[1]};
    carry[0] = carry[1] = 0;
    ph += d;
    while (k < m.cyl ? ph >= m.at[k] : ph >= 1) {
      if (k >= m.cyl) {
        ph -= 1;
        k = 0;
        continue;
      }
      float late = d > 0 ? sat((ph - m.at[k]) / d) : 0, amp = push * (1 + m.uneven * tilt[k] + (.05f + .10f * calm) * nz());
      int b = m.bank >> k & 1;
      x[b] += amp * late;
      carry[b] += amp * (1 - late);
      env += amp * .03f;
      kn = std::min(4.f, kn + (.55f + .6f * fabsf(nz())));
      k++;
    }
    float y = 0, raw = 0;
    for (int b = 0; b <= (int)two; b++) {
      p1[b] += (x[b] - p1[b]) * a;
      p2[b] += (p1[b] - p2[b]) * a;
      float back = line[b][(w - (b ? len2 : len_)) & (CAP - 1)];
      ret[b] += (back - ret[b]) * .30f;
      float q = p2[b] - m.back * ret[b];
      line[b][w] = q;
      y += q;
      raw += p2[b];
    }
    w = (w + 1) & (CAP - 1);
    float noise = nz();
    env *= .9955f;
    y += noise * env * breath;
    dc += (y - dc) * .0045f;
    y -= dc;
    y = tanhf(y * rs) * irs;
    s1 += (y - s1) * sil;
    s2 += (s1 - s2) * sil;
    float z = s2 + box.bp(y) * bg + air.bp(raw - dc) * inG;
    if (kg > 0) {
      kn *= kd;
      float q = noise * kn;
      z += (tap.bp(q) + .5f * shell.bp(q)) * kg * .16f;
    }
    if (wh > 0) z += (osc(ph * m.teeth * 2) + .4f * osc(ph * m.teeth * 3.02f)) * wh;
    o[i] += z * (g0 + (g1 - g0) * u) * m.gain;
  }
}

bool Siren::run(float *o, int n) {
  const float SR = 44100, dt = n / SR;
  auto e = [&](float &v, float g, float r) { v += (g - v) * (1 - expf(-r * dt)); };
  float g0 = gain;
  if (in.key != key) {
    e(gain, 0, 40);
    if (gain < .002f) {
      key = in.key;
      gain = 0;
      pan = in.pan;
      dop = in.dop;
      dull = in.dull;
      t = (key % 17) * .31f;
    }
  } else
    e(gain, in.key ? in.gain : 0, 6);
  if (!key || (gain < .0004f && in.gain < .0004f)) return false;
  e(pan, in.pan, 10);
  e(dop, in.dop, 12);
  e(dull, in.dull, 8);
  hold -= dt;
  if (in.near != yelp && hold < 0) {
    yelp = in.near;
    hold = 2.6f;
    t = 0;
  }
  blip -= dt;
  if (blip < -14 - (int)(key % 9)) blip = .34f;
  a.set(1250 * dop, .7f);
  b.set(2700 * dop, 1.1f);
  for (int i = 0; i < n; i++) {
    float u = (float)i / n;
    t += 1 / SR;
    float per = yelp ? .34f : 4.8f, x = t / per;
    x -= floorf(x);
    float s = yelp ? (x < .55f ? smooth(0, .55f, x) : 1 - smooth(.55f, 1, x)) : (x < .38f ? smooth(-.1f, .38f, x) : 1 - smooth(.38f, 1.05f, x)),
          f = (blip > 0 ? 390 : 620 + 860 * s) * dop;
    ph += f / SR;
    ph -= floorf(ph);
    float w = tanhf(3.2f * osc(ph) + (blip > 0 ? 2.f : .8f) * osc(ph * 2 + .1f));
    o[i] = (a.bp(w) * .9f + b.bp(w) * .35f + w * .12f) * (g0 + (gain - g0) * u);
  }
  return true;
}
