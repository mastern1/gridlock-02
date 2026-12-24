#include "ui/dash.h"

void Dash::hint(const std::string &t, float dur) {
  tip = t;
  tipT = dur;
}

void Dash::clearJob() {
  goalOn = false;
  task.clear();
  timer = -1;
  countName.clear();
  countMax = 0;
  meter = -1;
}
