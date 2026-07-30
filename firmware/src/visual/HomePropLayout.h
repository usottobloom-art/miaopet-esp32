#pragma once

#include <cstdint>

namespace FullGame {

constexpr uint8_t HOME_POOP_MAX = 4;
constexpr int8_t HOME_PET_WIDTH = 16;
constexpr int8_t HOME_POOP_WIDTH = 8;
constexpr int8_t HOME_POOP_HEIGHT = 8;
constexpr int8_t HOME_POOP_PITCH = 9;
constexpr int8_t HOME_DEFAULT_TRAVEL_X = 24;

constexpr uint8_t boundedHomePoopCount(uint8_t count) {
  return count > HOME_POOP_MAX ? HOME_POOP_MAX : count;
}

// Classic V-pet stacking: first at lower-right, second above it, third in the
// next column to the left. One empty pixel remains between every 8x8 icon, so
// multiple piles do not collapse into one unreadable 16x16 black mass.
constexpr int8_t homePoopX(uint8_t index) {
  return static_cast<int8_t>(32 - (index / 2U) * HOME_POOP_PITCH);
}

constexpr int8_t homePoopY(uint8_t index) {
  return (index & 1U) == 0U ? 16 : 7;
}

// A 16px pet whose x coordinate stays at or below this value can never cover
// the nearest pile. One or two piles still leave most of the screen for roam.
constexpr int8_t homeTravelMaxXForPoops(uint8_t count) {
  return boundedHomePoopCount(count) == 0
             ? HOME_DEFAULT_TRAVEL_X
             : static_cast<int8_t>(
                   homePoopX(
                       boundedHomePoopCount(count) > 2 ? 2 : 0) -
                   HOME_PET_WIDTH);
}

static_assert(homeTravelMaxXForPoops(1) + HOME_PET_WIDTH <=
                  homePoopX(0),
              "one poop must stay outside pet travel");
static_assert(homeTravelMaxXForPoops(2) + HOME_PET_WIDTH <=
                  homePoopX(0),
              "two stacked poops must stay outside pet travel");
static_assert(homeTravelMaxXForPoops(3) + HOME_PET_WIDTH <=
                  homePoopX(2),
              "three poops must stay outside pet travel");
static_assert(homeTravelMaxXForPoops(4) + HOME_PET_WIDTH <=
                  homePoopX(2),
              "four poops must stay outside pet travel");

}  // namespace FullGame
