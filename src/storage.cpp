#include "storage.h"

#include <algorithm>
#include <cmath>

#include "app_config.h"

bool Storage::Begin() {
  return preferences_.begin("geocache", false);
}

bool Storage::ResetForNewFirmwareBuild() {
#if RESET_STORAGE_ON_NEW_BUILD
  constexpr uint32_t kCurrentBuildId =
      static_cast<uint32_t>(FIRMWARE_BUILD_ID);

  const uint32_t stored_build_id =
      preferences_.getUInt(
          "firmware_build",
          0U);

  if (stored_build_id == kCurrentBuildId) {
    return false;
  }

  Serial.printf(
      "[Storage] New firmware build: %lu -> %lu\n",
      static_cast<unsigned long>(stored_build_id),
      static_cast<unsigned long>(kCurrentBuildId));

  preferences_.clear();
  preferences_.putUInt(
      "firmware_build",
      kCurrentBuildId);
  return true;
#else
  return false;
#endif
}


Settings Storage::LoadSettings() {
  Settings settings;

  if (preferences_.isKey("target_lat")) {
    settings.target_latitude =
        preferences_.getDouble(
            "target_lat",
            settings.target_latitude);
  }

  if (preferences_.isKey("target_lon")) {
    settings.target_longitude =
        preferences_.getDouble(
            "target_lon",
            settings.target_longitude);
  }

  if (preferences_.isKey("radius_m")) {
    settings.unlock_radius_m =
        preferences_.getDouble(
            "radius_m",
            settings.unlock_radius_m);
  }

  settings.gps_timeout_ms =
      preferences_.getUInt(
          "gps_timeout",
          settings.gps_timeout_ms);
  settings.result_display_ms =
      preferences_.getUInt(
          "display_ms",
          settings.result_display_ms);
  settings.max_tries =
      preferences_.getInt(
          "max_tries",
          settings.max_tries);
  settings.show_history =
      preferences_.getBool(
          "show_hist",
          settings.show_history);

  const uint8_t stored_language =
      preferences_.getUChar(
          "language",
          static_cast<uint8_t>(
              settings.language));
  settings.language =
      stored_language ==
              static_cast<uint8_t>(
                  Language::kEnglish)
          ? Language::kEnglish
          : Language::kGerman;

  settings.servo.locked_angle =
      preferences_.getInt(
          "servo_lock",
          settings.servo.locked_angle);
  settings.servo.unlocked_angle =
      preferences_.getInt(
          "servo_open",
          settings.servo.unlocked_angle);


  return settings;
}

void Storage::SaveSettings(const Settings& settings) {
  preferences_.putDouble(
      "target_lat",
      settings.target_latitude);
  preferences_.putDouble(
      "target_lon",
      settings.target_longitude);
  preferences_.putDouble(
      "radius_m",
      settings.unlock_radius_m);
  preferences_.putUInt(
      "gps_timeout",
      settings.gps_timeout_ms);
  preferences_.putUInt(
      "display_ms",
      settings.result_display_ms);
  preferences_.putInt(
      "max_tries",
      settings.max_tries);
  preferences_.putBool(
      "show_hist",
      settings.show_history);
  preferences_.putUChar(
      "language",
      static_cast<uint8_t>(
          settings.language));

  preferences_.putInt(
      "servo_lock",
      settings.servo.locked_angle);
  preferences_.putInt(
      "servo_open",
      settings.servo.unlocked_angle);

}

int32_t Storage::GetUsedTries() {
  return preferences_.getInt("used_tries", 0);
}

void Storage::SetUsedTries(int32_t tries) {
  preferences_.putInt(
      "used_tries",
      std::max<int32_t>(static_cast<int32_t>(0), tries));
}

void Storage::ResetTries() {
  SetUsedTries(0);
}

int32_t Storage::IncrementTries() {
  const int32_t tries = GetUsedTries() + 1;
  preferences_.putInt("used_tries", tries);
  return tries;
}

std::vector<Attempt> Storage::LoadHistory() {
  std::vector<Attempt> attempts;

  const uint8_t count =
      preferences_.getUChar("hist_count", 0);

  for (uint8_t index = 0;
       index < count && index < app::kHistoryCapacity;
       ++index) {
    const String prefix =
        "h" + String(index) + "_";

    Attempt attempt;
    attempt.distance_m =
        preferences_.getDouble(
            (prefix + "dist").c_str(),
            NAN);
    attempt.timestamp_s =
        preferences_.getUInt(
            (prefix + "time").c_str(),
            0);
    attempt.unlocked =
        preferences_.getBool(
            (prefix + "open").c_str(),
            false);

    if (!std::isnan(attempt.distance_m)) {
      attempts.push_back(attempt);
    }
  }

  return attempts;
}

void Storage::AppendHistory(
    double distance_m,
    bool unlocked) {
  std::vector<Attempt> attempts = LoadHistory();

  Attempt attempt;
  attempt.distance_m = distance_m;
  attempt.timestamp_s =
      static_cast<uint32_t>(millis() / 1000UL);
  attempt.unlocked = unlocked;
  attempts.push_back(attempt);

  while (attempts.size() > app::kHistoryCapacity) {
    attempts.erase(attempts.begin());
  }

  SaveHistory(attempts);
}

void Storage::ClearHistory() {
  preferences_.putUChar("hist_count", 0);
}

void Storage::SaveHistory(
    const std::vector<Attempt>& attempts) {
  const size_t count =
      std::min<size_t>(
          attempts.size(),
          app::kHistoryCapacity);

  preferences_.putUChar(
      "hist_count",
      static_cast<uint8_t>(count));

  const size_t start = attempts.size() - count;

  for (size_t index = 0; index < count; ++index) {
    const Attempt& attempt = attempts[start + index];
    const String prefix =
        "h" + String(index) + "_";

    preferences_.putDouble(
        (prefix + "dist").c_str(),
        attempt.distance_m);
    preferences_.putUInt(
        (prefix + "time").c_str(),
        attempt.timestamp_s);
    preferences_.putBool(
        (prefix + "open").c_str(),
        attempt.unlocked);
  }
}
