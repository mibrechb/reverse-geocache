#ifndef GPS_SERVICE_H_
#define GPS_SERVICE_H_

#include <HardwareSerial.h>
#include <TinyGPSPlus.h>

#include "app_types.h"
#include "display.h"

class GpsService {
 public:
  explicit GpsService(Display* display);

  void Begin();
  bool TryGetPosition(
      const Settings& settings,
      double* latitude,
      double* longitude);

 private:
  Display* display_;
  TinyGPSPlus gps_;
  HardwareSerial serial_;
};

#endif  // GPS_SERVICE_H_
