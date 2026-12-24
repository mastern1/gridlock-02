#include "vehicles/car_build.h"

#include <cstddef>
#include <cstdint>

#include "vehicles/car_signs.h"

mat4 CarBuild::on(float u, float w, float off) const {
  vec3 p = sh.skin(u, w, off), nn = sh.nrm(u, w), up = norm(projPlane({0, 1, 0}, nn));
  return mTrans(p) * mQuat(qbasis(cross(up, nn), up));
}

void CarBuild::decal(Mesh &d, float u, float w, float W, float H, vec4 uv, int lr, float em, vec3 tint, float off, int nx) {
  MB m(&d);
  m.st = S(tint, M_SIGN, .4f, em);
  uint32_t b = (uint32_t)d.v.size();
  const int ny = 5;
  for (int j = 0; j <= ny; j++)
    for (int i = 0; i <= nx; i++) {
      float a = (float)i / nx, c = (float)j / ny, uu = u - (a - .5f) * W * lr, ww = w + (c - .5f) * H;
      vec3 p = sh.skin(uu, ww, off), n = sh.nrm(uu, ww);
      p.z *= lr;
      n.z *= lr;
      m.vert(p, n, {lerp(uv.x, uv.z, a), lerp(uv.y, uv.w, c)});
    }
  for (int j = 0; j < ny; j++)
    for (int i = 0; i < nx; i++) {
      uint32_t k = b + j * (nx + 1) + i;
      m.tri(k, k + 1, k + nx + 2);
      m.tri(k, k + nx + 2, k + nx + 1);
    }
}

void CarBuild::flag(Mesh &d, const mat4 &X, float W, float H, vec4 uv, float em) {
  MB m(&d);
  flag(m, X, W, H, uv, em);
}

void CarBuild::flag(MB &m, const mat4 &X, float W, float H, vec4 uv, float em, vec3 tint) {
  mat4 k = m.X;
  m.X = k * X;
  m.st = S(tint, M_SIGN, .45f, em);
  m.quadUV({-W / 2, -H / 2, 0}, {W / 2, -H / 2, 0}, {W / 2, H / 2, 0}, {-W / 2, H / 2, 0}, uv);
  m.X = k;
}

// ---- flanks ----
float CarBuild::archX(float w, bool rear, bool aft) const {
  float ax = rear ? sh.d.axR : sh.d.axF, dy = std::max(0.f, w - sh.d.wy), r = sh.d.ra;
  float e = dy < r ? sqrtf(r * r - dy * dy) : 0;
  return aft ? ax - e : ax + e;
}

float CarBuild::low(float x) const {
  const CarDef &d = sh.d;
  float y = x > d.axF ? d.yF : x < d.axR ? d.yR : d.yb;
  for (float ax : {d.axF, d.axR})
    if (fabsf(x - ax) < d.ra) y = std::max(y, d.wy + sqrtf(d.ra * d.ra - (x - ax) * (x - ax)));
  return y;
}

float CarBuild::row(float u, float w0, float v) const {
  float y1 = sh.sh(u) - sh.d.rs, a = sh.d.rs * PI / 2;
  return v < .7f ? lerp(w0, y1, v / .7f) : v < .86f ? lerp(y1, y1 + a, (v - .7f) / .16f) : lerp(y1 + a, sh.wTop(u), (v - .86f) / .14f);
}

Cuts CarBuild::cols(float x0, float x1) const {
  std::vector<float> k{x0, x1};
  const CarDef &d = sh.d;
  for (bool r : {false, true}) {
    float ax = r ? d.axR : d.axF, yb = r ? d.yR : d.yF;
    for (int i = 0, m = hi ? 14 : 6; i <= m; i++) {
      float a = -cosf(PI * i / m) * d.ra;
      k.push_back(ax + a * .9995f);
    }
    k.push_back(archX(yb, r, r));
    k.push_back(archX(d.yb, r, !r));
  }
  Cuts o;
  std::sort(k.begin(), k.end());
  std::vector<float> in;
  for (float a : k)
    if (a >= x0 && a <= x1) in.push_back(a);
  for (size_t i = 0; i + 1 < in.size(); i++) {
    float g = in[i + 1] - in[i];
    if (g < .004f) continue;
    int m = std::max(1, (int)(g / step + .5f));
    for (int j = 0; j < m; j++) o.push_back(in[i] + g * j / m);
  }
  o.push_back(x1);
  return o;
}

CarBuild::Edge CarBuild::line(float bottom, float top, float y0, float y1, float bow) {
  return [=](float w) {
    float t = sat((w - y0) / (y1 - y0));
    return lerp(bottom, top, t) + bow * 4 * t * (1 - t);
  };
}

vec2 CarBuild::shut(const Edge &x, float v, float gap) const {
  float w = lerp(sh.d.yb, .95f, std::min(1.f, v / .8f)), u = 0;
  for (int i = 0; i < 7; i++) {
    float X = x(std::min(w, .95f));
    u = sh.uOf(X);
    w = lerp(w, row(u, std::max(sh.d.yb + gap, low(X)), v), i < 6 ? .7f : 1.f);
  }
  return {u, w};
}

void CarBuild::jamb(const Edge &e) {
  both(o.body, [&](Pen &k) {
    k.m.st = S(paint.col * .22f, M_CARPAINT, .5f);
    k.grid({-.05f, .05f}, hi ? Cuts{0, .3f, .6f, .75f, .97f} : Cuts{0, .7f, .97f}, [&](float a, float v) {
      vec2 q = shut([&](float w) { return e(w) + a; }, v, 0);
      return sh.skin(q.x, q.y, -.024f);
    });
  });
}

void CarBuild::wing(Mesh &d, float x0, float x1, const Edge &e, bool atHi) {
  both(d, [&](Pen &k) {
    k.m.st = paint;
    float xe = e(.9f), far = .35f;
    k.grid(
        cols(x0, x1), rows(),
        [&](float x, float v) {
          float f = sat(1 - (atHi ? x1 - x : x - x0) / far);
          vec2 q = shut([&](float w) { return x + (e(w) - xe) * f; }, v, 0);
          return sh.tub(q.x, q.y);
        },
        (atHi ? 2 : 1) | 8);
  });
}

