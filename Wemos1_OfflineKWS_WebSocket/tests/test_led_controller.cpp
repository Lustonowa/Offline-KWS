#include <assert.h>
#include <stdio.h>
#include "led_controller.h"

int main() {
  LedController c;
  assert(!c.running() && c.activeLed() == -1 && c.speedMs() == 1000);
  assert(!c.apply(LedCommand::INVALID, 0));
  assert(c.apply(parseLedCommand("ON"), 100));
  assert(c.running() && c.activeLed() == 0);
  c.update(1099);
  assert(c.activeLed() == 0);
  c.update(1100);
  assert(c.activeLed() == 1);
  c.apply(parseLedCommand("MORE"), 1200);
  assert(c.speedMs() == 500);
  c.update(1700);
  assert(c.activeLed() == 2);
  c.apply(parseLedCommand("MORE"), 1800);
  c.apply(parseLedCommand("MORE"), 1900);
  c.apply(parseLedCommand("MORE"), 2000);
  assert(c.speedMs() == 100);  // Maximum speed is capped.
  c.apply(parseLedCommand("LESS"), 2100);
  assert(c.speedMs() == 200);
  c.apply(parseLedCommand("OFF"), 2200);
  assert(!c.running() && c.activeLed() == -1);
  c.update(9000);
  assert(c.activeLed() == -1);
  c.apply(parseLedCommand("ON"), 9100);
  assert(c.activeLed() == 0);
  c.apply(parseLedCommand("STOP"), 9101);
  assert(!c.running() && c.activeLed() == -1);
  c.cycleSpeed(9102);
  assert(c.speedMs() == 100);
  c.cycleSpeed(9103);
  assert(c.speedMs() == 1000);
  assert(parseLedCommand("UNKNOWN") == LedCommand::INVALID);
  puts("LED controller tests passed");
  return 0;
}

