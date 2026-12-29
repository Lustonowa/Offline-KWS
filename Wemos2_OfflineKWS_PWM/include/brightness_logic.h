#pragma once

#include <stdint.h>
#include <string.h>

enum class LightCommand { ON, OFF, MORE, LESS, STOP, INVALID };

inline LightCommand parseLightCommand(const char* text) {
  if (text == nullptr) return LightCommand::INVALID;
  if (strcmp(text, "ON") == 0) return LightCommand::ON;
  if (strcmp(text, "OFF") == 0) return LightCommand::OFF;
  if (strcmp(text, "MORE") == 0) return LightCommand::MORE;
  if (strcmp(text, "LESS") == 0) return LightCommand::LESS;
  if (strcmp(text, "STOP") == 0) return LightCommand::STOP;
  return LightCommand::INVALID;
}

class BrightnessController {
 public:
  static const uint8_t MIN_BRIGHTNESS = 10;
  static const uint8_t MAX_BRIGHTNESS = 100;
  static const uint8_t STEP = 10;

  // OFF and STOP turn LED off but remember the last brightness.
  // MORE and LESS adjust brightness without turning the LED on automatically.
  bool apply(LightCommand command) {
    switch (command) {
      case LightCommand::ON:
        on_ = true;
        return true;
      case LightCommand::OFF:
      case LightCommand::STOP:
        on_ = false;
        return true;
      case LightCommand::MORE:
        if (brightness_ < MAX_BRIGHTNESS)
          brightness_ = static_cast<uint8_t>(brightness_ + STEP);
        return true;
      case LightCommand::LESS:
        if (brightness_ > MIN_BRIGHTNESS)
          brightness_ = static_cast<uint8_t>(brightness_ - STEP);
        return true;
      case LightCommand::INVALID:
        return false;
    }
    return false;
  }

  bool isOn() const { return on_; }
  uint8_t brightnessPercent() const { return brightness_; }

  uint16_t duty1023() const {
    if (!on_) return 0;
    return static_cast<uint16_t>((brightness_ * 1023u + 50u) / 100u);
  }

 private:
  bool on_ = false;
  uint8_t brightness_ = 100;
};