void CarBuild::lipAndWell(Mesh &d, bool rear) {
  const CarDef &c = sh.d;
  float ax = rear ? c.axR : c.axF, zi = s.track - s.wheelW * .5f - .13f;
  both(d, [&](Pen &k) {
    float a0 = asinf(clampf(((rear ? c.yb : c.yb) - c.wy) / c.ra, -.6f, .6f));
    auto P = [&](float a, float t) {
      float x = ax + cosf(a) * c.ra, y = c.wy + sinf(a) * c.ra;
      vec3 p = sh.side(x, y);
      p.z -= t;
      return p;
    };
    if (hi) {
      k.m.st = S(paint.col * .5f, M_CARPAINT, .4f);
      k.grid(lin(a0, PI - a0, 18), {0, .035f}, P);
    }
    k.m.st = dark;
    k.in = true;
    k.grid(lin(a0 - .2f, PI - a0 + .2f, n(10)), {0, 1}, [&](float a, float t) {
      vec3 p = P(a, .034f);
      float r = c.ra + .012f;
      return vec3{ax + cosf(a) * r, c.wy + sinf(a) * r, lerp(p.z, zi, t)};
    });
    k.grid(lin(-1, 1, n(6)), {0, 1}, [&](float a, float t) {
      float r = c.ra + .014f;
      return vec3{ax + a * r, lerp(c.y0, c.wy + sqrtf(std::max(0.f, r * r - a * a * r * r)), t), zi};
    });
  });
}

void CarBuild::rocker(Mesh &d, Finish f) {
  const CarDef &c = sh.d;
  both(d, [&](Pen &k) {
    k.m.st = f;
    k.grid(
        cuts(c.axR + c.ra, c.axF - c.ra, step), hi ? Cuts{0, .5f, 1} : Cuts{0, 1}, [&](float x, float v) { return sh.side(x, lerp(c.y0, c.yb - .004f, v)); },
        4 | 8, nullptr, .05f);
  });
}

void CarBuild::door(int f, const Edge &e0, const Edge &e1, Finish inner, float handleX, float handleY) {
  const float g = .0035f;
  jamb(e0);
  jamb(e1);
  pair(o.part[f ? VP_DOOR_RL : VP_DOOR_FL], o.part[f ? VP_DOOR_RR : VP_DOOR_FR], [&](Pen &k) {
    auto at = [&](float a, float v, float off) {
      vec2 q = shut([&](float w) { return lerp(e0(w) + g, e1(w) - g, a); }, v, .003f);
      return off ? sh.skin(q.x, q.y, off) : sh.tub(q.x, q.y);
    };
    float L = e1(.6f) - e0(.6f);
    k.m.st = paint;
    k.grid(lin(0, 1, std::max(2, (int)(L / step + .5f))), rows(), [&](float a, float v) { return at(a, v, 0); }, hi ? 15 : 0);
    if (!hi) return;
    k.in = true;
    k.m.st = inner;
    auto card = [&](float a, float v) {
      vec3 p = at(a, v * .84f, 0);
      p.z -= .055f + .02f * smooth(.45f, .50f, v) - .035f * smooth(.52f, .56f, v) * smooth(.66f, .62f, v);
      return p;
    };
    k.grid(lin(.02f, .98f, 7), {0, .2f, .44f, .5f, .53f, .57f, .61f, .65f, .8f, 1}, card);
    k.in = false;
    {
      vec3 a = card(.05f, 0), b = card(.05f, 1);
      (void)a;
      vec3 b2 = card(.95f, 1);
      k.m.st = trim;
      k.m.quad(b, b2, at(.95f, .985f, 0), at(.05f, .985f, 0));
    }
    k.m.st = alu;
    vec3 h = card(.78f, .72f);
    k.m.box(h - vec3{0, 0, .012f}, {.045f, .012f, .010f});
    k.m.st = trim;
    k.m.box(card(.35f, .55f) - vec3{0, 0, .03f}, {L * .22f, .02f, .03f});
    handle(k, handleX, handleY);
  });
}

void CarBuild::handle(Pen &k, float x, float y) {
  mat4 K = k.m.X;
  k.m.X = on(sh.uOf(x), y);
  k.m.st = S(0x0a0a0b, M_PLAIN, .8f);
  k.m.box({0, 0, .001f}, {.085f, .026f, .002f});
  k.m.st = handleF;
  k.m.roundBox({-.004f, .008f, .014f}, {.078f, .011f, .009f}, .006f);
  k.m.st = chrome;
  k.m.cyl({.105f, .006f, 0}, {.105f, .006f, .005f}, .010f, .009f, 8);
  k.m.X = K;
}

void CarBuild::strip(Pen &k, float xa, float xb, float y, float h, float off, Finish f) {
  k.m.st = f;
  if (!hi) {
    k.grid({xa, xb}, {y - h * .5f, y + h * .5f}, [&](float x, float w) { return sh.side(x, w, off); });
    return;
  }
  k.grid(cuts(xa, xb, .22f), {0, 1, 2, 3}, [&](float x, float t) {
    static const float yy[] = {-.5f, -.36f, .36f, .5f}, oo[] = {.001f, 1, 1, .001f};
    float a = clampf(t, 0, 3);
    int i = std::min(2, (int)a);
    a -= i;
    return sh.side(x, y + h * lerp(yy[i], yy[i + 1], a), off * lerp(oo[i], oo[i + 1], a));
  });
}

// ---- lid, cowl and deck ----
float CarBuild::edgeX(bool rear, float z) const {
  int a = 0, b = 0;
  for (int i = 0; i <= BodySkin::N / 2; i++) {
    int k = rear ? BodySkin::N - i : i;
    vec2 r = sh.lip(sh.L * k / BodySkin::N, sh.over(sh.L * k / BodySkin::N));
    if (r.y >= z) {
      b = i;
      break;
    }
    a = i;
  }
  vec2 r0 = lipAt(rear, a), r1 = lipAt(rear, b);
  return lerp(r0.x, r1.x, sat((z - r0.y) / std::max(1e-5f, r1.y - r0.y)));
}

vec2 CarBuild::lipAt(bool rear, int i) const {
  float u = sh.L * (rear ? BodySkin::N - i : i) / BodySkin::N;
  return sh.lip(u, sh.over(u));
}

float CarBuild::lidZ(float x) const {
  float u = sh.uOf(x);
  for (int i = 0; i < 3; i++) u += (sh.lip(u, sh.over(u)).x - x);
  return sh.lip(u, sh.over(u)).y;
}

std::function<vec3(float, float)> CarBuild::lid(bool rear, float xCorner, float xBase, float bow, float g) const {
  std::vector<vec2> e;
  float zc = lidZ(xCorner) - g;
  for (int i = 0; i <= 24; i++) {
    float z = zc * i / 24;
    e.push_back({z, edgeX(rear, z) + (rear ? g : -g)});
  }
  return [this, e, zc, xBase, bow, g](float a, float b) {
    float t = fabsf(b), xf = spl(e, t * zc), xw = xBase + bow * (1 - powf(t, 2.4f)), xs = lerp(e.back().y, xBase, a), x = lerp(xf, xw, a);
    return sh.top(x, b * (lidZ(xs) - g));
  };
}

