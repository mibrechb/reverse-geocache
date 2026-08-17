#ifndef SERVO_CONTROLLER_H_
#define SERVO_CONTROLLER_H_

#include "app_types.h"

class ServoController {
 public:
  ServoController();

  void Begin();
  void Lock(const ServoSettings& settings);
  void Unlock(const ServoSettings& settings);
  void Stop();

 private:
  void MoveToAngle(int angle);
  int AngleToPulseUs(int angle) const;
  void SendFinitePulseTrain(
      int pulse_width_us,
      uint32_t duration_ms);
};

#endif  // SERVO_CONTROLLER_H_
