#include "render/renderer.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "render/mesh.h"
#include "render/shaders.h"

int Renderer::defRow(vec3 half, float cy, const vec3 *d) {
  if (defN >= DMAX) return -1;
  vec4 *o = &defs[defN * (LN + 1)];
  for (int i = 0; i < LN; i++) o[i] = {d[i].x, d[i].y, d[i].z, 0};
  o[LN] = {half.x, half.y, half.z, cy};
  return defN++;
}

void Renderer::lampLights(vec3 eye) {
  for (vec3 p : bulbs)
    if (float k = smooth(185, 125, len(flat(p - eye))) * smooth(.22f, .60f, gEnv.night()); k > 0) light(p, vec3{2.5f, 1.43f, .60f} * k, 22, {0, -1, 0}, .26f);
  bulbs.clear();
}

void Renderer::init(const std::function<void(float)> &show) {
  static const char *fam[FM_N] = {"P_BASE", "P_GROUND", "P_WALL", "P_RICH", "P_CUT", "P_PANE"};
  for (int f = 0; f < FM_N; f++) {
    std::string d = std::string("#define COLOUR\n#define ") + fam[f] + "\n" + (f == FM_CUT ? LEAF_GLSL : "");
    scene[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d);
    if (f != FM_PANE) low[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d + "#define LOW\n#define MIRROR\n");
    show(.1f + .05f * (f + 1));
  }
  depth = makeProg("depth", VS_SCENE, "void main(){}", "", false, false);
  depthCut = makeProg("depth cut-out", VS_SCENE, FS_DEPTH, std::string("#define CUTDEPTH\n") + LEAF_GLSL, false, false);
  sky = makeProg("sky", VS_FULL, FS_SKY);
  part = makeProg("particles", VS_PART, FS_PART, "", true);
  rainP = makeProg("rain", VS_RAIN, FS_RAIN, "", true);
  linz = makeProg("depth resolve", VS_FULL, FS_LINZ);
  ssr = makeProg("reflections", VS_FULL, FS_SSR);
  ssrMix = makeProg("reflection mix", VS_FULL, FS_SSRMIX);
  air = makeProg("air light", VS_FULL, FS_AIR);
  copy = makeProg("copy", VS_FULL, FS_COPY);
  meter = makeProg("exposure meter", VS_FULL, FS_METER);
  ao = makeProg("ao", VS_FULL, FS_AO);
  blur = makeProg("blur", VS_FULL, FS_BLUR);
  down = makeProg("down", VS_FULL, FS_DOWN);
  up = makeProg("up", VS_FULL, FS_UP);
  post = makeProg("post", VS_FULL, FS_POST);
  ui = makeProg("ui", VS_UI, FS_UI, "", false, false);
  glGenVertexArrays(1, &emptyVao);
  makeWear();
  makeWaves();
  makeLeaves();
  makeSurfaces();
  glGenBuffers(1, &ubo);
  glGenBuffers(1, &ivb);
  auto depthArray = [&](GLuint &t, GLuint *fb, int n, bool cmp) {
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D_ARRAY, t);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, SM, SM, n, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    GLenum f = cmp ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, f);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, f);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (cmp) {
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    }
    glGenFramebuffers(n, fb);
    for (int i = 0; i < n; i++) {
      glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
      glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, t, 0, i);
      glDrawBuffer(GL_NONE);
      glReadBuffer(GL_NONE);
      glClear(GL_DEPTH_BUFFER_BIT);
    }
  };
  depthArray(smTex, smFb, CASC, true);
  depthArray(keepTex, keepFb, 2, false);
  roofTex = makeTex(512, 512, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
  glGenFramebuffers(1, &roofFb);
  glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, roofTex, 0);
  glDrawBuffer(GL_NONE);
  glReadBuffer(GL_NONE);
  defs.resize(DMAX * (LN + 1));
  defTex = makeTex(LN + 1, DMAX, GL_RGBA32F, GL_RGBA, GL_FLOAT, defs.data(), false);
  lDat = makeTex(3, LMAX, GL_RGBA32F, GL_RGBA, GL_FLOAT, nullptr, false);
  lIdx = makeTex(GRID * 4, GRID, GL_RGBA16UI, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, nullptr, false);
  glGenVertexArrays(1, &partVao);
  glGenBuffers(1, &partVb);
  glBindVertexArray(partVao);
  glBindBuffer(GL_ARRAY_BUFFER, partVb);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 4, GL_FLOAT, 0, sizeof(PartV), (void *)0);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(PartV), (void *)16);
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(PartV), (void *)20);
  glEnableVertexAttribArray(3);
  glVertexAttribPointer(3, 2, GL_FLOAT, 0, sizeof(PartV), (void *)28);
  glGenVertexArrays(1, &uiVao);
  glGenBuffers(1, &uiVb);
  glBindVertexArray(uiVao);
  glBindBuffer(GL_ARRAY_BUFFER, uiVb);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, 0, 32, (void *)0);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 2, GL_FLOAT, 0, 32, (void *)8);
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 4, GL_FLOAT, 0, 32, (void *)16);
}

