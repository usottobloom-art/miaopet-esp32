#pragma once

#include "PetRules.h"

namespace FullGame {

struct OfflineProgressReport {
  uint16_t appliedMinutes = 0;
  bool capped = false;
  bool clockWentBackward = false;
};

uint16_t calculateOfflineMinutes(
    int64_t savedEpochUtc, int64_t trustedEpochUtc,
    uint32_t poweredSeconds, bool &capped,
    bool &clockWentBackward);

OfflineProgressReport applyTrustedTime(
    GameState &game, int64_t trustedEpochUtc,
    uint32_t poweredSeconds, ClockQuality quality);

}  // namespace FullGame
