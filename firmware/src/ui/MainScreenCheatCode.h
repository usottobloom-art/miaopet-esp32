#pragma once

#include <cstdint>

namespace FullGame {

enum class CheatKey : uint8_t {
  Up,
  Down,
  Left,
  Right,
  A,
  B,
};

struct CheatCodeStep {
  CheatCodeStep(bool activatedValue = false,
                bool suppressKeyValue = false)
      : activated(activatedValue),
        suppressKey(suppressKeyValue) {}

  bool activated;
  bool suppressKey;
};

// Recognizes the main-screen sequence:
// Up Up Down Down Left Right Left Right B A B A.
//
// Direction keys are deliberately not suppressed: their net movement is zero,
// so normal top-bar behavior is preserved. Once the eight-direction prefix is
// armed, the B/A tail is consumed to keep it from opening the clock or menu.
class MainScreenCheatCode {
 public:
  CheatCodeStep feed(CheatKey key) {
    static constexpr CheatKey SEQUENCE[] = {
        CheatKey::Up, CheatKey::Up,
        CheatKey::Down, CheatKey::Down,
        CheatKey::Left, CheatKey::Right,
        CheatKey::Left, CheatKey::Right,
        CheatKey::B, CheatKey::A,
        CheatKey::B, CheatKey::A,
    };
    static constexpr uint8_t DIRECTION_COUNT = 8;
    static constexpr uint8_t SEQUENCE_LENGTH =
        sizeof(SEQUENCE) / sizeof(SEQUENCE[0]);

    inactivityMs_ = 0;
    const uint8_t previousProgress = progress_;
    if (key == SEQUENCE[progress_]) {
      ++progress_;
      const bool suppress =
          previousProgress >= DIRECTION_COUNT;
      if (progress_ == SEQUENCE_LENGTH) {
        reset();
        return {true, true};
      }
      return {false, suppress};
    }

    // Preserve an Up mismatch as the start of a new sequence. The key still
    // reaches the regular home-screen handler, so normal navigation is never
    // lost while a code attempt is incomplete.
    progress_ = key == CheatKey::Up ? 1 : 0;
    return {};
  }

  void advance(uint32_t deltaMs) {
    if (progress_ == 0) {
      return;
    }
    if (deltaMs >= INPUT_TIMEOUT_MS - inactivityMs_) {
      reset();
      return;
    }
    inactivityMs_ += deltaMs;
  }

  void reset() {
    progress_ = 0;
    inactivityMs_ = 0;
  }

  uint8_t progress() const { return progress_; }

 private:
  static constexpr uint32_t INPUT_TIMEOUT_MS = 8000;
  uint8_t progress_ = 0;
  uint32_t inactivityMs_ = 0;
};

}  // namespace FullGame