void CarBuild::glasshouse(const std::vector<Win> &win, float h1, float h2, Finish frame, Finish pillar, bool rearScreen, float roofBack) {
  if (!hi) pane = S(lerp(rgb(0x10161a), seatF.col, .26f), M_METAL, .07f, 0, .30f);  // from afar the panes are solid and carry a hint of the seats
  const float seal = .012f;
  auto G = [&](float s, float h, float in_) {
    vec3 p = sh.G(s, h);
    p.z -= in_;
    return p;
  };
  const Cuts top = lin(h2, 1, hi ? 4 : 1);
  Cuts all = lin(0, h2, n(8));
  all.insert(all.end(), top.begin() + 1, top.end());  // neighbours share their rows, or daylight shows between them
  auto strip2 = [&](Pen &k, Ln a, Ln b, const Cuts &H, int nx, float in_ = 0, int rim = 0) {
    k.grid(lin(0, 1, nx), H, [&, in_](float t, float h) { return G(lerp(at(a, h), at(b, h), t), h, in_); }, rim);
  };
  auto sheet = [&](Pen &k, Ln a, Ln b, float ga, float gb, float h0, float h3, int nx, int ny, float in_ = 0, int rim = 0) {
    k.grid(
        lin(0, 1, nx), lin(h0, h3, ny),
        [&, in_](float t, float h) {
          float l = sh.len0(h);
          return G(lerp(at(a, h) + ga / l, at(b, h) - gb / l, t), h, in_);
        },
        rim);
  };
  const Ln s0{0, 0, 0}, s1{1, 0, 0}, wf = win[0].f, wr = win.back().r;
  const int nr = std::max(n(5), (int)((at(s1, 0) - at(wr, 0)) * sh.len0(0) / step)), nm = std::max(n(8), (int)(sh.len0(.5f) / step));
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    strip2(k, s0, wf, all, hi ? 4 : 1);
    strip2(k, wr, s1, all, nr);
    strip2(k, wf, wr, top, nm);
    for (size_t i = 0; i + 1 < win.size(); i++) {
      k.m.st = pillar;
      sheet(k, win[i].r, win[i + 1].f, 0, 0, 0, h2, 1, n(6));
    }
    if (!hi) return;
    k.m.st = trim;
    k.grid(cuts(0, 1, .06f), {0, 1, 2}, [&](float s, float v) {
      vec3 p = sh.G(s, 1);
      return p + vec3{0, .005f - .012f * v + (v == 1 ? .004f : 0), v == 1 ? .004f : v > 1 ? .003f : -.004f};
    });
    k.in = true;
    k.m.st = S(inner.col * 1.05f, M_CLOTH, .9f);
    strip2(k, s0, wf, lin(0, .97f, 6), 2, .024f);
    strip2(k, wr, s1, lin(0, .97f, 6), 3, .024f);
    for (size_t i = 0; i + 1 < win.size(); i++) sheet(k, win[i].r, win[i + 1].f, -.012f, -.012f, 0, .97f, 1, 4, .030f);
    k.in = false;
  });
  for (auto &w : win) {
    Mesh &L = w.door < 0 ? o.body : o.part[w.door ? VP_DOOR_RL : VP_DOOR_FL], &R = w.door < 0 ? o.body : o.part[w.door ? VP_DOOR_RR : VP_DOOR_FR];
    pair(L, R, [&](Pen &k) {
      k.m.st = frame;
      sheet(k, w.f, w.r, 0, 0, h1, h2, n(6), 1, -.002f, hi ? 4 : 0);
      if (!hi) return;
      k.m.st = rubber;
      Ln f0 = w.f, r0 = w.r;
      auto edge = [&](Ln a, float d0, float d1, float hb) {
        k.grid(
            {0, 1}, lin(0, hb, 5),
            [&](float t, float h) {
              float l = sh.len0(h);
              return G(at(a, h) + lerp(d0, d1, t) / l, h, -.003f);
            },
            d1 > 0 ? 2 : 1, nullptr, .018f);
      };
      edge(f0, 0, seal * 1.6f, h1);
      edge(r0, -seal * 1.6f, 0, h1);
      sheet(k, f0, r0, 0, 0, 0, .035f, 5, 1, -.004f, 8);
      for (int e = 0; e < 2; e++) {
        Ln a = e ? w.r : w.f;
        float sg = e ? -1.f : 1.f, rr = .055f;
        vec3 c = G(at(a, h1) + sg * seal * 1.5f / sh.len0(h1), h1, -.002f);
        std::vector<vec3> ar;
        float H = sh.G(.5f, 1).y - sh.G(.5f, 0).y;
        for (int i = 0; i <= 5; i++) {
          float t = PI / 2 * i / 5, dx = rr * (1 - cosf(t)), dy = rr * (1 - sinf(t)), h = h1 - dy / H;
          ar.push_back(G(at(a, h) + sg * (seal * 1.5f + dx) / sh.len0(h), h, -.002f));
        }
        uint32_t b = k.m.vert(c, {0, 0, 1}, {0, 0});
        for (auto &p : ar) k.m.vert(p, {0, 0, 1}, {0, 0});
        for (int i = 0; i < 5; i++) {
          if (e)
            k.m.tri(b, b + 2 + i, b + 1 + i);
          else
            k.m.tri(b, b + 1 + i, b + 2 + i);
        }
      }
    });
    Mesh &gl = w.door < 0 ? o.pane[VP_GLASS_L] : o.dpane[w.door ? 2 : 0], &gr = w.door < 0 ? o.pane[VP_GLASS_RT] : o.dpane[w.door ? 3 : 1];
    pair(gl, gr, [&](Pen &k) {
      k.m.st = pane;
      sheet(k, w.f, w.r, 0, 0, 0, h1 + .01f, hi ? 5 : 1, hi ? 3 : 1, hi ? .010f : .003f);
    });
  }
  screen(false, o.body, o.pane[VP_GLASS_F]);
  if (rearScreen) screen(true, o.body, o.pane[VP_GLASS_R]);
  Pen r(&o.body);
  r.m.st = paint;
  r.hy = 0;
  r.grid(lin(0, roofBack, std::max(n(8), (int)(sh.len0(1) / step))), lin(-1, 1, n(12)), [&](float s, float b) { return sh.roof(s, b); });
}

void CarBuild::screen(bool rear, Mesh &d, Mesh &gl, float h0, float mx, float my0, float my1) {
  const int rows_ = hi && h0 == 0 ? 9 : n(5);
  auto P = [&](float b, float h) { return sh.screen(rear, b, lerp(h0, 1, h)); };
  Cuts U{-1, -1 + mx}, V{0, my0};
  for (int i = 1, k = n(12); i <= k; i++) U.push_back(lerp(-1 + mx, 1 - mx, (float)i / k));
  U.push_back(1);
  for (int i = 1; i <= rows_; i++) V.push_back(lerp(my0, 1 - my1, (float)i / rows_));
  V.push_back(1);
  int nu = (int)U.size() - 2, nv = (int)V.size() - 2;
  auto mid = [=](int i, int j) { return i > 0 && i < nu && j > 0 && j < nv; };
  Pen k(&d);
  k.m.st = S(0x0b0c0d, M_PLAIN, .22f);
  k.grid(U, V, P, 0, mid);
  Pen g(&gl);
  g.m.st = pane;
  g.grid(U, V, P, 0, [=](int i, int j) { return !mid(i, j); });
}

