#pragma once

#include <cstdint>

#include "../content/BalanceProfile.h"
#include "../content/SpeciesCatalog.h"

namespace FullGame {

// Incremented only for product-content migrations. The V4 binary save
// schema remains unchanged so older saves can still be decoded first.
constexpr uint32_t CURRENT_GAME_CONTENT_VERSION = 2;

enum class Activity : uint8_t {
  Awake = 0,
  ManualRest = 1,
  AutoSleep = 2,
  NurseryFrozen = 3,
};

enum class ClockQuality : uint8_t {
  Unknown = 0,
  Estimated = 1,
  Manual = 2,
  Ntp = 3,
};

struct PetState {
  SpeciesId speciesId = INVALID_SPECIES_ID;
  SpeciesId preFusionSpeciesId = INVALID_SPECIES_ID;
  SpeciesId previousSpeciesId = INVALID_SPECIES_ID;
  uint8_t stage = 0;
  uint8_t satiety = 0;
  uint8_t power = 0;
  uint8_t mood = 0;
  uint8_t energy = 0;
  uint8_t cleanliness = 0;
  uint8_t poopCount = 0;
  bool injured = false;
  Activity activity = Activity::Awake;
  int8_t fusionPartnerSlot = -1;

  uint16_t experience = 0;
  uint32_t ageMinutes = 0;
  uint16_t trainingCount = 0;
  uint16_t battleCount = 0;
  uint16_t winCount = 0;
  uint16_t careMistakes = 0;
  uint16_t routeCooldownMin = 0;
  uint16_t nextPoopInMin = 0;

  uint16_t satietyAccumulatorMin = 0;
  uint16_t energyAccumulatorMin = 0;
  uint16_t starvingEnergyAccumulatorMin = 0;
  uint16_t starvingMoodAccumulatorMin = 0;
  uint16_t dirtyMoodAccumulatorMin = 0;
  uint16_t injuredMoodAccumulatorMin = 0;
  uint16_t dirtyAccumulatorMin = 0;
  uint16_t neglectAccumulatorMin = 0;
};

struct SlotState {
  bool unlocked = false;
  bool occupied = false;
  bool lockedByFusion = false;
  PetState pet = {};
};

struct GameState {
  uint32_t contentVersion = CURRENT_GAME_CONTENT_VERSION;
  uint8_t activeSlot = 0;
  uint8_t volume = 5;
  uint32_t randomState = 0x4D595DF4UL;
  int64_t savedEpochUtc = 0;
  int16_t timezoneMinutes = 8 * 60;
  ClockQuality clockQuality = ClockQuality::Unknown;
  bool autoSleepEnabled = true;
  SlotState slots[Balance::SLOT_COUNT] = {};
  uint8_t dex[Balance::DEX_BYTE_COUNT] = {};
};

enum class RuleResult : uint8_t {
  Ok = 0,
  NoActivePet,
  Sleeping,
  Injured,
  AlreadyFull,
  PowerFull,
  InsufficientEnergy,
  InsufficientSatiety,
  NothingToClean,
  TreatmentNotNeeded,
  InvalidSlot,
  SlotLocked,
  SlotEmpty,
  InvalidSpecies,
  InvalidPartner,
  CooldownActive,
  NoPreviousForm,
};

enum class FoodKind : uint8_t {
  Meal = 0,
  Snack = 1,
};

struct TrainingResult {
  RuleResult result = RuleResult::Ok;
  uint8_t powerGain = 0;
  uint8_t moodGain = 0;
};

struct BattleResult {
  RuleResult result = RuleResult::Ok;
  bool won = false;
  bool becameInjured = false;
  uint8_t experienceGain = 0;
};

}  // namespace FullGame
