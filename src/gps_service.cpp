#include "gps_service.h"

#include "app_config.h"

GpsService::GpsService(Display* display)
    : display_(display),
      serial_(1) {}

void GpsService::Begin() {
#if !USE_SIMULATED_GPS
  serial_.begin(
      app::kGpsBaud,
      SERIAL_8N1,
      app::kGpsRxPin,
      app::kGpsTxPin);
#endif
}

bool GpsService::TryGetPosition(
    const Settings& settings,
    double* latitude,
    double* longitude) {
  const uint32_t timeout_s =
      settings.gps_timeout_ms / 1000UL;

  display_->BeginGpsSearch(
      timeout_s);

#if USE_SIMULATED_GPS
  Serial.println(
      "[Simulation] Enter latitude,longitude in Serial Monitor.");
  Serial.println(
      "[Simulation] Press Enter with no value to use a sample location.");

  const uint32_t start_ms = millis();

  while (millis() - start_ms <
         settings.gps_timeout_ms) {
    display_->UpdateGpsSearch(
        (millis() - start_ms) / 1000UL,
        timeout_s,
        0U);

    if (!Serial.available()) {
      delay(10);
      continue;
    }

    String line =
        Serial.readStringUntil('\n');
    line.trim();

    if (line.isEmpty()) {
      *latitude = 47.0510;
      *longitude = 8.3050;
      return true;
    }

    const int comma =
        line.indexOf(',');

    if (comma <= 0) {
      Serial.println(
          "Use format: 47.0502,8.3093");
      continue;
    }

    *latitude =
        line.substring(0, comma).toDouble();

    *longitude =
        line.substring(comma + 1).toDouble();

    return true;
  }

  return false;
#else
  const uint32_t start_ms = millis();

  while (millis() - start_ms <
         settings.gps_timeout_ms) {
    while (serial_.available()) {
      gps_.encode(
          serial_.read());
    }

    if (gps_.location.isValid() &&
        gps_.location.age() < 2000UL) {
      *latitude =
          gps_.location.lat();

      *longitude =
          gps_.location.lng();

      return true;
    }

    const uint32_t satellites =
        gps_.satellites.isValid()
            ? gps_.satellites.value()
            : 0U;

    display_->UpdateGpsSearch(
        (millis() - start_ms) / 1000UL,
        timeout_s,
        satellites);

    delay(5);
  }

  return false;
#endif
}