// ---- lamps ----
void CarBuild::headlamp(float t0, float t1, float w0, float w1, float dep, std::initializer_list<Bulb> bulbs, float amber0, float amber1, Finish house) {
  vec3 c{};
  int nb = 0;
  for (auto &b : bulbs) {
    c += F(b.t, b.w, .02f);
    nb++;
  }
  o.head = c / (float)nb;
  pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
    auto f = [&](float t, float w, float dp) { return F(t, w, dp); };
    if (!hi) {
      k.m.st = S(0xaab4ba, M_METAL, .10f, 0, .55f);
      k.grid(lin(t0, t1, 3), {w0, w1}, [&](float t, float w) { return F(t, w); });
      if (amber1 > amber0) {
        k.m.st = S(0xd87a1c, M_PLAIN, .2f);
        k.grid(lin(amber0, amber1, 1), {w0, w1}, [&](float t, float w) { return F(t, w, -.004f); });
      }
      return;
    }
    k.m.st = house;
    k.recess(t0, t1, w0, w1, dep, f, 6);
    for (auto &b : bulbs) {
      vec3 p = F(b.t, b.w, .012f);
      float r = b.r;
      k.m.st = S(0xf2f4f6, M_METAL, .14f, 0, .55f);
      k.turn(p - vec3{dep * .9f, 0, 0}, {1, 0, 0}, {{r * .16f, 0}, {r * .45f, dep * .12f}, {r * .75f, dep * .38f}, {r, dep * .86f}, {r * 1.06f, dep * .88f}},
             16);
      k.m.st = S(0xf2f4f6, M_PLAIN, .08f);
      k.m.ball(p - vec3{dep * .62f, 0, 0}, {.018f, .013f, .013f}, 8, 5);
    }
    if (amber1 > amber0) {
      k.m.st = S(0xd9791a, M_PLAIN, .16f);
      k.grid(lin(amber0, amber1, 5), lin(w0, w1, 1), [&](float t, float w) { return F(t, w, .006f); });
    }
  });
  if (hi)
    pair(o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], [&](Pen &k) {
      k.m.st = S(0xc8d2d6, M_PANE, .05f, 0, .02f);
      k.grid(lin(t0, t1, 10), lin(w0, w1, 2), [&](float t, float w) { return F(t, w, .001f + .0016f * sinf(t * 120)); });
    });
  pair(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], [&](Pen &k) {
    k.m.st = S(0xfff3dc, M_GLOW, .5f, .55f);
    for (auto &b : bulbs) {
      vec3 p = F(b.t, b.w, .004f);
      k.turn(p, {1, 0, 0}, {{b.r * .92f, 0}, {.0001f, .004f}}, 12);
    }
  });
  if (amber1 > amber0)
    pair(o.lit[LT_IND_L], o.lit[LT_IND_R], [&](Pen &k) {
      k.m.st = S(0xff9a1e, M_GLOW, .5f, .35f);
      k.grid(lin(amber0, amber1, 3), {w0 + .01f, w1 - .01f}, [&](float t, float w) { return F(t, w, -.005f); });
    });
}

void CarBuild::taillamp(float t0, float t1, float w0, float w1, int c, float ribs, bool low) {
  static const unsigned base[] = {0x8e0d14, 0xc46a12, 0xc9ced0};
  if (c == 0) o.tail = B((t0 + t1) * .5f, (w0 + w1) * .5f, 0);
  auto rib = [=](float t) { return ribs > 0 ? .0012f * sinf(t * ribs * 4) : 0; };
  both(o.body, [&](Pen &k) {
    k.m.st = S(base[c], M_PLAIN, .10f);
    if (hi) {
      k.grid(cuts(t0, t1, .022f), lin(w0, w1, 2), [&](float t, float w) { return B(t, w, .004f + rib(t)); });
      k.m.st = S(0x2a0608, M_PLAIN, .5f);
      k.recess(t0, t1, w0, w1, .02f, [&](float t, float w, float dp) { return B(t, w, dp); }, 3, false);
    } else
      k.grid({t0, (t0 + t1) / 2, t1}, {w0, w1}, [&](float t, float w) { return B(t, w); });
  });
  auto lit = [&](Mesh &l, Mesh &r, unsigned col, float e, float off, float sh_) {
    pair(l, r, [&](Pen &k) {
      k.m.st = S(col, M_GLOW, .5f, e);
      float mt = (t1 - t0) * sh_, mw = (w1 - w0) * sh_;
      k.grid(lin(t0 + mt, t1 - mt, 4), {w0 + mw, w1 - mw}, [&](float t, float w) { return B(t, w, -off); });
    });
  };
  if (c == 0) {
    if (low) lit(o.lit[LT_TAIL], o.lit[LT_TAIL], 0xa80f12, .0f, .004f, .04f);
    lit(o.lit[LT_BRAKE], o.lit[LT_BRAKE], 0xff2214, .28f, .006f, .06f);
  } else if (c == 1)
    lit(o.lit[LT_IND_L], o.lit[LT_IND_R], 0xff9a1e, .30f, .006f, .05f);
  else
    lit(o.lit[LT_REV], o.lit[LT_REV], 0xf4f8ff, .25f, .006f, .05f);
}

void CarBuild::bumper(bool rear, float yb, float yt, float holeT, float h0, float h1, Finish f, float lipOut) {
  const CarDef &c = sh.d;
  Mesh &d = o.part[rear ? VP_BUMP_R : VP_BUMP_F];
  float ax = rear ? c.axR : c.axF, L = sh.L, xe = ax + (rear ? -c.ra : c.ra), te = rear ? L - sh.uOf(xe) : sh.uOf(xe), tc = te * .72f;
  auto P = [&, rear](float t, float w, float dep) {
    if (t > tc) {
      float x = archX(w, rear, rear) + (rear ? -.006f : .006f), tt = rear ? L - sh.uOf(x) : sh.uOf(x);
      t = lerp(tc, tt, (t - tc) / (te - tc));
    }
    return rear ? B(t, w, dep - lipOut) : F(t, w, dep - lipOut);
  };
  both(d, [&](Pen &k) {
    k.m.st = f;
    Cuts U = cuts(0, te, step, {holeT, tc}), V = hi ? cuts(yb, yt, .07f, {h0, h1}) : cuts(yb, yt, .2f, {h0, h1});
    k.grid(
        U, V, [&](float t, float w) { return P(t, w, 0); }, 4 | 8 | 2,
        holeT <= 0 ? std::function<bool(int, int)>() : [&](int i, int j) { return U[i] < holeT - .001f && V[j] > h0 - .001f && V[j] < h1 - .001f; }, .05f);
    if (holeT > 0) {
      k.m.st = dark;
      k.recess(0, holeT, h0, h1, .07f, P, hi ? 5 : 2);
      if (hi) {
        k.m.st = trim;
        for (int i = 1; i < 4; i++) {
          float w = lerp(h0, h1, i / 4.f);
          k.grid(cuts(0, holeT, .2f), {w - .004f, w + .004f}, [&](float t, float ww) { return P(t, ww, .02f); });
        }
      }
    }
  });
  o.plateOn[rear] = rear ? VP_BUMP_R : VP_BUMP_F;
}

