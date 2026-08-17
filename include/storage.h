#ifndef STORAGE_H_
#define STORAGE_H_

#include <Preferences.h>

#include <vector>

#include "app_types.h"

class Storage {
 public:
  bool Begin();

  bool ResetForNewFirmwareBuild();

  Settings LoadSettings();
  void SaveSettings(const Settings& settings);

  int32_t GetUsedTries();
  void SetUsedTries(int32_t tries);
  void ResetTries();
  int32_t IncrementTries();

  std::vector<Attempt> LoadHistory();
  void AppendHistory(double distance_m, bool unlocked);
  void ClearHistory();

 private:
  void SaveHistory(const std::vector<Attempt>& attempts);

  Preferences preferences_;
};

#endif  // STORAGE_H_
