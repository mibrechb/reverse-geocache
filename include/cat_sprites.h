#ifndef CAT_SPRITES_H_
#define CAT_SPRITES_H_

#include <Arduino.h>

enum class CatAnimation : uint8_t {
  kTalking = 0,
  kIdle1,
  kIdle2,
  kGettingSleepy,
  kSleepy,
};

namespace cat_sprites {

constexpr int kWidth = 32;
constexpr int kHeight = 44;
constexpr size_t kFramesPerAnimation = 2;

const uint8_t* GetFrame(
    CatAnimation animation,
    size_t frame_index);

}  // namespace cat_sprites

#endif  // CAT_SPRITES_H_
