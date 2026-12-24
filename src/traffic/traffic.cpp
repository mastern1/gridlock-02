#include "traffic/traffic.h"

int Traffic::count(int *moving) const {
  int n = 0, m = 0;
  for (auto &a : ag)
    if (a.on) {
      n++;
      m += a.v > 1;
    }
  if (moving) *moving = m;
  return n;
}
