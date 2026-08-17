#ifndef APP_TYPES_H_
#define APP_TYPES_H_

#include <Arduino.h>

#include <cmath>

#include "app_config.h"

enum class Language : uint8_t {
  kGerman = 0,
  kEnglish = 1,
};

struct ServoSettings {
  int locked_angle = app::kDefaultServoLockedAngle;
  int unlocked_angle = app::kDefaultServoUnlockedAngle;
};

struct Settings {
  double target_latitude = 47.0496371197922;
  double target_longitude = 8.314343070443162;
  double unlock_radius_m = 50.0;
  uint32_t gps_timeout_ms = app::kDefaultGpsTimeoutMs;
  uint32_t result_display_ms = app::kDefaultResultDisplayMs;
  int32_t max_tries = 0;
  bool show_history = true;
  Language language = Language::kGerman;
  ServoSettings servo;
};

struct Attempt {
  double distance_m = NAN;
  uint32_t timestamp_s = 0;
  bool unlocked = false;
};

#endif  // APP_TYPES_H_
