#include "power_controller.h"

#include <Arduino.h>

#include "app_config.h"

PowerController::PowerController(
    Display* display,
    ServoController* servo)
    : display_(display),
      servo_(servo) {}

void PowerController::Begin() {
  pinMode(app::kPololuOffPin, OUTPUT);
  digitalWrite(app::kPololuOffPin, LOW);
}

[[noreturn]] void PowerController::Shutdown(
    bool show_dialogue) {
  if (show_dialogue) {
    display_->ShowShutdown();
  }
  servo_->Stop();
  delay(100);

  digitalWrite(app::kPololuOffPin, HIGH);
  delay(app::kPololuOffPulseMs);
  digitalWrite(app::kPololuOffPin, LOW);

  Serial.println(
      "[Test mode] Pololu OFF pulse sent. Halting.");

  while (true) {
    delay(1000);
  }
}