void Renderer::makeNoise() {
  const int N = 512;
  std::vector<uint16_t> px(N * N * 4);
  Rng r(5);
  std::vector<float> g(N * N * 4);
  auto b16 = [](float v) { return (uint16_t)(sat(v) * 65535 + .5f); };  // 16 bits, or the broad layers would show steps
  auto layer = [&](int ch, int f, float amp) {
    std::vector<float> l(f * f);
    for (auto &v : l) v = r.f();
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        float u = (float)x * f / N, v = (float)y * f / N;
        int a = (int)u, b = (int)v;
        u -= a;
        v -= b;
        u = u * u * (3 - 2 * u);
        v = v * v * (3 - 2 * v);
        float t = lerp(lerp(l[b * f + a], l[b * f + (a + 1) % f], u), lerp(l[(b + 1) % f * f + a], l[(b + 1) % f * f + (a + 1) % f], u), v);
        g[(y * N + x) * 4 + ch] += t * amp;
      }
  };
  for (int c : {0, 1, 3}) {
    float a = .5f;
    for (int f = 8; f <= 256; f *= 2) {
      layer(c, f, a);
      a *= .5f;
    }
  }
  for (int i = 0; i < N * N; i++) {
    for (int c : {0, 1, 3}) px[i * 4 + c] = b16((g[i * 4 + c] / .984f - .5f) * 1.5f + .5f);
  }
  std::vector<float> w(N * N), b(N * N);
  for (auto &v : w) v = r.f() - .5f;  // grain with its low frequencies removed, so tiling never shows as bands
  for (int pass = 0; pass < 2; pass++) {
    const auto &src = pass ? b : w;
    std::vector<float> t(N * N);
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        float sum = 0;
        for (int k = -3; k <= 3; k++) sum += pass ? src[((y + k) & (N - 1)) * N + x] : src[y * N + ((x + k) & (N - 1))];
        t[y * N + x] = sum / 7;
      }
    b.swap(t);
  }
  for (int i = 0; i < N * N; i++) px[i * 4 + 2] = b16(w[i] - b[i] + .5f);
  noise = makeTex(N, N, GL_RGBA16, GL_RGBA, GL_UNSIGNED_SHORT, px.data(), true, GL_REPEAT);
  mips();
}

void Renderer::makeWear() {
  const int N = 2048;
  const float S = N / 12.f;
  std::vector<uint8_t> px((size_t)N * N * 4, 0);
  Rng r(41);
  auto dab = [&](float x, float y, float rad, int ch, float v) {
    int q = (int)ceilf(rad + .5f), ix = (int)floorf(x), iy = (int)floorf(y);
    for (int j = -q; j <= q; j++)
      for (int i = -q; i <= q; i++) {
        float dx = ix + i + .5f - x, dy = iy + j + .5f - y, a = sat(rad + .5f - sqrtf(dx * dx + dy * dy)) * v;
        uint8_t &o = px[((size_t)((iy + j) & (N - 1)) * N + ((ix + i) & (N - 1))) * 4 + ch];
        o = std::max(o, MB::b8(a));
      }
  };
  std::function<void(float, float, float, float, float, int)> crack = [&](float x, float y, float dir, float L, float w,
                                                                          int depth) {  // jagged walk with side branches, tapering out
    float a = dir, k = 1;
    for (float s = 0; s < L; s += 1) {
      if (r.chance(.22f)) a += r.r(-.75f, .75f);
      a += (dir - a) * .07f;
      dir += r.r(-.012f, .012f);
      if (r.chance(.03f)) k = r.r(.35f, 1.25f);
      x += cosf(a);
      y += sinf(a);
      dab(x, y, w * k * (1 - .7f * s / L), 0, .95f);
      if (depth < 2 && r.chance(.0035f)) crack(x, y, dir + (r.chance(.5f) ? 1 : -1) * r.r(.5f, 1.3f), L * r.r(.10f, .32f), w * .75f, depth + 1);
    }
  };
  for (int i = 0; i < 17; i++) crack(r.r(0, N), r.r(0, N), (r.chance(.6f) ? 0 : PI / 2) + r.r(-.35f, .35f), S * r.r(2.5f, 9), r.r(.7f, 1.35f), 0);
  for (int i = 0; i < 7; i++) {
    float x = r.r(0, N), y = r.r(0, N), d = r.r(0, TAU), a = d, w = r.r(3.2f, 4.6f), k = 1, L = S * r.r(2, 6);
    for (float s = 0; s < L; s += 1.5f) {
      a += r.r(-.09f, .09f) + (d - a) * .012f;
      k = clampf(k + r.r(-.05f, .05f), .7f, 1.25f);
      x += cosf(a) * 1.5f;
      y += sinf(a) * 1.5f;
      dab(x, y, w * k * smooth(0, 30, std::min(s, L - s)), 1, 1);
    }
  }
  const int C = 80;
  std::vector<vec2> P(C * C);
  for (int i = 0; i < C * C; i++) P[i] = {(i % C + r.r(.12f, .88f)) * N / C, (i / C + r.r(.12f, .88f)) * N / C};
  for (int j = 0; j < C; j++)
    for (int i = 0; i < C; i++)
      for (int e = 0; e < 2; e++) {
        if (r.chance(.13f)) continue;
        int i2 = i + (e == 0), j2 = j + (e == 1);
        vec2 a = P[j * C + i], b = P[(j2 % C) * C + i2 % C];
        if (i2 == C) b.x += N;
        if (j2 == C) b.y += N;
        vec2 m = (a + b) * .5f + vec2{r.r(-4, 4), r.r(-4, 4)};
        float w = r.r(.45f, 1.0f);
        for (int h = 0; h < 2; h++) {
          vec2 u = h ? m : a, v = h ? b : m;
          float L = len(v - u);
          for (float s = 0; s < L; s += 1) {
            vec2 q = u + (v - u) * (s / L);
            dab(q.x, q.y, w, 2, .9f);
          }
        }
      }
  for (int i = 0; i < 34; i++) {
    float x = r.r(0, N), y = r.r(0, N), sp = r.r(8, 60);
    for (int k = r.i(26) + 4; k > 0; k--) {
      float a = r.r(0, TAU), d = sp * r.f();
      dab(x + cosf(a) * d, y + sinf(a) * d, r.r(.8f, 5.5f) * (1 - .6f * d / sp), 3, r.r(.25f, .8f));
    }
  }
  wear = makeTex(N, N, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, px.data(), true, GL_REPEAT);
  mips();
}

