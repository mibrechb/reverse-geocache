#ifndef CONFIG_PORTAL_H_
#define CONFIG_PORTAL_H_

#include <WebServer.h>

#include "app_types.h"
#include "display.h"
#include "power_controller.h"
#include "servo_controller.h"
#include "storage.h"

class ConfigPortal {
 public:
  ConfigPortal(
      Settings* settings,
      Storage* storage,
      Display* display,
      ServoController* servo,
      PowerController* power);

  void Run();

 private:
  String BuildPage(const String& message = "");
  void RegisterRoutes();
  void HandleSave();
  void HandleSetTries();
  void HandleServoTest(bool unlock);

  Settings* settings_;
  Storage* storage_;
  Display* display_;
  ServoController* servo_;
  PowerController* power_;
  WebServer server_;
};

#endif  // CONFIG_PORTAL_H_
