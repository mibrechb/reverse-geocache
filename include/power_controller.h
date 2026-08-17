#ifndef POWER_CONTROLLER_H_
#define POWER_CONTROLLER_H_

#include "servo_controller.h"
#include "display.h"

class PowerController {
 public:
  PowerController(
      Display* display,
      ServoController* servo);

  void Begin();
  [[noreturn]] void Shutdown(
      bool show_dialogue = true);

 private:
  Display* display_;
  ServoController* servo_;
};

#endif  // POWER_CONTROLLER_H_
