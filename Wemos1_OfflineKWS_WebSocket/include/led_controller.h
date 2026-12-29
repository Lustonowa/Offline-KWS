#pragma once

#include <stdint.h>
#include <string.h>

enum class LedCommand {
  ON, OFF, MORE, LESS, STOP, INVALID
};

inline LedCommand parseLedCommand(const char* action) {
  if (action == nullptr) return LedCommand::INVALID;
  if (strcmp(action, "ON") == 0) return LedCommand::ON;
  if (strcmp(action, "OFF") == 0) return LedCommand::OFF;
  if (strcmp(action, "MORE") == 0) return LedCommand::MORE;
  if (strcmp(action, "LESS") == 0) return LedCommand::LESS;
  if (strcmp(action, "STOP") == 0) return LedCommand::STOP;
  return LedCommand::INVALID;
}

class LedController {
 public:
  static constexpr uint8_t LED_COUNT = 3;
  static constexpr uint8_t SPEED_COUNT = 4;

  bool apply(LedCommand command, uint32_t nowMs) {
    switch (command) {
      case LedCommand::ON:
        if (!running_) {
          running_ = true;
          activeLed_ = 0;  // First LED lights immediately.
          lastStepMs_ = nowMs;
        }
        return true;
      case LedCommand::OFF:
      case LedCommand::STOP:
        running_ = false;
        activeLed_ = -1;
        return true;
      case LedCommand::MORE:
        if (speedIndex_ < SPEED_COUNT - 1) ++speedIndex_;
        lastStepMs_ = nowMs;
        return true;
      case LedCommand::LESS:
        if (speedIndex_ > 0) --speedIndex_;
        lastStepMs_ = nowMs;
        return true;
      case LedCommand::INVALID:
        return false;
    }
    return false;
  }

  // Physical D7 button keeps the original lab's circular speed switching.
  void cycleSpeed(uint32_t nowMs) {
    speedIndex_ = (speedIndex_ + 1) % SPEED_COUNT;
    lastStepMs_ = nowMs;
  }

  void update(uint32_t nowMs) {
    if (!running_) return;
    if (static_cast<uint32_t>(nowMs - lastStepMs_) >= speedMs()) {
      activeLed_ = (activeLed_ + 1) % LED_COUNT;
      lastStepMs_ = nowMs;
    }
  }

  bool running() const { return running_; }
  int8_t activeLed() const { return activeLed_; }
  uint16_t speedMs() const { return kSpeeds[speedIndex_]; }
  uint8_t speedIndex() const { return speedIndex_; }

 private:
  static constexpr uint16_t kSpeeds[SPEED_COUNT] = {1000, 500, 200, 100};
  bool running_ = false;
  int8_t activeLed_ = -1;
  uint8_t speedIndex_ = 0;
  uint32_t lastStepMs_ = 0;
};

// C++11 requires the out-of-class definition when the array is ODR-used.
constexpr uint16_t LedController::kSpeeds[LedController::SPEED_COUNT];