void CarBuild::chin(bool rear, float y0, float y1, Finish f) {
  float xe = rear ? sh.d.axR - sh.d.ra : sh.d.axF + sh.d.ra, te = (rear ? sh.L - sh.uOf(xe) : sh.uOf(xe)) - .02f;
  both(o.part[rear ? VP_BUMP_R : VP_BUMP_F], [&](Pen &k) {
    k.m.st = f;
    k.grid(cuts(0, te, step), {y0, y1}, [&](float t, float w) {
      float in = .004f + .05f * (y1 - w) / (y1 - y0);
      return rear ? B(t, w, in) : this->F(t, w, in);
    });
  });
}

void CarBuild::bumperStrip(bool rear, float w, float h, float off, Finish f, float t0) {
  if (!hi) return;
  float xe = rear ? sh.d.axR - sh.d.ra : sh.d.axF + sh.d.ra, te = (rear ? sh.L - sh.uOf(xe) : sh.uOf(xe)) - .05f;
  both(o.part[rear ? VP_BUMP_R : VP_BUMP_F], [&](Pen &k) {
    k.m.st = f;
    k.grid(cuts(t0, te, .16f), {0, 1, 2, 3}, [&](float t, float v) {
      static const float yy[] = {-.5f, -.34f, .34f, .5f}, oo[] = {.006f, 1, 1, .006f};
      int i = std::min(2, (int)clampf(v, 0, 3));
      float a = v - i, z = .010f + off * lerp(oo[i], oo[i + 1], a), y = w + h * lerp(yy[i], yy[i + 1], a);
      return rear ? B(t, y, -z) : this->F(t, y, -z);
    });
  });
}

void CarBuild::fascia(Mesh &d, bool rear, float t0, float t1, float w0, std::vector<vec4> holes, Finish f, bool top) {
  std::vector<float> ue, we;
  for (auto &h : holes) {
    ue.push_back(h.x);
    ue.push_back(h.y);
    we.push_back(h.z);
    we.push_back(h.w);
  }
  auto mk = [&](float a, float b, float st, std::vector<float> &e) {
    std::sort(e.begin(), e.end());
    Cuts r{a};
    float at = a;
    e.push_back(b);
    for (float x : e)
      if (x > at + .002f && x <= b) {
        int m = std::max(1, (int)((x - at) / st + .5f));
        for (int i = 1; i <= m; i++) r.push_back(lerp(at, x, (float)i / m));
        at = x;
      }
    return r;
  };
  both(d, [&](Pen &k) {
    float um = rear ? sh.L - t0 : t0, y1 = sh.sh(um) - sh.d.rs, ex = PI / 2 * sh.d.rs;
    Cuts U = mk(t0, t1, step, ue), V = mk(w0, y1, hi ? .06f : .2f, we);
    float wm = w0;
    for (auto &h : holes) wm = std::max(wm, h.w);
    if (top)
      for (float a : hi ? Cuts{.33f, .66f, 1, 2} : Cuts{1, 2}) V.push_back(y1 + a);
    auto P = [&](float t, float w) {
      float u = rear ? sh.L - t : t, yy = sh.sh(u) - sh.d.rs;
      if (w > y1) {
        float a = w - y1;
        w = a <= 1 ? yy + ex * a : lerp(yy + ex, sh.wTop(u), a - 1);
      } else if (w > wm)
        w = wm + (w - wm) * (yy - wm) / (y1 - wm);
      return sh.tub(u, w);
    };
    std::vector<vec4> H(holes);
    k.m.st = f;
    k.grid(U, V, P, top ? 8 : 0, [&](int i, int j) {
      float a = (U[i] + U[i + 1]) / 2, b = (V[j] + V[j + 1]) / 2;
      for (auto &h : H)
        if (a > h.x && a < h.y && b > h.z && b < h.w) return true;
      return false;
    });
  });
}

void CarBuild::grille(float t0, float t1, float w0, float w1, int style, int nb, Finish bar, float dep) {
  both(o.body, [&](Pen &k) {
    k.m.st = dark;
    k.recess(t0, t1, w0, w1, dep, [&](float t, float w, float dp) { return F(t, w, dp); }, hi ? 3 : 1);
    if (!hi) {
      k.m.st = S(bar.col * .5f, bar.mat, bar.rough, 0, bar.param);
      k.grid({t0, t1}, {lerp(w0, w1, .35f), lerp(w0, w1, .65f)}, [&](float t, float w) { return F(t, w, .012f); });
      return;
    }
    k.m.st = bar;
    int nh = style == 2 ? 0 : style == 1 ? nb / 2 : nb, nv = style == 0 ? 0 : style == 2 ? nb : style == 1 ? nb : nb * 2;
    for (int i = 1; i <= nh; i++) {
      float w = lerp(w0, w1, i / (nh + 1.f)), h = .0035f;
      k.grid(lin(t0, t1, 3), {0, 1, 2}, [&](float t, float a) { return F(t, w + (a - 1) * h, a == 1 ? .008f : .016f); });
    }
    for (int i = 0; i < nv; i++) {
      float t = lerp(t0, t1, (i + .5f) / nv), h = .0035f;
      k.grid({0, 1, 2}, {w0, w1}, [&](float a, float w) { return F(t + (a - 1) * h, w, a == 1 ? .007f : .016f); });
    }
  });
}

void CarBuild::surround(Mesh &d, bool rear, float t0, float t1, float w0, float w1, float b, Finish f, float off) {
  if (hi)
    both(d, [&](Pen &k) {
      k.m.st = f;
      auto P = [&](float t, float w, float o_) { return rear ? B(t, w, -o_) : F(t, w, -o_); };
      for (int e = 0; e < 4; e++) {
        if (e == 2 && t0 <= 0) continue;
        bool h = e < 2;
        float a = e == 0 ? w0 - b : e == 1 ? w1 : e == 2 ? t0 - b : t1;
        k.grid(h ? lin(std::max(0.f, t0 - b), t1 + b, 6) : Cuts{0, .5f, 1}, h ? Cuts{0, .5f, 1} : lin(w0 - b, w1 + b, 2), [&](float u, float v) {
          float c = h ? v : u, z = off * (1 - 4 * (c - .5f) * (c - .5f)) + .001f;
          return h ? P(u, a + b * c, z) : P(a + b * c, v, z);
        });
      }
    });
}