void Renderer::makeWaves() {
  const int N = 256;
  std::vector<float> g((size_t)N * N * 4, 0);
  Rng r(99);
  struct Wv {
    int a, b;
    float ph, amp;
  };
  std::vector<Wv> w;
  for (int i = 0; i < 46; i++) {
    float k = 1.5f * powf(1.075f, (float)i), t = r.r(-1.15f, 1.15f);
    Wv q{(int)lrintf(k * cosf(t)), (int)lrintf(k * sinf(t)), r.r(0, TAU), 0};
    float kk = sqrtf((float)(q.a * q.a + q.b * q.b));
    if (kk < 1) continue;
    q.amp = .085f / (kk * powf(kk, .12f));
    w.push_back(q);
  }
  std::vector<float> sn(N), cs(N);
  for (int i = 0; i < N; i++) {
    sn[i] = sinf(TAU * i / N);
    cs[i] = cosf(TAU * i / N);
  }
  for (auto &q : w) {
    float sp = sinf(q.ph), cp = cosf(q.ph);
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        int k = ((q.a * x + q.b * y) % N + N) % N;
        float s = sn[k] * cp + cs[k] * sp, c = cs[k] * cp - sn[k] * sp;
        float *o = &g[((size_t)y * N + x) * 4];
        o[0] += q.amp * q.a * c;
        o[1] += q.amp * q.b * c;
        o[3] += q.amp * s;
      }
  }
  for (size_t i = 0; i < g.size(); i += 4) {
    g[i + 2] = g[i] * g[i] + g[i + 1] * g[i + 1];
    g[i + 3] = sat(g[i + 3] * 1.4f + .5f);
  }
  wave = makeTex(N, N, GL_RGBA16F, GL_RGBA, GL_FLOAT, g.data(), true, GL_REPEAT);
  mips();
}

