#pragma once

#include <cstdint>

namespace FullGame {

// Eight 3x5 digits plus two compact separators fit the complete YYYY-MM-DD
// date in a 37-pixel strip on the 40-pixel logical LCD.
constexpr uint8_t COMPACT_DATE_WIDTH = 37;
constexpr uint8_t COMPACT_DATE_DIGIT_X[8] = {
    0, 4, 8, 12, 19, 23, 30, 34};
constexpr uint8_t COMPACT_DATE_HYPHEN_X[2] = {16, 27};

inline void compactDateDigits(uint16_t year, uint8_t month,
                              uint8_t day, uint8_t output[8]) {
  output[0] = static_cast<uint8_t>((year / 1000U) % 10U);
  output[1] = static_cast<uint8_t>((year / 100U) % 10U);
  output[2] = static_cast<uint8_t>((year / 10U) % 10U);
  output[3] = static_cast<uint8_t>(year % 10U);
  output[4] = static_cast<uint8_t>((month / 10U) % 10U);
  output[5] = static_cast<uint8_t>(month % 10U);
  output[6] = static_cast<uint8_t>((day / 10U) % 10U);
  output[7] = static_cast<uint8_t>(day % 10U);
}

}  // namespace FullGame