// ---- trim, glass, inside ----
void CarBuild::mirrors(float x, float y, Finish f, vec3 h, bool arm) {
  pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) {
    vec3 p = sh.side(x, sh.sh(sh.uOf(x)) - .02f), c{x + .015f, y, p.z + h.z + .055f};
    if (!hi) {
      k.m.st = f;
      k.m.box(c, h * .9f, 0);
      return;
    }
    k.m.st = trim;
    if (arm) {
      for (float d : {-.8f, .8f}) k.m.cyl(p + vec3{0, .02f, 0}, c + vec3{0, h.y * d, -h.z * .5f}, .012f, .012f, 6);
    } else
      k.m.cyl(p + vec3{.01f, .02f, -.03f}, c - vec3{0, h.y * .5f, h.z * .5f}, .034f, .026f, 8);
    k.m.st = f;
    Ring r[] = {{c + vec3{-h.x, 0, 0}, {0, 0, h.z * .94f}, {0, h.y * .94f, 0}, f.col, f.mat, f.rough},
                {c + vec3{-h.x * .6f, 0, 0}, {0, 0, h.z}, {0, h.y, 0}, f.col, f.mat, f.rough},
                {c + vec3{h.x * .3f, 0, -.004f}, {0, 0, h.z * .88f}, {0, h.y * .88f, 0}, f.col, f.mat, f.rough},
                {c + vec3{h.x, 0, -.012f}, {0, 0, h.z * .45f}, {0, h.y * .5f, 0}, f.col, f.mat, f.rough}};
    k.m.loft(r, 4, 16, true, .72f);
    k.m.st = S(0x9fb0bc, M_METAL, .03f, 0, 1);
    k.turnFlat(c - vec3{h.x + .002f, 0, 0}, {0, 0, h.z * .82f}, {0, h.y * .82f, 0});
  });
}

void CarBuild::wipers(float x, float len_, float y) {
  if (!hi) return;
  Pen k(&o.body);
  k.m.st = rubber;
  for (float z : {-.52f, .06f}) {
    vec3 a = sh.screen(false, z / .80f, .01f), b = sh.screen(false, (z + len_ * .95f) / .80f, .10f);
    a.x += .03f;
    vec3 e = norm(cross(b - a, sh.screen(false, 0, .3f) - sh.screen(false, 0, .1f)));
    if (e.x < 0) e = -e;
    a += e * .016f;
    b += e * .016f;
    k.bar(a, b, .005f, .006f, e);
    vec3 p{x + .05f, y, z + .05f};
    k.bar(p, lerp(a, b, .5f) + e * .012f, .007f, .004f);
    k.m.cyl(p - vec3{0, .02f, 0}, p + vec3{0, .008f, 0}, .014f, .012f, 8);
  }
}

void CarBuild::seat(Mesh &d, vec3 hip, float w, Finish f, float rec, float hb, bool rest) {
  MB m(&d);
  m.st = f;
  m.roundBox({hip.x + .13f, hip.y - .15f, hip.z}, {.27f, .085f, w}, .05f);
  mat4 X = mTrans({hip.x - .16f, hip.y - .12f, hip.z}) * mQuat(qaxis({0, 0, 1}, rec));
  m.X = X;
  m.roundBox({0, hb, 0}, {.07f, hb, w}, .05f);
  m.st = S(f.col * .82f, f.mat, f.rough);
  m.roundBox({.05f, hb * .95f, w * .82f}, {.055f, hb * .8f, w * .17f}, .035f);
  m.roundBox({.05f, hb * .95f, -w * .82f}, {.055f, hb * .8f, w * .17f}, .035f);
  if (rest) {
    m.st = f;
    m.roundBox({.0f, 2 * hb + .115f, 0}, {.045f, .085f, .125f}, .035f);
    m.st = chrome;
    for (float z : {-.05f, .05f}) m.cyl({0, 2 * hb - .02f, z}, {0, 2 * hb + .06f, z}, .006f, .006f, 6, false);
  }
  m.X = mat4();
}

void CarBuild::bench(Mesh &d, vec3 hip, float w, Finish f, float rec, float hb) {
  MB m(&d);
  m.st = f;
  m.roundBox({hip.x + .14f, hip.y - .16f, hip.z}, {.27f, .10f, w}, .05f);
  m.X = mTrans({hip.x - .15f, hip.y - .12f, hip.z}) * mQuat(qaxis({0, 0, 1}, rec));
  m.roundBox({0, hb, 0}, {.08f, hb, w}, .05f);
  for (float z : {-.36f, .36f})
    if (w > .5f) m.roundBox({0, 2 * hb + .05f, z}, {.045f, .06f, .12f}, .03f);
  m.X = mat4();
}

vec3 CarBuild::keepIn(vec3 p) const {
  float s0 = clampf((sh.d.A[0].x - p.x) / sh.len0(0), 0, 1), yb = sh.G(s0, 0).y;
  if (p.y <= yb) return p;
  float h = 0;
  while (h < .95f && sh.G(0, h).y < p.y) h += .05f;
  float xa = bez(sh.d.A, h).x - .07f + sh.d.bowF * .8f * (1 - powf(sat(fabsf(p.z) / sh.d.roofW), 2.4f));
  p.x = std::min(p.x, xa);
  float zm = sh.G(clampf(sh.sX(p.x, p.x, h), 0, 1), h).z - .05f;
  p.z = clampf(p.z, -zm, zm);
  return p;
}

