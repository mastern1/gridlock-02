#include "paint/canvas.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>

extern const FontFile FONT_FILES[];
extern const int FONT_FILE_N;
float Type::width(const char *s) const {
  float x = 0;
  for (; *s; s++) x += of((uint8_t)*s).adv + pair(s);
  return x;
}

float Type::scale(const char *name) {
  static const std::pair<const char *, float> K[] = {
      {"Anton-Regular", .92f}, {"BarlowCondensed-Black", 1.07f}, {"Cinzel-Bold", .92f},       {"Damion-Regular", .95f},
      {"Rokkitt-Bold", 1.16f}, {"CabinSketch-Bold", 1.12f},      {"Boogaloo-Regular", 1.04f}, {"SofiaSansExtraCondensed-Bold", 1.08f}};
  for (auto &q : K)
    if (!strcmp(q.first, name)) return q.second;
  return 1;
}

void Type::read(FT_Library lib, const FontFile &f) {
  FT_Face face;
  if (FT_New_Memory_Face(lib, f.data, f.size, 0, &face)) {
    fprintf(stderr, "The typeface %s cannot be read.\n", f.name);
    exit(1);
  }
  const float k = scale(f.name) / face->units_per_EM;
  struct To {
    std::vector<Seg> *p;
    float k;
    vec2 at;
    vec2 v(const FT_Vector *q) const { return {q->x * k, q->y * k}; }
  };
  FT_Outline_Funcs fn = {};
  fn.move_to = [](const FT_Vector *a, void *u) {
    To &t = *(To *)u;
    t.at = t.v(a);
    t.p->push_back({'m', t.at, {}, {}});
    return 0;
  };
  fn.line_to = [](const FT_Vector *a, void *u) {
    To &t = *(To *)u;
    t.at = t.v(a);
    t.p->push_back({'l', t.at, {}, {}});
    return 0;
  };
  fn.conic_to = [](const FT_Vector *q, const FT_Vector *a, void *u) {
    To &t = *(To *)u;
    const vec2 m = t.v(q), e = t.v(a);
    t.p->push_back({'c', t.at + (m - t.at) * (2 / 3.f), e + (m - e) * (2 / 3.f), e});
    t.at = e;
    return 0;
  };
  fn.cubic_to = [](const FT_Vector *p, const FT_Vector *q, const FT_Vector *a, void *u) {
    To &t = *(To *)u;
    t.at = t.v(a);
    t.p->push_back({'c', t.v(p), t.v(q), t.at});
    return 0;
  };
  for (int c = 32; c < 127; c++) {
    if (FT_Load_Char(face, (FT_ULong)c, FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP)) continue;
    Letter &o = g[c - 32];
    FT_Outline &l = face->glyph->outline;
    o.adv = face->glyph->metrics.horiAdvance * k;
    if (!l.n_points) continue;
    FT_BBox b;
    FT_Outline_Get_BBox(&l, &b);
    o.x = b.xMin * k;
    o.y = b.yMin * k;
    o.w = (b.xMax - b.xMin) * k;
    o.h = (b.yMax - b.yMin) * k;
    To t{&o.path, k, {}};
    FT_Outline_Decompose(&l, &fn, &t);
  }
  cap = g['H' - 32].y + g['H' - 32].h;
  if (FT_HAS_KERNING(face)) {
    kern.resize(95 * 95);
    for (int a = 0; a < 95; a++)
      for (int b = 0; b < 95; b++) {
        FT_Vector d;
        if (!FT_Get_Kerning(face, FT_Get_Char_Index(face, (FT_ULong)a + 32), FT_Get_Char_Index(face, (FT_ULong)b + 32), FT_KERNING_UNSCALED, &d))
          kern[a * 95 + b] = d.x * k;
      }
  }
  FT_Done_Face(face);
}

const Type &Type::get(const char *name) {
  static const std::vector<Type> all = [] {
    std::vector<Type> v(FONT_FILE_N);
    FT_Library lib;
    if (FT_Init_FreeType(&lib)) {
      fprintf(stderr, "FreeType cannot be started.\n");
      exit(1);
    }
    for (int i = 0; i < FONT_FILE_N; i++) v[i].read(lib, FONT_FILES[i]);
    FT_Done_FreeType(lib);
    return v;
  }();
  for (int i = 0; i < FONT_FILE_N; i++)
    if (!strcmp(FONT_FILES[i].name, name)) return all[i];
  fprintf(stderr, "There is no typeface %s.\n", name);
  exit(1);
}

Canvas::Canvas(int w, int h, uint8_t *px) : W(w), H(h) {
  s = px ? cairo_image_surface_create_for_data(px, CAIRO_FORMAT_ARGB32, w, h, w * 4) : cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h);
  c = cairo_create(s);
  if (cairo_status(c)) {
    fprintf(stderr, "No memory for a picture of %d x %d: %s\n", w, h, cairo_status_to_string(cairo_status(c)));
    exit(1);
  }
  cairo_translate(c, 0, h);
  cairo_scale(c, 1, -1);
  cairo_set_line_width(c, 1);
  cairo_set_miter_limit(c, 10);
  cairo_set_antialias(c, CAIRO_ANTIALIAS_GOOD);
}