void Renderer::makeLeaves() {
  const int N = 512, K = 5;
  std::vector<vec4> px((size_t)N * N);
  std::vector<uint8_t> out;
  glGenTextures(1, &leaf);
  glBindTexture(GL_TEXTURE_2D_ARRAY, leaf);
  for (int l = 0, n = N; n; l++, n /= 2) glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_RGBA8, n, n, K, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 4);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  for (int k = 0; k < K; k++) {
    Rng r(77 + k);
    std::fill(px.begin(), px.end(), vec4{0, 0, 0, 0});
    auto one = [&](float cx, float cy, float a, float L, float w, float tone, float hue,
                   float front) {  // a pointed oval from its stalk at (cx, cy), one half in shade, with a pale midrib
      cx *= N;
      cy *= N;
      L *= N;
      w *= N;
      float c = cosf(a), s = sinf(a);
      int x0 = (int)floorf(cx + std::min(0.f, c * L) - w), x1 = (int)ceilf(cx + std::max(0.f, c * L) + w), y0 = (int)floorf(cy + std::min(0.f, s * L) - w),
          y1 = (int)ceilf(cy + std::max(0.f, s * L) + w);
      for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
          float dx = x + .5f - cx, dy = y + .5f - cy, u = (dx * c + dy * s) / L, v = dy * c - dx * s;
          if (u <= 0 || u >= 1) continue;
          float cov = sat(w * powf(sinf(PI * powf(u, .72f)), .85f) - fabsf(v) + .5f);
          if (cov <= 0) continue;
          vec4 &o = px[(size_t)(y & (N - 1)) * N + (x & (N - 1))];
          float t = tone * (v > 0 ? 1.f : .74f) * (1 + .22f * sat(1 - fabsf(v) / (w * .16f + .4f)) - .12f * u);
          o = {lerp(o.x, t, cov), lerp(o.y, hue, cov), lerp(o.z, front, cov), std::max(o.w, cov)};
        }
    };
    auto twig = [&](int n, float size, float R0) {
      float ph = r.r(0, 9);
      for (int i = 0; i < n; i++) {
        float t = r.r(0, TAU), q = R0 * powf(r.f(), .56f) * (.74f + .20f * sinf(t * 3 + ph) + .20f * sinf(t * 7 + ph * 2)), k_ = size * r.r(.8f, 1.2f);
        one(.5f + cosf(t) * q, .5f + sinf(t) * q, t + r.r(-1.1f, 1.1f), k_, k_ * r.r(.25f, .33f), r.r(.42f, .92f), r.f(), (float)i / n);
      }
    };
    if (k == 0)
      twig(300, .078f, .43f);
    else if (k == 1)
      twig(84, .150f, .35f);
    else if (k == 2)
      for (int i = 0; i < 760; i++) {
        float q = .115f * r.r(.8f, 1.2f);
        one(r.f(), r.f(), r.r(0, TAU), q, q * r.r(.25f, .33f), r.r(.40f, .92f), r.f(), i / 760.f);
      }
    else if (k == 3)
      for (int c = 0; c < 46; c++) {
        float t = r.r(0, TAU), q = .37f * powf(r.f(), .55f), x = .5f + cosf(t) * q, y = .5f + sinf(t) * q, R0 = r.r(.055f, .095f), up = .62f + .30f * (y - .3f),
              h = r.f();
        for (int i = 0; i < 70; i++) {
          float a = r.r(0, TAU), d = R0 * sqrtf(r.f()), k_ = r.r(.026f, .038f);
          one(x + cosf(a) * d, y + sinf(a) * d, r.r(0, TAU), k_, k_ * .36f, sat(up + .34f * sinf(a) * d / R0 + r.r(-.12f, .12f)), lerp(h, r.f(), .4f),
              c / 46.f);
        }
      }  // y runs up a crown, so its top is lit and its underside dark
    else
      for (int i = 0; i < 17; i++) {
        float q = r.r(.13f, .20f);
        one(r.r(.14f, .86f), r.r(.14f, .86f), r.r(0, TAU), q, q * r.r(.27f, .36f), r.r(.45f, .92f), r.f(), 1);
      }
    vec4 mean{0, 0, 0, 0};
    float cov = 0;
    for (vec4 &q : px) {
      mean.x += q.x * q.w;
      mean.y += q.y * q.w;
      mean.z += q.z * q.w;
      mean.w += q.w;
      cov += q.w > .5f;
    }
    mean = {mean.x / mean.w, mean.y / mean.w, mean.z / mean.w, 0};
    cov /= N * N;
    std::vector<vec4> a = px, b;
    for (vec4 &q : a) q = {q.x * q.w, q.y * q.w, q.z * q.w, q.w};
    for (int l = 0, n = N; n; l++, n /= 2) {  // smaller copies keep the same share of cover, so that trees do not thin out with distance
      if (l) {
        b.assign((size_t)n * n, vec4{0, 0, 0, 0});
        for (int y = 0; y < n; y++)
          for (int x = 0; x < n; x++)
            for (int e = 0; e < 4; e++) {
              const vec4 &q = a[(size_t)(y * 2 + (e >> 1)) * n * 2 + x * 2 + (e & 1)];
              vec4 &o = b[(size_t)y * n + x];
              o = {o.x + q.x * .25f, o.y + q.y * .25f, o.z + q.z * .25f, o.w + q.w * .25f};
            }
        a.swap(b);
      }
      float lo = .5f, hi = 6;
      for (int i = 0; i < 12 && l; i++) {
        float m = (lo + hi) * .5f, c = 0;
        for (auto &q : a) c += q.w * m > .5f;
        (c / (n * n) < cov ? lo : hi) = m;
      }
      float sc = l ? lo : 1;
      out.resize((size_t)n * n * 4);
      for (int i = 0; i < n * n; i++) {
        const vec4 &q = a[i];
        float w = q.w > 1e-3f ? 1 / q.w : 0;
        vec4 o = w > 0 ? vec4{q.x * w, q.y * w, q.z * w, q.w * sc} : mean;
        out[i * 4] = MB::b8(o.x);
        out[i * 4 + 1] = MB::b8(o.y);
        out[i * 4 + 2] = MB::b8(o.z);
        out[i * 4 + 3] = MB::b8(o.w);
      }
      glTexSubImage3D(GL_TEXTURE_2D_ARRAY, l, 0, 0, k, n, n, 1, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
    }
  }
}

float Renderer::mirrorPlane(vec3 eye, vec3 fwd) const {
  float best = 1e9f, y = 0;
  for (auto &q : pud) {
    bool pool = q.r < .1f;
    float r = pool ? 3.2f : q.r, dx = std::max(0.f, fabsf(q.x - eye.x) - r), dz = std::max(0.f, fabsf(q.z - eye.z) - r * q.sq), d = dx * dx + dz * dz;
    if ((q.x - eye.x) * fwd.x + (q.z - eye.z) * fwd.z < -r) d += 900;
    if (d < best) {
      best = d;
      y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f;
    }
  }
  return y;
}

bool Renderer::mirrorRect(const mat4 &VP, vec3 eye, int *rc) const {
  float x0 = 1, y0 = 1, x1 = -1, y1 = -1;
  Cull cu(VP, true);
  for (auto &q : pud) {
    bool pool = q.r < .1f;
    float r = pool ? 3.4f : q.r * 1.1f, y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f, hz = pool ? r : r * q.sq;
    if (fabsf(q.x - eye.x) + fabsf(q.z - eye.z) > 95 || eye.y > 30 || cu.out({q.x, y, q.z}, {r, .05f, hz})) continue;
    for (int i = 0; i < 4; i++) {
      vec3 p{q.x + (i & 1 ? r : -r), y, q.z + (i & 2 ? hz : -hz)};
      float w = VP.m[3] * p.x + VP.m[7] * p.y + VP.m[11] * p.z + VP.m[15];
      if (w < .2f) {
        x0 = y0 = -1;
        x1 = y1 = 1;
        break;
      }
      vec3 c = xform(VP, p) / w;
      x0 = std::min(x0, c.x);
      x1 = std::max(x1, c.x);
      y0 = std::min(y0, c.y);
      y1 = std::max(y1, c.y);
    }
  }
  x0 = clampf(x0 - .06f, -1, 1);
  y0 = clampf(y0 - .10f, -1, 1);
  x1 = clampf(x1 + .06f, -1, 1);
  y1 = clampf(y1 + .10f, -1, 1);
  if (x1 <= x0 || y1 <= y0) return false;
  rc[0] = (int)((x0 * .5f + .5f) * refl.w);
  rc[1] = (int)((y0 * .5f + .5f) * refl.h);
  rc[2] = (int)((x1 - x0) * .5f * refl.w) + 1;
  rc[3] = (int)((y1 - y0) * .5f * refl.h) + 1;
  return true;
}