void CarBuild::cockpit(float x1, float x0, float yd, float zw, Finish f, float yf, bool consoleOn) {
  if (!hi) return;
  vec3 st = s.seat;
  o.floorY = yf;
  o.roofY = sh.roof(.4f, st.z / sh.d.roofW).y - .04f;
  Pen k(&o.body);
  k.in = true;
  Finish fd = S(f.col * .62f, M_PLAIN, .75f), top = S(f.col * .42f, M_PLAIN, .85f);
  vec3 h = o.helm;
  float xd = h.x + .17f;
  auto dash = [&](float z, float t) {
    static const vec2 pr[] = {{1, .0f}, {.62f, .02f}, {.12f, .028f}, {0, -.005f}, {.03f, -.10f}, {.10f, -.12f}, {.14f, -.26f}, {.34f, -.34f}, {.5f, -.42f}};
    float a = clampf(t, 0, 8);
    int i = std::min(7, (int)a);
    vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (a - i);
    float cv = .05f * (z / zw) * (z / zw);
    return keepIn({lerp(xd, x1, p.x) + (p.x < .9f ? cv : 0), yd + p.y, z});
  };
  k.in = false;
  k.m.st = top;
  k.grid(lin(-zw, zw, 8), {0, 1, 2, 3}, dash);
  k.grid(lin(-1, 1, 10), {0, 1}, [&](float q_, float v) {
    return v == 0 ? dash(q_ * zw, 0) : sh.screen(false, q_ * .985f, .015f) - vec3{.014f, 0, 0};
  });  // shelf up to the foot of the windscreen
  k.m.st = fd;
  k.grid(lin(-zw, zw, 8), {3, 4, 5, 6, 7, 8}, dash);
  k.m.st = top;
  k.m.roundBox({h.x + .19f, yd + .005f, st.z}, {.10f, .055f, .20f}, .035f);
  flag(k.m, mTrans({h.x + .098f, yd + .002f, st.z}) * mQuat(qbasis({0, 0, 1}, norm(vec3{.25f, 1, 0}))), .30f, .085f, CarSigns::dials, .05f);
  float zr = st.z < -.1f ? 0.f : -.2f;
  flag(k.m, mTrans(dash(zr, 3.6f) - vec3{.012f, .055f, 0}) * mQuat(qbasis({0, 0, 1}, norm(vec3{-.1f, 1, 0}))), .22f, .15f, CarSigns::radio, .04f);
  k.m.st = S(0x101112, M_PLAIN, .6f);
  for (float z : {-zw * .9f, zr - .19f, zr + .19f, zw * .9f}) k.m.box(dash(z, 3.4f) - vec3{.006f, 0, 0}, {.006f, .03f, .06f});
  k.m.st = S(f.col * .5f, M_PLAIN, .8f);
  k.m.cyl(h, h + norm(vec3{cosf(o.helmTilt), -sinf(o.helmTilt), 0}) * .30f, .035f, .045f, 10);
  for (float q_ : {-1.f, 1.f}) k.bar(h + vec3{.07f, -.02f, q_ * .03f}, h + vec3{.05f, .0f, q_ * .15f}, .007f, .007f);
  k.m.st = S(f.col * .35f, M_CLOTH, .95f);
  k.m.bbox({x0, yf - .02f, -zw}, {x1 - .1f, yf, zw});
  k.m.st = dark;
  k.m.bbox({x1 - .14f, yf, -zw}, {x1 - .1f, yd - .02f, zw});
  if (consoleOn) {
    k.m.st = fd;
    k.m.roundBox({h.x - .18f, yf + .10f, 0}, {.42f, .11f, .10f}, .03f);
    k.m.st = rubber;
    k.m.cyl({h.x - .02f, yf + .2f, 0}, {h.x - .05f, yf + .33f, 0}, .009f, .007f, 6);
    k.m.ball({h.x - .05f, yf + .345f, 0}, {.02f, .024f, .02f}, 8, 6);
  }
  k.m.st = rubber;
  for (float z : {st.z - .10f, st.z + .06f}) k.m.box({h.x + .26f, yf + .10f, z}, {.012f, .045f, .035f});
  k.m.st = S(0x8d8a80, M_CLOTH, .95f);
  k.grid(lin(.02f, .98f, 6), lin(-.94f, .94f, 6), [&](float s_, float b) {
    vec3 p = sh.roof(s_, b);
    p.y -= .028f;
    return p;
  });
  k.m.st = rubber;
  vec3 rv = sh.screen(false, 0, .88f);
  k.m.roundBox({rv.x - .07f, rv.y - .035f, 0}, {.012f, .032f, .11f}, .01f);
  k.m.st = S(0x9fb0bc, M_METAL, .03f, 0, 1);
  k.m.box({rv.x - .083f, rv.y - .035f, 0}, {.002f, .026f, .10f});
  k.m.st = S(0x7d7a72, M_PLAIN, .9f);
  for (float q_ : {-1.f, 1.f}) {
    vec3 v = sh.screen(false, q_ * .48f, .90f);
    k.m.box({v.x - .09f, v.y - .012f, v.z}, {.075f, .006f, .20f});
  }
}

void CarBuild::underside(float yp, float xh, float xt, float w) {
  MB m(&o.body);
  m.st = pan;
  const CarDef &c = sh.d;
  float xa = c.axF - c.ra - .02f, xb = c.axR + c.ra + .02f, zi = s.track - s.wheelW * .5f - .13f;
  m.bbox({xb, yp, -w}, {xa, yp + .04f, w});
  m.bbox({xa, yp + .02f, -zi}, {xh, yp + .06f, zi});
  m.bbox({xt, yp + .06f, -zi}, {xb, yp + .10f, zi});
  m.box({(xt + c.axR - c.ra) * .5f, yp + .12f, 0}, {(c.axR - c.ra - xt) * .5f, .10f, w * .85f});
  if (!hi) return;
  m.st = S(0x2a2826, M_METAL, .6f, 0, .3f);
  m.cyl({c.axR, c.wy, -s.track + .1f}, {c.axR, c.wy, s.track - .1f}, .045f, .045f, 8);
  m.ball({c.axR, c.wy, 0}, {.13f, .12f, .15f}, 10, 6);
  m.cyl({c.axF, c.wy, -s.track + .1f}, {c.axF, c.wy, s.track - .1f}, .035f, .035f, 8);
  m.cyl({c.axR + .1f, c.wy + .02f, 0}, {c.axF - .3f, yp + .08f, 0}, .04f, .04f, 8);
  m.st = S(0x4a4238, M_METAL, .55f, 0, .35f);
  m.cyl({c.axF - .4f, yp - .01f, .22f}, {c.axR + .5f, yp - .01f, .22f}, .028f, .028f, 8);
  m.roundBox({c.axR + .75f, yp - .01f, .25f}, {.30f, .055f, .11f}, .04f);
}

void CarBuild::exhaust(float x, float y, float z, float r, float L, bool two) {
  if (!hi) return;
  for (float q_ : {1.f, -1.f}) {
    if (q_ < 0 && !two) break;
    Pen k(&o.part[VP_BUMP_R]);
    k.m.st = S(0x9a948a, M_METAL, .30f, 0, .8f);
    k.turn({x, y, z * q_}, {1, 0, 0}, {{r * .8f, L}, {r * .86f, .02f}, {r * .86f, 0}, {r, 0}, {r, L}}, 12);
    k.m.st = dark;
    k.m.cyl({x + .04f, y, z * q_}, {x + .05f, y, z * q_}, r * .85f, r * .85f, 10);
  }
}

void CarBuild::antenna(vec3 p, float L, vec3 lean) {
  if (!hi) return;
  MB m(&o.body);
  m.st = rubber;
  m.cyl(p, p + vec3{0, .02f, 0}, .012f, .008f, 8);
  m.st = chrome;
  m.cyl(p, p + norm(lean) * L, .0025f, .0015f, 5);
}

