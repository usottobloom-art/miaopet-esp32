#include <cassert>
#include <iostream>

#include "../../src/ui/MainScreenCheatCode.h"

int main() {
  using namespace FullGame;

  const CheatKey sequence[] = {
      CheatKey::Up, CheatKey::Up,
      CheatKey::Down, CheatKey::Down,
      CheatKey::Left, CheatKey::Right,
      CheatKey::Left, CheatKey::Right,
      CheatKey::B, CheatKey::A,
      CheatKey::B, CheatKey::A,
  };

  MainScreenCheatCode detector;
  for (uint8_t index = 0; index < 12; ++index) {
    const CheatCodeStep step = detector.feed(sequence[index]);
    assert(step.suppressKey == (index >= 8));
    assert(step.activated == (index == 11));
  }
  assert(detector.progress() == 0);

  // A mismatch resets the attempt but does not consume a normal key.
  detector.feed(CheatKey::Up);
  detector.feed(CheatKey::Up);
  const CheatCodeStep mismatch = detector.feed(CheatKey::Right);
  assert(!mismatch.activated);
  assert(!mismatch.suppressKey);
  assert(detector.progress() == 0);

  // An Up mismatch immediately becomes the first key of a new attempt.
  detector.feed(CheatKey::Up);
  detector.feed(CheatKey::Down);
  detector.feed(CheatKey::Up);
  assert(detector.progress() == 1);

  // Stale partial input cannot arm the B/A tail indefinitely.
  detector.advance(8000);
  assert(detector.progress() == 0);

  std::cout << "main-screen cheat code tests passed\n";
  return 0;
}