Target Renderer::makeTarget(int w, int h, GLenum fmt, bool dep) {
  Target t;
  t.w = w;
  t.h = h;
  glGenFramebuffers(1, &t.fb);
  glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
  t.tex = makeTex(w, h, fmt, GL_RGBA, GL_FLOAT, nullptr);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
  if (dep) {
    t.depth = makeTex(w, h, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, t.depth, 0);
  }
  return t;
}

void Renderer::freeTarget(Target &t) {
  if (t.fb) {
    glDeleteFramebuffers(1, &t.fb);
    glDeleteTextures(1, &t.tex);
    if (t.depth) glDeleteTextures(1, &t.depth);
  }
  t = Target();
}

void Renderer::resize(int w, int h) {
  if (w == W && h == H) return;
  W = w;
  H = h;
  if (msFb) {
    glDeleteFramebuffers(1, &msFb);
    glDeleteRenderbuffers(1, &msCol);
    glDeleteTextures(1, &msDep);
  }
  glGenFramebuffers(1, &msFb);
  glBindFramebuffer(GL_FRAMEBUFFER, msFb);
  glGenRenderbuffers(1, &msCol);
  glBindRenderbuffer(GL_RENDERBUFFER, msCol);
  glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA16F, w, h);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msCol);
  glGenTextures(1, &msDep);
  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, msDep);
  glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, 4, GL_DEPTH_COMPONENT32F, w, h, GL_TRUE);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D_MULTISAMPLE, msDep,
                         0);  // a texture, so the post passes can read depth without a resolve
  for (Target *t : {&hdr, &refl, &zT, &ssrT, &aoT, &aoB, &airT}) freeTarget(*t);
  for (auto &b : bloom) freeTarget(b);
  int hw = std::max(1, w / 2), hh = std::max(1, h / 2);
  hdr = makeTarget(w, h, GL_RGBA16F, false);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 5);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glGenerateMipmap(GL_TEXTURE_2D);
  airT = makeTarget(std::max(1, w / 2), std::max(1, h / 2), GL_R11F_G11F_B10F, false);
  if (!eyeT.fb) eyeT = makeTarget(1, 1, GL_RGBA16F, false), lastHour = -9;
  refl = makeTarget(hw, hh, GL_RGBA16F, true);
  zT = makeTarget(hw, hh, GL_R32F, false);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  ssrT = makeTarget(hw, hh, GL_RGBA16F, false);
  aoT = makeTarget(hw, hh, GL_RG16F, false);
  aoB = makeTarget(hw, hh, GL_RG8, false);
  int bw = w / 2, bh = h / 2;
  for (auto &b : bloom) {
    bw = std::max(1, bw / 2);
    bh = std::max(1, bh / 2);
    b = makeTarget(bw, bh, GL_R11F_G11F_B10F, false);
  }
}

void Renderer::tex(int u, GLenum t, GLuint id) {
  glActiveTexture(GL_TEXTURE0 + u);
  glBindTexture(t, id);
}

void Renderer::common(Prog &p, vec3 cam, float w, float h) {
  p.use();
  p.v3("uCam", cam);
  p.v2("uRes", w, h);
}

void Renderer::full(Target &t) {
  glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
  glViewport(0, 0, t.w, t.h);
  glBindVertexArray(emptyVao);
}

// ---- light and weather of this moment -----------------------------------
float Renderer::byHour(const float (*k)[2], int n, float h) {
  for (int i = 1; i < n; i++)
    if (h < k[i][0]) return lerp(k[i - 1][1], k[i][1], (h - k[i - 1][0]) / (k[i][0] - k[i - 1][0]));
  return k[n - 1][1];
}

