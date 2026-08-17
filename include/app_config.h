#ifndef APP_CONFIG_H_
#define APP_CONFIG_H_

#include <Arduino.h>

#ifndef USE_SIMULATED_GPS
#define USE_SIMULATED_GPS 0
#endif

#ifndef USE_DISPLAY_SIMULATION
#define USE_DISPLAY_SIMULATION 0
#endif

#ifndef RESET_STORAGE_ON_NEW_BUILD
#define RESET_STORAGE_ON_NEW_BUILD 1
#endif

#ifndef FIRMWARE_BUILD_ID
#define FIRMWARE_BUILD_ID 0
#endif

namespace app {

constexpr uint32_t kSerialBaud = 115200;
constexpr uint32_t kGpsBaud = 9600;

constexpr int kGpsRxPin = 16;
constexpr int kGpsTxPin = 17;
constexpr int kConfigButtonPin = 27;
constexpr int kPololuOffPin = 25;
constexpr int kServoPin = 26;

constexpr int kOledSdaPin = 21;
constexpr int kOledSclPin = 22;
constexpr uint8_t kOledI2cAddress = 0x3C;
constexpr uint32_t kOledBusFrequencyHz = 400000;

constexpr uint32_t kConfigHintMs = 5000;
constexpr uint32_t kConfigHoldMs = 15000;
constexpr uint32_t kPololuOffPulseMs = 100;
constexpr uint32_t kPostServoShutdownDelayMs = 2000;

constexpr uint32_t kDefaultGpsTimeoutMs = 120000;
constexpr uint32_t kDefaultResultDisplayMs = 10000;

constexpr int kDefaultServoLockedAngle = 65;
constexpr int kDefaultServoUnlockedAngle = 175;

// Fixed GH-S37D control parameters.
constexpr uint32_t kServoFrameUs = 20000;
constexpr int kServoMinimumPulseUs = 1000;
constexpr int kServoMaximumPulseUs = 2000;
constexpr uint32_t kServoMovementMs = 5000;

constexpr size_t kHistoryCapacity = 10;

constexpr char kAccessPointName[] = "ReverseGeocache";
constexpr char kAccessPointPassword[] = "geocache123";

}  // namespace app

#endif  // APP_CONFIG_H_
