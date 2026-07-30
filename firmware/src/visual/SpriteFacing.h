#pragma once

#include <cstdint>

namespace FullGame {

// Direction is expressed in screen space.  Call sites must never pass a raw
// mirror boolean: doing so caused the home walk and battle animation to drift
// apart when the panel orientation was corrected.
enum class HorizontalFacing : uint8_t {
  Left = 0,
  Right = 1,
};

// The XiaoMiao panel/bitmap path displays the curated pet source facing left.
// This mapping is the single hardware-calibrated source of truth: request the
// direction the character must face and let the renderer decide mirroring.
constexpr bool petSpriteMirrorForFacing(
    HorizontalFacing facing) {
  return facing == HorizontalFacing::Right;
}

constexpr HorizontalFacing homeTravelFacing(bool returning) {
  return returning ? HorizontalFacing::Left
                   : HorizontalFacing::Right;
}

}  // namespace FullGame
