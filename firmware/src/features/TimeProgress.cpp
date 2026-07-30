#include "TimeProgress.h"

namespace FullGame {

uint16_t calculateOfflineMinutes(
    int64_t savedEpochUtc, int64_t trustedEpochUtc,
    uint32_t poweredSeconds, bool &capped,
    bool &clockWentBackward) {
  capped = false;
  clockWentBackward = false;
  if (savedEpochUtc <= 0 || trustedEpochUtc <= 0) {
    return 0;
  }
  if (trustedEpochUtc < savedEpochUtc) {
    clockWentBackward = true;
    return 0;
  }
  const uint64_t elapsedSeconds =
      static_cast<uint64_t>(trustedEpochUtc - savedEpochUtc);
  if (elapsedSeconds <= poweredSeconds) {
    return 0;
  }
  const uint64_t offlineMinutes =
      (elapsedSeconds - poweredSeconds) / 60ULL;
  if (offlineMinutes > Balance::MAX_OFFLINE_GROWTH_MINUTES) {
    capped = true;
    return Balance::MAX_OFFLINE_GROWTH_MINUTES;
  }
  return static_cast<uint16_t>(offlineMinutes);
}

OfflineProgressReport applyTrustedTime(
    GameState &game, int64_t trustedEpochUtc,
    uint32_t poweredSeconds, ClockQuality quality) {
  OfflineProgressReport report = {};
  const bool wasTrusted =
      game.clockQuality == ClockQuality::Manual ||
      game.clockQuality == ClockQuality::Ntp;
  if (wasTrusted) {
    report.appliedMinutes = calculateOfflineMinutes(
        game.savedEpochUtc, trustedEpochUtc, poweredSeconds,
        report.capped, report.clockWentBackward);
    if (report.appliedMinutes > 0) {
      advanceActivePet(game, report.appliedMinutes, true);
    }
  }
  game.savedEpochUtc = trustedEpochUtc;
  game.clockQuality = quality;
  return report;
}

}  // namespace FullGame
