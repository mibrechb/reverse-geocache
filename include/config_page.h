#ifndef CONFIG_PAGE_H_
#define CONFIG_PAGE_H_

#include <Arduino.h>

#include <vector>

#include "app_types.h"

String BuildConfigurationPage(
    const Settings& settings,
    int32_t used_tries,
    const std::vector<Attempt>& attempts,
    const String& message = "");

#endif  // CONFIG_PAGE_H_
