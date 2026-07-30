#pragma once

#include <cstdint>

namespace FullGame {

constexpr int64_t MIN_BUILD_TIME_EPOCH_UTC = 1704067200LL;

// A build-time seed is applied only when it advances the saved clock.  That
// makes the first boot after flashing use the Mac's current time, while later
// reboots continue from the newer saved epoch instead of jumping backwards to
// the original build minute.
constexpr bool shouldApplyBuildTimeSeed(
    int64_t savedEpochUtc, int64_t buildEpochUtc) {
  return buildEpochUtc >= MIN_BUILD_TIME_EPOCH_UTC &&
         buildEpochUtc > savedEpochUtc;
}

constexpr bool validBuildTimezoneMinutes(int32_t minutes) {
  return minutes >= -12 * 60 && minutes <= 14 * 60;
}

}  // namespace FullGame