void CarBuild::engineBay(float x0, float x1, float w, float y0, float yt, int cyl, unsigned cover) {
  if (!hi) return;
  MB m(&o.guts);
  m.st = pan;
  m.bbox({x0, y0, -w}, {x1, y0 + .02f, w});
  m.bbox({x0 - .01f, y0, -w}, {x0 + .01f, yt, w});
  m.st = S(paint.col * .35f, M_PLAIN, .7f);
  for (float q_ : {-1.f, 1.f}) {
    m.bbox({x0, y0, q_ * w - .01f}, {x1, yt - .03f, q_ * w + .01f});
    m.cyl({(x0 + x1) * .5f, y0, q_ * (w - .08f)}, {(x0 + x1) * .5f - .03f, yt - .05f, q_ * (w - .11f)}, .09f, .07f, 12);
  }
  float xc = lerp(x0, x1, .45f), L = std::min(.62f, (x1 - x0) * .62f);
  m.st = S(0x3a3c3e, M_METAL, .5f, 0, .4f);
  m.roundBox({xc, y0 + .20f, 0}, {L * .5f, .18f, .26f}, .04f);
  m.st = S(cover, M_METAL, .35f, 0, .2f);
  for (float q_ : {-1.f, 1.f}) {
    m.roundBox({xc, y0 + .42f, q_ * .19f}, {L * .48f, .045f, .075f}, .02f);
    for (int i = 0; i < cyl / 2; i++) {
      float x = lerp(xc - L * .4f, xc + L * .4f, (i + .5f) / (cyl / 2));
      m.st = S(0x9a5a22, M_PLAIN, .6f);
      m.cyl({x, y0 + .44f, q_ * .27f}, {x + .02f, y0 + .52f, q_ * .10f}, .008f, .008f, 6);
      m.st = S(0x5a4a3c, M_METAL, .6f, 0, .4f);
      m.cyl({x, y0 + .30f, q_ * .27f}, {x, y0 + .20f, q_ * .36f}, .022f, .026f, 8);
    }
    m.st = S(cover, M_METAL, .35f, 0, .2f);
  }
  m.st = S(0x141516, M_PLAIN, .5f);
  m.cyl({xc, y0 + .47f, 0}, {xc, std::min(yt - .02f, y0 + .55f), 0}, .17f, .17f, 20);
  m.st = chrome;
  m.cyl({xc, std::min(yt - .02f, y0 + .55f), 0}, {xc, std::min(yt - .015f, y0 + .56f), 0}, .13f, .02f, 16);
  m.st = S(0x1a1a1c, M_PLAIN, .6f);
  m.roundBox({x0 + .28f, y0 + .40f, w - .2f}, {.12f, .10f, .09f}, .015f);
  m.st = S(0xb02018, M_PLAIN, .5f);
  m.box({x0 + .22f, y0 + .515f, w - .2f}, {.02f, .012f, .02f});
  m.st = S(0xd8dcd0, M_PLAIN, .4f);
  m.roundBox({x0 + .22f, y0 + .42f, -w + .18f}, {.10f, .09f, .08f}, .02f);
  m.st = S(0x1c1d1e, M_PLAIN, .7f);
  m.box({x1 - .10f, y0 + .24f, 0}, {.03f, .22f, w * .8f});
  m.st = S(0x0c0c0d, M_PLAIN, .7f);
  m.tube({{x1 - .12f, y0 + .42f, .2f}, {xc + L * .55f, y0 + .46f, .16f}, {xc + L * .4f, y0 + .44f, .08f}}, .025f, 8);
  m.tube({{x1 - .12f, y0 + .12f, -.22f}, {xc + L * .55f, y0 + .15f, -.18f}}, .025f, 8);
  m.cyl({xc + L * .5f + .06f, y0 + .25f, 0}, {xc + L * .5f + .07f, y0 + .25f, 0}, .17f, .17f, 16);
}

void CarBuild::boot(float x0, float x1, float w, float y0, float yt) {
  if (!hi) return;
  MB m(&o.guts);
  m.st = S(0x25272a, M_CLOTH, .95f);
  m.bbox({x0, y0, -w}, {x1, y0 + .02f, w});
  for (float q_ : {-1.f, 1.f}) m.bbox({x0, y0, q_ * w - .01f}, {x1, yt - .03f, q_ * w + .01f});
  m.bbox({x1 - .02f, y0, -w}, {x1, yt, w});
  m.bbox({x0, y0, -w}, {x0 + .02f, yt - .2f, w});
  m.st = rubber;
  m.cyl({lerp(x0, x1, .5f), y0 + .02f, .3f}, {lerp(x0, x1, .5f), y0 + .16f, .3f}, .30f, .30f, 20);
  m.st = S(0x8f959a, M_METAL, .3f, 0, .8f);
  m.cyl({lerp(x0, x1, .5f), y0 + .16f, .3f}, {lerp(x0, x1, .5f), y0 + .165f, .3f}, .19f, .19f, 16);
  m.st = S(0xa02018, M_PLAIN, .5f);
  m.roundBox({lerp(x0, x1, .4f), y0 + .1f, -.4f}, {.12f, .08f, .16f}, .02f);
}

void CarBuild::silhouette(Mesh &d) {
  const CarDef &c = sh.d;
  both(d, [&](Pen &k) {
    k.m.st = paint;
    k.grid(lin(0, sh.L, 16), {0, 1, 2},
           [&](float u, float v) { return sh.tub(u, v < 1 ? lerp(c.y0 + .06f, sh.sh(u) - c.rs, v) : lerp(sh.sh(u) - c.rs, sh.wTop(u), v - 1)); });
    k.m.st = S(0x12171a, M_METAL, .08f, 0, .5f);
    k.grid({.03f, .5f, .97f}, {0, .9f}, [&](float a, float h) { return sh.G(a, h); });
    k.m.st = dark;
    for (float x : {c.axF, c.axR}) k.m.box({x, c.wy, s.track + .02f}, {s.wheelR * .82f, s.wheelR * .9f, s.wheelW * .5f}, 1 | 2 | 16);
  });
  Pen k(&d);
  k.hy = 0;
  k.m.st = paint;
  k.grid({0, .5f, 1}, {-1, 0, 1}, [&](float a, float b) { return sh.roof(a, b); });
  for (int r = 0; r < 2; r++) {
    k.m.st = S(0x12171a, M_METAL, .08f, 0, .5f);
    k.grid({-1, 0, 1}, {0, 1}, [&](float b, float h) { return sh.screen(r, b, h); });
    if (!hasLid[r]) continue;
    k.m.st = paint;
    auto f = lid(r, r ? -s.half.x + .3f : s.half.x - .34f, r ? c.C[0].x : c.A[0].x, r ? -c.bowR : c.bowF, 0);
    k.grid({0, 1}, {-1, 0, 1}, f);
  }
  extras(d);
}
