#ifndef GRASS_SPRITE_H_
#define GRASS_SPRITE_H_

#include <Arduino.h>

namespace grass_sprite {

constexpr int kWidth = 36;
constexpr int kHeight = 17;

extern const uint8_t kBitmap[] PROGMEM;

}  // namespace grass_sprite

#endif  // GRASS_SPRITE_H_
