#include <assert.h>
#include <stdio.h>
#include "brightness_logic.h"

int main() {
  BrightnessController light;
  assert(!light.isOn());
  assert(light.brightnessPercent() == 50);
  assert(light.duty1023() == 0);
  assert(!light.apply(parseLightCommand("INVALID")));

  assert(light.apply(parseLightCommand("ON")));
  assert(light.isOn() && light.brightnessPercent() == 50);
  assert(light.duty1023() == 512);

  assert(light.apply(parseLightCommand("MORE")));
  assert(light.brightnessPercent() == 60);
  assert(light.duty1023() > 512);
  light.apply(parseLightCommand("LESS"));
  assert(light.brightnessPercent() == 50);

  for (int i = 0; i < 20; ++i) light.apply(LightCommand::MORE);
  assert(light.brightnessPercent() == 100 && light.duty1023() == 1023);
  for (int i = 0; i < 20; ++i) light.apply(LightCommand::LESS);
  assert(light.brightnessPercent() == 10);

  light.apply(LightCommand::OFF);
  assert(!light.isOn() && light.brightnessPercent() == 10 && light.duty1023() == 0);
  light.apply(LightCommand::ON);
  assert(light.isOn() && light.brightnessPercent() == 10);
  light.apply(LightCommand::STOP);
  assert(!light.isOn() && light.duty1023() == 0);
  puts("Wemos #2 brightness logic tests passed");
  return 0;
}

