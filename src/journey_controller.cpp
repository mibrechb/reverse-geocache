#include "journey_controller.h"

#include <TinyGPSPlus.h>

#include <algorithm>
#include <cmath>

#include "app_config.h"

JourneyController::JourneyController(
    Settings* settings,
    Storage* storage,
    Display* display,
    GpsService* gps,
    ServoController* servo,
    PowerController* power)
    : settings_(settings),
      storage_(storage),
      display_(display),
      gps_(gps),
      servo_(servo),
      power_(power) {}

[[noreturn]] void JourneyController::Run() {
  const int32_t used_tries =
      storage_->GetUsedTries();

  if (settings_->max_tries > 0 &&
      used_tries >= settings_->max_tries) {
    display_->ShowFailed();
    delay(settings_->result_display_ms);
    power_->Shutdown();
  }

  const int32_t attempt_number =
      used_tries + 1;

  int32_t attempts_remaining = -1;
  if (settings_->max_tries > 0) {
    attempts_remaining =
        std::max<int32_t>(
            static_cast<int32_t>(0),
            settings_->max_tries - used_tries);
  }

  display_->ShowStartup(
      attempt_number,
      attempts_remaining);

  double latitude = NAN;
  double longitude = NAN;

  if (!gps_->TryGetPosition(
          *settings_,
          &latitude,
          &longitude)) {
    display_->ShowNoFix();
    display_->ShowGpsFailureShutdown();
    power_->Shutdown(false);
  }

  const double distance_m =
      TinyGPSPlus::distanceBetween(
          latitude,
          longitude,
          settings_->target_latitude,
          settings_->target_longitude);

  const bool unlocked =
      distance_m <= settings_->unlock_radius_m;

  const int32_t tries_used =
      storage_->IncrementTries();

  storage_->AppendHistory(
      distance_m,
      unlocked);

  if (unlocked) {
    display_->ShowUnlocked(distance_m);
    servo_->Unlock(settings_->servo);

    if (settings_->show_history) {
      display_->ShowHistory(
          storage_->LoadHistory());
    }

    delay(app::kPostServoShutdownDelayMs);
    power_->Shutdown(false);
  } else {
    int32_t tries_remaining = -1;

    if (settings_->max_tries > 0) {
      tries_remaining =
          std::max<int32_t>(
              static_cast<int32_t>(0),
              settings_->max_tries - tries_used);
    }

    display_->ShowDistance(
        distance_m,
        tries_remaining);
  }

  if (settings_->show_history) {
    display_->ShowHistory(
        storage_->LoadHistory());
  }

  delay(settings_->result_display_ms);
  power_->Shutdown();
}
