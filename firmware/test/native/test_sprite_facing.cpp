#include <cassert>
#include <iostream>

#include "../../src/visual/SpriteFacing.h"

int main() {
  using namespace FullGame;

  // A character walking/attacking to the right uses the calibrated mirrored
  // panel representation; returning left uses the unmirrored representation.
  assert(petSpriteMirrorForFacing(HorizontalFacing::Right));
  assert(!petSpriteMirrorForFacing(HorizontalFacing::Left));
  assert(petSpriteMirrorForFacing(HorizontalFacing::Right) !=
         petSpriteMirrorForFacing(HorizontalFacing::Left));
  assert(homeTravelFacing(false) == HorizontalFacing::Right);
  assert(homeTravelFacing(true) == HorizontalFacing::Left);

  std::cout << "Sprite facing tests passed\n";
  return 0;
}
