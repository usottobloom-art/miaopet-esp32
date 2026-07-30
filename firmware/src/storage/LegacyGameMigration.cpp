#include "LegacyGameMigration.h"

#include <limits>

#include "../GameLogic/GameBalance.h"
#include "../features/PetRules.h"

namespace FullGame {
namespace {

template <typename T>
T bounded(T value, T maximum) {
  return value > maximum ? maximum : value;
}

uint8_t invertedPercent(uint8_t value, uint8_t maximum) {
  if (maximum == 0) {
    return Balance::STAT_MAX;
  }
  const uint8_t normalized = bounded<uint8_t>(value, maximum);
  return static_cast<uint8_t>(
      (maximum - normalized) * Balance::STAT_MAX / maximum);
}

uint8_t directPercent(uint8_t value, uint8_t maximum) {
  if (maximum == 0) {
    return 0;
  }
  return static_cast<uint8_t>(
      bounded<uint8_t>(value, maximum) *
      Balance::STAT_MAX / maximum);
}

Activity migrateActivity(uint8_t activity) {
  switch (activity) {
    case ACTIVITY_MANUAL_REST:
      return Activity::ManualRest;
    case ACTIVITY_AUTO_SLEEP:
      return Activity::AutoSleep;
    default:
      return Activity::Awake;
  }
}

ClockQuality migrateClockQuality(uint8_t quality) {
  switch (quality) {
    case TIME_QUALITY_MANUAL:
      return ClockQuality::Manual;
    case TIME_QUALITY_NTP:
      return ClockQuality::Ntp;
    default:
      return ClockQuality::Unknown;
  }
}

}  // namespace

bool migrateLegacyDigimon(const Digimon &legacy,
                          GameState &game) {
  SpeciesId species =
      isValidSpeciesId(legacy.getDigimonIndex())
          ? legacy.getDigimonIndex()
          : 0;
  // Preserve validated legacy stats and map any out-of-range content ID to
  // the first public family. Legacy storage is never modified in place.
  initializeGame(game, species);
  PetState *pet = activePet(game);
  if (pet == nullptr) {
    return false;
  }

  pet->satiety = invertedPercent(
      legacy.getHunger(), GameBalance::HUNGER_MAX);
  pet->power = directPercent(
      legacy.getStrength(), GameBalance::STRENGTH_MAX);
  pet->mood = directPercent(
      legacy.getEffort(), GameBalance::EFFORT_MAX);
  pet->energy = invertedPercent(
      legacy.getFatigue(), GameBalance::FATIGUE_MAX);
  pet->poopCount = bounded<uint8_t>(
      legacy.getNumberOfPoops(), Balance::POOP_MAX);
  pet->cleanliness = static_cast<uint8_t>(
      Balance::STAT_MAX -
      pet->poopCount * Balance::STAT_MAX /
          Balance::POOP_MAX);
  pet->activity = migrateActivity(legacy.getActivityState());
  pet->experience = static_cast<uint16_t>(
      bounded<uint32_t>(legacy.getExperience(),
                        std::numeric_limits<uint16_t>::max()));
  const uint64_t ageMinutes =
      static_cast<uint64_t>(legacy.getAge()) * 24ULL * 60ULL +
      legacy.getAgeTimer() / 60000UL;
  pet->ageMinutes = static_cast<uint32_t>(
      ageMinutes > std::numeric_limits<uint32_t>::max()
          ? std::numeric_limits<uint32_t>::max()
          : ageMinutes);
  pet->trainingCount = legacy.getTrainingCounter();
  pet->battleCount = legacy.getSingleBattles();
  pet->winCount = legacy.getSingleWins();
  pet->careMistakes = legacy.getCareMistakes();

  game.savedEpochUtc = legacy.getSavedEpochUtc();
  game.timezoneMinutes = legacy.getTimezoneMinutes();
  game.clockQuality =
      migrateClockQuality(legacy.getTimeQuality());
  game.autoSleepEnabled = legacy.getAutoSleepEnabled();
  normalizeGameState(game);
  markDexSeen(game, pet->speciesId);
  return validateGameState(game);
}

}  // namespace FullGame