void Renderer::environment() {
  const float hr = fmodf(gEnv.hour + 48, 24.f), rain = sat(gEnv.rain), fog = sat(gEnv.fog), nt = gEnv.night(), grey = sat(rain * 1.4f);
  vec3 s = Env::orb(hr, 15), mo = Env::orb(hr + 11, -8), c[PA_N];
  float e = asinf(s.y) * 180 / PI, ex;
  const int NK = (int)(sizeof SKY / sizeof *SKY);
  int k = 1;
  while (k + 1 < NK && SKY[k].e < e) k++;
  float t = sat((e - SKY[k - 1].e) / (SKY[k].e - SKY[k - 1].e));
  for (int i = 0; i < PA_N; i++) c[i] = lerp(SKY[k - 1].c[i], SKY[k].c[i], t);
  ex = lerp(SKY[k - 1].exp, SKY[k].exp, t);
  auto lum = [](vec3 v) { return v.x * .25f + v.y * .66f + v.z * .09f; };
  float L = lum(c[PA_HOR2]) * .8f + lum(c[PA_ZEN]) * .3f;
  vec3 g = lerp(vec3{.93f, 1, 1.09f} * L, vec3{.082f, .067f, .060f}, nt);
  for (int i : {PA_HOR, PA_HOR2}) c[i] = lerp(c[i], g, grey * .92f);
  for (int i : {PA_MID, PA_MID2}) c[i] = lerp(c[i], g * .82f, grey * .92f);
  c[PA_ZEN] = lerp(c[PA_ZEN], g * .62f, grey * .92f);
  for (int i : {PA_HAZE, PA_HAZE2}) c[i] = lerp(c[i], g * .86f, std::max(grey * .92f, fog));
  for (int i : {PA_GLOW, PA_SIDE, PA_BACK, PA_RIM})
    c[i] *= 1 - .93f * grey;  // an overcast flattens everything towards grey; at night it throws the light of the city back
  c[PA_CLOUD] = lerp(c[PA_CLOUD], g * .86f, grey);
  c[PA_CLOUD2] = lerp(c[PA_CLOUD2], g * .50f, grey);
  c[PA_UP] = lerp(c[PA_UP], lerp(vec3{.95f, 1, 1.05f} * (lum(c[PA_UP]) * .80f), vec3{.112f, .098f, .094f}, nt), grey);
  c[PA_DOWN] = lerp(c[PA_DOWN], vec3{1, 1, 1} * (lum(c[PA_DOWN]) * lerp(.75f, 1.2f, nt)), grey);
  ex *= 1 + .20f * grey;
  bool moon = e < -2.5f;
  float mi = smooth(-3, -10, e) * smooth(.02f, .2f, mo.y) * (1 - .9f * grey);
  sun = moon ? mo : s;
  sunCol = moon ? vec3{.105f, .14f, .22f} * mi : c[PA_SUN] * (smooth(-1.5f, 2.f, e) * (1 - .97f * grey) * (1 - .7f * fog));
  exposure = ex;
  static const float HM[][2] = {{0, .30f},  {2, .13f},     {4.5f, .06f},  {6.5f, .30f},  {8, .28f}, {10, .16f},
                                {15, .18f}, {17.1f, .34f}, {19.5f, .60f}, {21.5f, .62f}, {24, .30f}},
                     OF[][2] = {{0, .17f},  {3, .10f},  {5.5f, .12f}, {8, .55f}, {16, .55f},
                                {18, .72f}, {20, .52f}, {22, .30f},   {24, .17f}};  // share of windows lit through the day: homes, offices
  for (int i = 0; i < PA_SUN; i++) fr.pal[i] = {c[i].x, c[i].y, c[i].z, 0};
  vec3 d = c[PA_SUN] * 8.f * smooth(-3, 0, e);
  fr.pal[15] = {d.x, d.y, d.z, 0};
  float day = lum(c[PA_UP]) / .70f, gain = .94f / ex * lerp(1, 1.2f, nt);
  fr.pal[16] = {.16f * day + .012f, .145f * day + .008f, .135f * day + .005f, day};
  fr.pal[17] = {.62f * gain, .36f * gain, .155f * gain, hr};
  fr.sunT = {sun.x, sun.y, sun.z, gTime};
  fr.sunC = {sunCol.x, sunCol.y, sunCol.z, ex};
  fr.sky = {s.x, s.y, s.z, smooth(-5, -14, e) * (1 - grey)};
  fr.moon = {mo.x, mo.y, mo.z, smooth(-1, -9, e) * smooth(-.01f, .06f, mo.y) * (1 - .97f * grey)};
  fr.envA = {nt, sat(gEnv.wet), rain, byHour(HM, 11, hr)};
  fr.envB = {byHour(OF, 9, hr), gain, grey, (float)std::min<int>(16, (int)pud.size())};
  fr.fog = {.00017f + .00005f * smooth(35, 8, fabsf(e)) + .0010f * rain * rain + .009f * fog * fog, 200,
            .05f + .05f * smooth(45, 10, fabsf(e)) + .15f * rain + .3f * fog, sat(.35f * rain + fog)};
  for (int i = 0; i < 16; i++) fr.pud[i] = i < (int)pud.size() ? vec4{pud[i].x, pud[i].z, pud[i].r, pud[i].sq} : vec4{};
  for (int i = 0; i < 8; i++) fr.rip[i] = rip[i];
}

