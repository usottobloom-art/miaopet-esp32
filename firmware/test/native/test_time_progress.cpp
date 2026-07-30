#include <cassert>
#include <iostream>

#include "../../src/features/TimeProgress.h"

int main() {
  using namespace FullGame;

  bool capped = false;
  bool backward = false;
  assert(calculateOfflineMinutes(
             1000, 1000 + 3 * 3600, 60,
             capped, backward) == 179);
  assert(!capped);
  assert(!backward);
  assert(calculateOfflineMinutes(
             2000, 1000, 0, capped, backward) == 0);
  assert(backward);

  GameState game = {};
  initializeGame(game, 2);
  game.savedEpochUtc = 1704067200LL;
  game.clockQuality = ClockQuality::Ntp;
  const uint8_t satietyBefore = activePet(game)->satiety;
  OfflineProgressReport report = applyTrustedTime(
      game, game.savedEpochUtc + 10 * 24 * 3600LL,
      0, ClockQuality::Ntp);
  assert(report.capped);
  assert(report.appliedMinutes ==
         Balance::MAX_OFFLINE_GROWTH_MINUTES);
  assert(activePet(game)->ageMinutes ==
         Balance::MAX_OFFLINE_GROWTH_MINUTES);
  assert(activePet(game)->satiety < satietyBefore);
  // Long power-off periods never force a previously awake pet to sleep.
  assert(activePet(game)->activity == Activity::Awake);
  // Care penalties stop after two hours even though age advances a day.
  assert(activePet(game)->satiety == 36);

  GameState unknownClock = {};
  initializeGame(unknownClock, 2);
  OfflineProgressReport firstSync = applyTrustedTime(
      unknownClock, 1785067200LL, 0, ClockQuality::Ntp);
  assert(firstSync.appliedMinutes == 0);
  assert(activePet(unknownClock)->ageMinutes == 0);

  std::cout << "Time progress tests passed\n";
  return 0;
}
