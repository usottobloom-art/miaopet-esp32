#include <cassert>
#include <iostream>

#include "../../src/visual/HomePropLayout.h"

int main() {
  using namespace FullGame;

  assert(boundedHomePoopCount(0) == 0);
  assert(boundedHomePoopCount(3) == 3);
  assert(boundedHomePoopCount(255) == 4);
  assert(homeTravelMaxXForPoops(0) == 24);
  assert(homeTravelMaxXForPoops(1) == 16);
  assert(homeTravelMaxXForPoops(2) == 16);
  assert(homeTravelMaxXForPoops(3) == 7);
  assert(homeTravelMaxXForPoops(4) == 7);

  assert(homePoopX(0) == 32 && homePoopY(0) == 16);
  assert(homePoopX(1) == 32 && homePoopY(1) == 7);
  assert(homePoopX(2) == 23 && homePoopY(2) == 16);
  for (uint8_t count = 1; count <= HOME_POOP_MAX; ++count) {
    const uint8_t closestIndex = count > 2 ? 2 : 0;
    assert(homeTravelMaxXForPoops(count) + HOME_PET_WIDTH <=
           homePoopX(closestIndex));
  }

  std::cout << "Home prop layout tests passed\n";
  return 0;
}