void Renderer::gridLights(vec3 eye) {
  const float R = CELL * GRID * .5f;
  float x0 = floorf(eye.x / CELL) * CELL - R, z0 = floorf(eye.z / CELL) * CELL - R;
  struct Q {
    float k;
    int i;
  };
  static std::vector<Q> ord;
  ord.clear();
  for (int i = 0; i < (int)lights.size(); i++) {
    Light &l = lights[i];
    float d = len(vec3{l.p.x - eye.x, 0, l.p.z - eye.z}), f = 1 - smooth(R * .72f, R * .93f, d);
    if (f <= 0 || l.r <= 0) continue;
    l.c *= f;
    ord.push_back({d / l.r, i});
  }
  if (ord.size() > (size_t)LMAX) {
    std::nth_element(ord.begin(), ord.begin() + LMAX, ord.end(), [](const Q &a, const Q &b) { return a.k < b.k; });
    ord.resize(LMAX);
  }
  fr.grid = {x0, z0, 1 / CELL, (float)ord.size()};
  if (ord.empty()) return;
  static std::vector<vec4> dat;
  dat.assign((size_t)LMAX * 3, vec4{});
  struct Slot {
    float k;
    uint16_t i;
  };
  static std::vector<Slot> cell;
  static std::vector<uint8_t> cnt;
  cell.resize((size_t)GRID * GRID * 16);
  cnt.assign((size_t)GRID * GRID, 0);
  for (int n = 0; n < (int)ord.size(); n++) {
    const Light &l = lights[ord[n].i];
    bool spot = l.cone > 0;
    vec3 dir = spot ? norm(l.d) : vec3{0, -1, 0};
    vec3 c = l.c * fr.envB.y;
    dat[n * 3] = {l.p.x, l.p.y, l.p.z, 1 / (l.r * l.r)};
    dat[n * 3 + 1] = {c.x, c.y, c.z, spot ? l.cone : 0};
    dat[n * 3 + 2] = {dir.x, dir.y, dir.z, spot && fabsf(dir.y) < .3f ? 1.f : 0.f};
    float pw = c.x + c.y + c.z, sn = spot ? sqrtf(std::max(0.f, 1 - l.cone * l.cone)) : 0, fl = sqrtf(dir.x * dir.x + dir.z * dir.z);
    int a0 = std::max(0, (int)((l.p.x - l.r - x0) / CELL)), a1 = std::min(GRID - 1, (int)((l.p.x + l.r - x0) / CELL)),
        b0 = std::max(0, (int)((l.p.z - l.r - z0) / CELL)), b1 = std::min(GRID - 1, (int)((l.p.z + l.r - z0) / CELL));
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) {
        float cx = x0 + (a + .5f) * CELL - l.p.x, cz = z0 + (b + .5f) * CELL - l.p.z, d = sqrtf(cx * cx + cz * cz), m = CELL * .71f;
        if (d > l.r + m) continue;
        if (spot && fl > .6f && d > m) {
          float along = (cx * dir.x + cz * dir.z) / fl, off = fabsf(cx * dir.z - cz * dir.x) / fl;
          if (along < -m || (off - m) * l.cone > (along + m) * sn * 1.05f) continue;
        }  // cells beside a headlight's cone
        float q = std::max(0.f, d - m) / l.r, k = pw * (1 - q * q) / (1 + 7 * q * q);
        int ci = b * GRID + a;
        Slot *s = &cell[(size_t)ci * 16];
        int nn = cnt[ci];
        if (nn == 16) {
          if (s[15].k >= k) continue;
          nn = 15;
        }
        int at = nn;
        while (at > 0 && s[at - 1].k < k) {
          s[at] = s[at - 1];
          at--;
        }
        s[at] = {k, (uint16_t)(n + 1)};
        cnt[ci] = (uint8_t)(nn + 1);
      }
  }
  static std::vector<uint16_t> ix;
  ix.assign((size_t)GRID * GRID * 16, 0);
  for (int i = 0; i < GRID * GRID; i++)
    for (int j = 0; j < cnt[i]; j++) ix[(size_t)i * 16 + j] = cell[(size_t)i * 16 + j].i;
  tex(TU_LDAT, GL_TEXTURE_2D, lDat);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 3, (GLsizei)ord.size(), GL_RGBA, GL_FLOAT, dat.data());
  tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GRID * 4, GRID, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, ix.data());
}

