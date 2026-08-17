#include "config_portal.h"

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

}  // namespace

#include <WiFi.h>

#include <algorithm>

#include "app_config.h"
#include "config_page.h"

ConfigPortal::ConfigPortal(
    Settings* settings,
    Storage* storage,
    Display* display,
    ServoController* servo,
    PowerController* power)
    : settings_(settings),
      storage_(storage),
      display_(display),
      servo_(servo),
      power_(power),
      server_(80) {}

void ConfigPortal::Run() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(
      app::kAccessPointName,
      app::kAccessPointPassword);

  display_->ShowConfiguration(
      WiFi.softAPIP());

  RegisterRoutes();
  server_.begin();

  // Configuration mode was entered by holding this same button. Do not
  // interpret that original long press as a shutdown request. Arm the
  // shutdown action only after the user has released it once.
  while (digitalRead(
             app::kConfigButtonPin) == HIGH) {
    server_.handleClient();
    delay(4);
  }

  delay(20);

  while (true) {
    server_.handleClient();

    if (digitalRead(
            app::kConfigButtonPin) == HIGH) {
      delay(12);

      if (digitalRead(
              app::kConfigButtonPin) == HIGH) {
        power_->Shutdown(false);
      }
    }

    delay(4);
  }
}

String ConfigPortal::BuildPage(const String& message) {
  return BuildConfigurationPage(
      *settings_,
      storage_->GetUsedTries(),
      storage_->LoadHistory(),
      message);
}

void ConfigPortal::RegisterRoutes() {
  server_.on("/", HTTP_GET, [this]() {
    String message;

    if (server_.hasArg("status")) {
      const String status =
          server_.arg("status");

      if (status == "servo-lock") {
        message =
            "Servo moved to locked position.";
      } else if (status == "servo-unlock") {
        message =
            "Servo moved to unlocked position.";
      }
    }

    server_.send(
        200,
        "text/html",
        BuildPage(message));
  });

  server_.on("/", HTTP_HEAD, [this]() {
    server_.send(200, "text/html", "");
  });

  server_.on("/save", HTTP_POST, [this]() {
    HandleSave();
  });

  server_.on("/set-tries", HTTP_POST, [this]() {
    HandleSetTries();
  });

  server_.on("/test-servo-lock", HTTP_POST, [this]() {
    HandleServoTest(false);
  });

  server_.on("/test-servo-unlock", HTTP_POST, [this]() {
    HandleServoTest(true);
  });

  server_.on("/reset-tries", HTTP_POST, [this]() {
    storage_->ResetTries();
    server_.send(
        200,
        "text/html",
        BuildPage("Try counter reset to 0."));
  });

  server_.on("/clear-history", HTTP_POST, [this]() {
    storage_->ClearHistory();
    server_.send(
        200,
        "text/html",
        BuildPage("Distance history cleared."));
  });

  server_.on("/favicon.ico", HTTP_GET, [this]() {
    server_.send(204);
  });

  server_.on("/apple-touch-icon.png", HTTP_GET, [this]() {
    server_.send(204);
  });

  server_.onNotFound([this]() {
    Serial.printf(
        "[Web] Unhandled request: method=%d uri=%s\n",
        static_cast<int>(server_.method()),
        server_.uri().c_str());

    server_.sendHeader("Location", "/", true);
    server_.send(302, "text/plain", "");
  });
}

void ConfigPortal::HandleSave() {
  settings_->target_latitude =
      server_.arg("lat").toDouble();
  settings_->target_longitude =
      server_.arg("lon").toDouble();
  settings_->unlock_radius_m =
      std::max<double>(
          1.0,
          server_.arg("radius").toDouble());

  settings_->max_tries =
      static_cast<int32_t>(
          std::max<long>(
              0L,
              server_.arg("tries").toInt()));

  settings_->gps_timeout_ms =
      static_cast<uint32_t>(
          std::max<long>(
              10L,
              server_.arg("gps_timeout_s").toInt())) *
      1000UL;

  settings_->result_display_ms =
      static_cast<uint32_t>(
          std::max<long>(
              1L,
              server_.arg("display_s").toInt())) *
      1000UL;

  settings_->servo.locked_angle =
      static_cast<int>(
          ClampValue<long>(
              server_.arg("servo_locked_angle").toInt(),
              0L,
              180L));
  settings_->servo.unlocked_angle =
      static_cast<int>(
          ClampValue<long>(
              server_.arg("servo_unlocked_angle").toInt(),
              0L,
              180L));


  settings_->show_history =
      server_.hasArg("show_history");

  settings_->language =
      server_.arg("language") == "en"
          ? Language::kEnglish
          : Language::kGerman;

  storage_->SaveSettings(*settings_);

  server_.send(
      200,
      "text/html",
      BuildPage(
          "Configuration saved. Restart the box to use the new settings."));
}

void ConfigPortal::HandleSetTries() {
  const int32_t tries =
      static_cast<int32_t>(
          std::max<long>(
              0L,
              server_.arg("used_tries").toInt()));

  storage_->SetUsedTries(tries);

  server_.send(
      200,
      "text/html",
      BuildPage("Current try counter updated."));
}


void ConfigPortal::HandleServoTest(bool unlock) {
  if (unlock) {
    servo_->Unlock(settings_->servo);
  } else {
    servo_->Lock(settings_->servo);
  }

  server_.sendHeader(
      "Location",
      unlock
          ? "/?status=servo-unlock"
          : "/?status=servo-lock");

  server_.send(
      303,
      "text/plain",
      "");
}
