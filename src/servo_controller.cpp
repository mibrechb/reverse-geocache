#include "servo_controller.h"

#include <Arduino.h>

#include "app_config.h"

namespace {

template <typename T>
T ClampValue(
    T value,
    T minimum,
    T maximum) {
  if (value < minimum) {
    return minimum;
  }

  if (value > maximum) {
    return maximum;
  }

  return value;
}

constexpr int kMinimumAngle = 0;
constexpr int kMaximumAngle = 180;

}  // namespace

ServoController::ServoController() = default;

void ServoController::Begin() {
  Stop();
}

void ServoController::Lock(
    const ServoSettings& settings) {
  Serial.printf(
      "[Servo] Moving to locked angle: %d degrees\n",
      settings.locked_angle);
  MoveToAngle(settings.locked_angle);
}

void ServoController::Unlock(
    const ServoSettings& settings) {
  Serial.printf(
      "[Servo] Moving to unlocked angle: %d degrees\n",
      settings.unlocked_angle);
  MoveToAngle(settings.unlocked_angle);
}

void ServoController::Stop() {
  // True servo detach: stop driving the control line completely.
  // No HIGH, no LOW, no internal pull-up/pull-down.
  pinMode(app::kServoPin, INPUT);
}

void ServoController::MoveToAngle(int angle) {
  const int pulse_width_us =
      AngleToPulseUs(angle);

  Serial.printf(
      "[Servo] Sending %d us pulses for %lu ms\n",
      pulse_width_us,
      static_cast<unsigned long>(
          app::kServoMovementMs));

  SendFinitePulseTrain(
      pulse_width_us,
      app::kServoMovementMs);
}

int ServoController::AngleToPulseUs(
    int angle) const {
  const int bounded_angle =
      ClampValue(
          angle,
          kMinimumAngle,
          kMaximumAngle);

  const long pulse_range =
      static_cast<long>(
          app::kServoMaximumPulseUs -
          app::kServoMinimumPulseUs);

  return app::kServoMinimumPulseUs +
      static_cast<int>(
          pulse_range * bounded_angle /
          kMaximumAngle);
}

void ServoController::SendFinitePulseTrain(
    int pulse_width_us,
    uint32_t duration_ms) {
  const int bounded_pulse_us =
      ClampValue(
          pulse_width_us,
          app::kServoMinimumPulseUs,
          app::kServoMaximumPulseUs);

  const uint32_t frame_count =
      (duration_ms * 1000UL +
       app::kServoFrameUs - 1UL) /
      app::kServoFrameUs;

  // Wake the signal line only for the finite movement pulse train.
  pinMode(app::kServoPin, OUTPUT);
  digitalWrite(app::kServoPin, LOW);

  for (uint32_t frame = 0;
       frame < frame_count;
       ++frame) {
    digitalWrite(app::kServoPin, HIGH);
    delayMicroseconds(
        static_cast<uint32_t>(
            bounded_pulse_us));

    digitalWrite(app::kServoPin, LOW);
    delayMicroseconds(
        app::kServoFrameUs -
        static_cast<uint32_t>(
            bounded_pulse_us));

    // A 5-second movement contains many frames. Let the ESP32 scheduler run
    // between frames so the task watchdog is not starved.
    yield();
  }

  // Every explicit servo command always ends here: no more PWM and the
  // signal returns to the pulled-down idle state.
  Stop();
}