void Renderer::airLights(vec3 eye, vec3 fwd) {
  struct Q {
    float k;
    int i;
  };
  static std::vector<Q> o;
  o.clear();
  air_.clear();
  for (int i = 0; i < (int)lights.size(); i++) {
    const Light &l = lights[i];
    vec3 e = l.p - eye;
    float d = len(e), a = dot(e, fwd);
    if (a < -l.r * .5f || d > 260) continue;
    o.push_back({(l.c.x + l.c.y + l.c.z) * smooth(260, 150, d) * (a > d * .5f ? 1.f : .45f) / (d + 6), i});
  }
  size_t n = std::min<size_t>(o.size(), 15);
  std::partial_sort(o.begin(), o.begin() + n, o.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
  const float last = o.size() > n && n ? o[n - 1].k : 0;
  for (size_t i = 0; i < n; i++) {
    const Light &l = lights[o[i].i];
    vec3 c = l.c * (fr.envB.y * smooth(260, 150, len(l.p - eye)) * (last > 0 ? sat((o[i].k - last) / (last * .5f + 1e-6f)) : 1) *
                    (l.cone > .5f ? .55f
                     : l.r > 24   ? .25f
                                  : sat(l.r * .09f - .15f))),
         d = l.cone > .5f ? norm(l.d) : vec3{0, 0, 0};
    air_.push_back({l.p.x, l.p.y, l.p.z, l.cone > .5f ? l.cone : 0});
    air_.push_back({c.x, c.y, c.z, 0});
    air_.push_back({d.x, d.y, d.z, 0});
  }  // the weakest fade out, so that none pops
}

// ---- geometry -------------------------------------------------------------
void Renderer::see(const Cull &cu, const std::vector<const GpuMesh *> &src, vec3 eye, float small, float fine, float maxD, const Veil *veil) {
  for (auto &r : runs) r.clear();
  auto gap = [&](vec3 c, vec3 h) {
    vec3 d{std::max(0.f, fabsf(c.x - eye.x) - h.x), std::max(0.f, fabsf(c.y - eye.y) - h.y), std::max(0.f, fabsf(c.z - eye.z) - h.z)};
    return len(d);
  };
  for (const GpuMesh *m : src) {
    if (!m->n || cu.out(m->c, m->h) || (maxD < 1e8f && gap(m->c, m->h) > maxD) || (veil && veil->hides(m->c, m->h))) continue;
    for (auto &q : m->ch) {
      if (m->ch.size() > 1 && (cu.out(q.c, q.h) || (veil && veil->hides(q.c, q.h)))) continue;
      int l = level(std::max(fine, small * gap(q.c, q.h)));
      uint32_t n = q.n[l], at = q.first[l];
      if (!n) continue;
      auto &r = runs[q.fam];
      if (!r.empty() && r.back().vao == m->vao && r.back().first + r.back().n == at)
        r.back().n += n;
      else
        r.push_back({m->vao, at, n});
    }
  }
}

int Renderer::level(float size) {
  int l = 0;
  while (l + 1 < LODS && LOD_SIZE[l + 1] <= size) l++;
  return l;
}

void Renderer::solidSides(int f, bool mirrored) {
  if (f == FM_WALL || f == FM_GROUND) {
    glEnable(GL_CULL_FACE);
    glFrontFace(mirrored ? GL_CW : GL_CCW);
  } else
    glDisable(GL_CULL_FACE);
}

void Renderer::still() {
  glVertexAttrib4f(5, 1, 0, 0, 0);
  glVertexAttrib4f(6, 0, 1, 0, 0);
  glVertexAttrib4f(7, 0, 0, 1, 0);
  glVertexAttrib4f(8, 1, 1, 1, 0);
  glVertexAttrib1f(9, 0);
}

void Renderer::play(int f) const {
  GLuint v = 0;
  still();
  for (auto &r : runs[f]) {
    if (r.vao != v) glBindVertexArray(v = r.vao);
    glDrawElements(GL_TRIANGLES, (GLsizei)r.n, GL_UNSIGNED_INT, (void *)(size_t)(r.first * 4));
  }
}

void Renderer::sortInsts() {
  std::stable_sort(insts.begin(), insts.end(), [](const Inst &a, const Inst &b) { return a.m < b.m; });
  iv.clear();
  sph.clear();
  for (auto &i : insts) {
    vec3 c = xform(i.x, i.m->c);
    float s = len(vec3{i.x.m[0], i.x.m[1], i.x.m[2]});
    sph.push_back({c.x, c.y, c.z, (len(i.m->h) + (i.def >= 0 ? .4f : 0)) * std::max(s, .01f)});
  }
}

void Renderer::hang(const Cull &cu, const mat4 &vp, vec3 eye) {
  struct Q {
    float k;
    const vec3 *p;
  };
  static std::vector<Q> w;
  w.clear();
  veil.begin(vp);
  for (const GpuMesh *m : statics) {
    if (m->wall.empty() || cu.out(m->c, m->h)) continue;
    for (size_t i = 0; i < m->wall.size(); i += 3) {
      const vec3 *p = &m->wall[i];
      vec3 n = cross(p[1] - p[0], p[2] - p[0]), e = eye - p[0];
      float f = dot(n, e);
      if (f <= 0) continue;
      vec3 c = (p[0] + p[1] + p[2]) / 3;
      float d = std::max(4.f, len(c - eye) - .5f * sqrtf(len(n))), k = len(n) / (d * d);
      if (k > .003f) w.push_back({k, p});
    }
  }
  if (w.size() > 400) {
    std::nth_element(w.begin(), w.begin() + 400, w.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
    w.resize(400);
  }
  for (auto &q : w) veil.wall(q.p);
  veil.finish();
}

std::vector<Renderer::Batch> Renderer::pick(const Cull &cu, vec3 eye, float small, float fine, float maxD, const Veil *veil, int only) {
  std::vector<Batch> o;
  static std::vector<InstV> by[LODS];
  for (size_t i = 0; i < insts.size();) {
    const GpuMesh *m = insts[i].m;
    for (; i < insts.size() && insts[i].m == m; i++) {
      if (only >= 0 && insts[i].thin != only) continue;
      const vec4 &s = sph[i];
      vec3 c{s.x, s.y, s.z};
      float d = std::max(0.f, len(c - eye) - s.w), sz = std::max(fine, small * d);
      if (s.w * 2 < sz || d > maxD || cu.out(c, s.w) || (veil && veil->hides(c, {s.w, s.w, s.w}))) continue;
      const Inst &q = insts[i];
      InstV v{};
      for (int r = 0; r < 3; r++)
        for (int k = 0; k < 4; k++) v.m[r * 4 + k] = q.x.m[k * 4 + r];
      v.tint[0] = q.tint.x;
      v.tint[1] = q.tint.y;
      v.tint[2] = q.tint.z;
      v.tint[3] = q.tint.w;
      v.def = (float)(q.def + 1);
      by[level(sz)].push_back(v);
    }
    for (int l = 0; l < LODS; l++)
      if (!by[l].empty()) {
        if (m->n) o.push_back({m, (int)iv.size(), (int)by[l].size(), l});
        iv.insert(iv.end(), by[l].begin(), by[l].end());
        by[l].clear();
      }
  }
  return o;
}
