#include "render/environment.h"

float Env::night() const {
  float h = fmodf(hour + 24, 24.f);
  return h > 12 ? smooth(18.6f, 20.4f, h) : 1 - smooth(5.2f, 6.8f, h);
}

vec3 Env::orb(float hour, float dec) {
  float ha = (hour - 12.9f) * PI / 12, la = 40.7f * PI / 180;
  dec *= PI / 180;
  float up = sinf(la) * sinf(dec) + cosf(la) * cosf(dec) * cosf(ha), east = -cosf(dec) * sinf(ha),
        north = cosf(la) * sinf(dec) - sinf(la) * cosf(dec) * cosf(ha),
        g = (29 + (dec > 0 ? 38 * smooth(12.5f, 16.5f, hour) * smooth(19.8f, 17.3f, hour) : 0)) * PI / 180;
  return norm(vec3{east * cosf(g) - north * sinf(g), up, -(north * cosf(g) + east * sinf(g))});
}
