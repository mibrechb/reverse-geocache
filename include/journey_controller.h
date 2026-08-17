#ifndef JOURNEY_CONTROLLER_H_
#define JOURNEY_CONTROLLER_H_

#include "app_types.h"
#include "gps_service.h"
#include "servo_controller.h"
#include "power_controller.h"
#include "display.h"
#include "storage.h"

class JourneyController {
 public:
  JourneyController(
      Settings* settings,
      Storage* storage,
      Display* display,
      GpsService* gps,
      ServoController* servo,
      PowerController* power);

  [[noreturn]] void Run();

 private:
  Settings* settings_;
  Storage* storage_;
  Display* display_;
  GpsService* gps_;
  ServoController* servo_;
  PowerController* power_;
};

#endif  // JOURNEY_CONTROLLER_H_