Canvas::~Canvas() {
  cairo_destroy(c);
  cairo_surface_destroy(s);
}

std::vector<uint8_t> Canvas::grey() const {
  cairo_surface_flush(s);
  std::vector<uint8_t> o((size_t)W * H);
  const uint8_t *p = cairo_image_surface_get_data(s);
  const int st = cairo_image_surface_get_stride(s);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) o[(size_t)y * W + x] = p[(size_t)y * st + x * 4 + 1];
  return o;
}

void Canvas::round() {
  cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
  cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
}

void Canvas::clip(float x, float y, float w, float h) {
  cairo_new_path(c);
  cairo_rectangle(c, x, y, w, h);
  cairo_clip(c);
}

void Canvas::rect(float x, float y, float w, float h) {
  cairo_new_path(c);
  cairo_rectangle(c, x, y, w, h);
}

void Canvas::oval(float x, float y, float rx, float ry) {
  cairo_new_path(c);
  if (rx <= 0 || ry <= 0) return;
  cairo_matrix_t m;
  cairo_get_matrix(c, &m);
  cairo_translate(c, x, y);
  cairo_scale(c, rx, ry);
  cairo_arc(c, 0, 0, 1, 0, 2 * (double)PI);
  cairo_close_path(c);
  cairo_set_matrix(c, &m);
}

void Canvas::start(float x, float y) {
  cairo_new_path(c);
  cairo_move_to(c, x, y);
}

void Canvas::bend(float qx, float qy, float x, float y) {
  double a, b;
  cairo_get_current_point(c, &a, &b);
  cairo_curve_to(c, a + (qx - a) * 2 / 3, b + (qy - b) * 2 / 3, x + (qx - x) * 2 / 3, y + (qy - y) * 2 / 3, x, y);
}

void Canvas::fillRect(float x, float y, float w, float h) {
  rect(x, y, w, h);
  fill();
}

void Canvas::letter(const Type::Letter &l, float size, float x, float y) {
  if (l.path.empty()) return;
  for (auto &q : l.path)
    if (q.op == 'm') {
      if (&q != &l.path[0]) cairo_close_path(c);
      cairo_move_to(c, x + q.a.x * size, y + q.a.y * size);
    } else if (q.op == 'l')
      cairo_line_to(c, x + q.a.x * size, y + q.a.y * size);
    else
      cairo_curve_to(c, x + q.a.x * size, y + q.a.y * size, x + q.b.x * size, y + q.b.y * size, x + q.c.x * size, y + q.c.y * size);
  cairo_close_path(c);
}

void Paint::fill(unsigned c, float x, float y, float W, float H, float a) {
  col(rgb(c), a);
  g->fillRect(x, y, W, H);
}

void Paint::frame(unsigned c, float inset, float lw) {
  col(rgb(c));
  g->pen(lw);
  g->rect(inset, inset, w - 2 * inset, h - 2 * inset);
  g->stroke();
}

void Paint::disc(unsigned c, float x, float y, float rx, float ry, float a) {
  if (ry < 0) ry = rx;
  col(rgb(c), a);
  g->oval(x, y, rx, ry);
  g->fill();
}

void Paint::ring(unsigned c, float x, float y, float r, float lw) {
  col(rgb(c));
  g->pen(lw);
  g->oval(x, y, r, r);
  g->stroke();
}

void Paint::line(unsigned c, float x0, float y0, float x1, float y1, float lw) {
  col(rgb(c));
  g->pen(lw);
  cairo_set_line_cap(g->c, CAIRO_LINE_CAP_ROUND);
  g->start(x0, y0);
  g->to(x1, y1);
  g->stroke();
}

void Paint::poly(unsigned c, std::vector<vec2> p, float a) {
  col(rgb(c), a);
  g->start(p[0].x, p[0].y);
  for (size_t i = 1; i < p.size(); i++) g->to(p[i].x, p[i].y);
  g->close();
  g->fill();
}

void Paint::text(const char *s, const char *font, float size, float x, float y, unsigned c, float maxW, int align, unsigned oc, float outline, float rot) {
  const Type &f = Type::get(font);
  float W = f.width(s) * size;
  if (W > maxW) {
    size *= maxW / W;
    W = maxW;
  }
  g->save();
  g->move(x, y);
  g->turn(rot);
  auto shape = [&] {
    float at = align < 0 ? 0 : align > 0 ? -W : -W * .5f;
    cairo_new_path(g->c);
    for (const char *q = s; *q; q++) {
      const Type::Letter &l = f.of((uint8_t)*q);
      g->letter(l, size, at, -f.cap * size * .5f);
      at += (l.adv + f.pair(q)) * size;
    }
  };
  if (outline > 0) {
    col(rgb(oc));
    g->pen(outline);
    g->round();
    shape();
    cairo_fill_preserve(g->c);
    g->stroke();
  }
  col(rgb(c));
  shape();
  g->fill();
  g->restore();
}
