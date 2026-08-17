#include <Arduino.h>

#include "app_config.h"
#include "app_types.h"
#include "config_portal.h"
#include "gps_service.h"
#include "journey_controller.h"
#include "servo_controller.h"
#include "power_controller.h"
#include "display.h"
#include "storage.h"

namespace {

Settings settings;
Storage storage;
Display display;
GpsService gps(&display);
ServoController servo;
PowerController power(&display, &servo);

bool DetectConfigurationHold() {
  if (digitalRead(app::kConfigButtonPin) != HIGH) {
    return false;
  }

  const uint32_t start_ms = millis();
  bool hint_shown = false;

  while (digitalRead(app::kConfigButtonPin) == HIGH) {
    const uint32_t elapsed_ms =
        millis() - start_ms;

    if (!hint_shown &&
        elapsed_ms >= app::kConfigHintMs) {
      display.ShowHoldProgress(elapsed_ms);
      hint_shown = true;
    }

    if (elapsed_ms >= app::kConfigHoldMs) {
      return true;
    }

    delay(10);
  }

  return false;
}

}  // namespace

void setup() {
  // Make the permanently powered servo's signal safe immediately on boot.
  // This must happen before Serial/display initialization or any boot delay.
  servo.Begin();

  Serial.begin(app::kSerialBaud);
  delay(500);

  // The new Pololu ON wiring makes the shared physical button active HIGH.
  pinMode(
      app::kConfigButtonPin,
      INPUT_PULLDOWN);

  display.Begin();

  power.Begin();

  if (!storage.Begin()) {
    Serial.println(
        "[Storage] Failed to open Preferences namespace.");
  }

  if (storage.ResetForNewFirmwareBuild()) {
    Serial.println(
        "[Storage] Restored compiled defaults.");
  }

  settings = storage.LoadSettings();
  display.SetLanguage(settings.language);
  gps.Begin();

  if (DetectConfigurationHold()) {
    ConfigPortal portal(
        &settings,
        &storage,
        &display,
        &servo,
        &power);
    portal.Run();
  }

  JourneyController journey(
      &settings,
      &storage,
      &display,
      &gps,
      &servo,
      &power);
  journey.Run();
}

void loop() {}
