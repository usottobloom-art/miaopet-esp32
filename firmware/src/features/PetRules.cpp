#include "PetRules.h"

#include <limits>

namespace FullGame {
namespace {

template <typename T>
T saturatingAdd(T value, T amount, T maximum) {
  return amount > maximum - value ? maximum
                                  : static_cast<T>(value + amount);
}

template <typename T>
T saturatingSubtract(T value, T amount) {
  return amount >= value ? 0 : static_cast<T>(value - amount);
}

uint32_t nextRandom(GameState &game) {
  game.randomState =
      game.randomState * 1664525UL + 1013904223UL;
  return game.randomState;
}

bool chance(GameState &game, uint8_t percent) {
  return nextRandom(game) % 100UL < percent;
}

uint16_t randomizedPoopMinutes(GameState &game, uint8_t stage) {
  if (stage >= STAGE_COUNT) {
    stage = 0;
  }
  const uint16_t base = Balance::POOP_BASE_MINUTES[stage];
  const int16_t spread = static_cast<int16_t>(
      nextRandom(game) % 21UL) - 10;
  const int32_t adjusted =
      static_cast<int32_t>(base) +
      static_cast<int32_t>(base) * spread / 100;
  return adjusted < 1 ? 1 : static_cast<uint16_t>(adjusted);
}

void initializePet(GameState &game, PetState &pet,
                   SpeciesId speciesId) {
  pet = {};
  pet.speciesId = speciesId;
  const SpeciesDefinition *definition = speciesById(speciesId);
  pet.stage =
      definition == nullptr ? 0
                            : static_cast<uint8_t>(definition->stage);
  pet.satiety = Balance::INITIAL_SATIETY;
  pet.power = Balance::INITIAL_POWER;
  pet.mood = Balance::INITIAL_MOOD;
  pet.energy = Balance::INITIAL_ENERGY;
  pet.cleanliness = Balance::INITIAL_CLEANLINESS;
  pet.nextPoopInMin = randomizedPoopMinutes(game, pet.stage);
}

void clampPet(PetState &pet) {
  pet.stage = pet.stage < STAGE_COUNT ? pet.stage : 0;
  pet.satiety =
      pet.satiety > Balance::STAT_MAX ? Balance::STAT_MAX
                                      : pet.satiety;
  pet.power =
      pet.power > Balance::STAT_MAX ? Balance::STAT_MAX : pet.power;
  pet.mood =
      pet.mood > Balance::STAT_MAX ? Balance::STAT_MAX : pet.mood;
  pet.energy =
      pet.energy > Balance::STAT_MAX ? Balance::STAT_MAX
                                     : pet.energy;
  pet.cleanliness =
      pet.cleanliness > Balance::STAT_MAX
          ? Balance::STAT_MAX
          : pet.cleanliness;
  pet.poopCount =
      pet.poopCount > Balance::POOP_MAX ? Balance::POOP_MAX
                                       : pet.poopCount;
  if (pet.winCount > pet.battleCount) {
    pet.winCount = pet.battleCount;
  }
  if (pet.fusionPartnerSlot < -1 ||
      pet.fusionPartnerSlot >= Balance::SLOT_COUNT) {
    pet.fusionPartnerSlot = -1;
  }
}

void consumeInterval(uint16_t &accumulator, uint16_t interval,
                     uint8_t amount, uint8_t &value,
                     bool increase) {
  if (interval == 0) {
    return;
  }
  while (accumulator >= interval) {
    accumulator -= interval;
    value = increase
                ? saturatingAdd<uint8_t>(
                      value, amount, Balance::STAT_MAX)
                : saturatingSubtract<uint8_t>(value, amount);
  }
}

void addAccumulator(uint16_t &accumulator, uint32_t minutes) {
  accumulator = saturatingAdd<uint16_t>(
      accumulator,
      minutes > UINT16_MAX ? UINT16_MAX
                           : static_cast<uint16_t>(minutes),
      UINT16_MAX);
}

void updateNeglect(PetState &pet, uint32_t minutes) {
  const bool severe =
      pet.satiety == 0 || pet.cleanliness == 0;
  if (!severe) {
    pet.neglectAccumulatorMin = 0;
    return;
  }
  addAccumulator(pet.neglectAccumulatorMin, minutes);
  if (pet.neglectAccumulatorMin <
      Balance::NEGLECT_FIRST_MISTAKE_MIN) {
    return;
  }
  pet.neglectAccumulatorMin -=
      Balance::NEGLECT_FIRST_MISTAKE_MIN;
  pet.careMistakes = saturatingAdd<uint16_t>(
      pet.careMistakes, 1, UINT16_MAX);
  while (pet.neglectAccumulatorMin >=
         Balance::NEGLECT_REPEAT_MISTAKE_MIN) {
    pet.neglectAccumulatorMin -=
        Balance::NEGLECT_REPEAT_MISTAKE_MIN;
    pet.careMistakes = saturatingAdd<uint16_t>(
        pet.careMistakes, 1, UINT16_MAX);
  }
}

void advanceCareMinute(GameState &game, PetState &pet) {
  const bool sleeping =
      pet.activity == Activity::ManualRest ||
      pet.activity == Activity::AutoSleep;

  addAccumulator(pet.satietyAccumulatorMin, 1);
  consumeInterval(
      pet.satietyAccumulatorMin,
      sleeping ? Balance::SLEEP_SATIETY_INTERVAL_MIN
               : Balance::AWAKE_SATIETY_INTERVAL_MIN,
      sleeping ? Balance::SLEEP_SATIETY_LOSS
               : Balance::AWAKE_SATIETY_LOSS,
      pet.satiety, false);

  if (pet.satiety > 0) {
    addAccumulator(pet.energyAccumulatorMin, 1);
    consumeInterval(
        pet.energyAccumulatorMin,
        sleeping ? Balance::SLEEP_ENERGY_INTERVAL_MIN
                 : Balance::AWAKE_ENERGY_INTERVAL_MIN,
        sleeping ? Balance::SLEEP_ENERGY_GAIN
                 : Balance::AWAKE_ENERGY_GAIN,
        pet.energy, true);
    pet.starvingEnergyAccumulatorMin = 0;
  } else {
    addAccumulator(pet.starvingEnergyAccumulatorMin, 1);
    consumeInterval(
        pet.starvingEnergyAccumulatorMin,
        Balance::STARVING_ENERGY_INTERVAL_MIN,
        Balance::STARVING_ENERGY_LOSS, pet.energy, false);
  }

  if (pet.satiety == 0) {
    addAccumulator(pet.starvingMoodAccumulatorMin, 1);
    consumeInterval(
        pet.starvingMoodAccumulatorMin,
        Balance::STARVING_MOOD_INTERVAL_MIN,
        Balance::STARVING_MOOD_LOSS, pet.mood, false);
  } else {
    pet.starvingMoodAccumulatorMin = 0;
  }

  if (pet.cleanliness == 0) {
    addAccumulator(pet.dirtyMoodAccumulatorMin, 1);
    consumeInterval(
        pet.dirtyMoodAccumulatorMin,
        Balance::DIRTY_MOOD_INTERVAL_MIN,
        Balance::DIRTY_MOOD_LOSS, pet.mood, false);
  } else {
    pet.dirtyMoodAccumulatorMin = 0;
  }

  if (pet.injured) {
    addAccumulator(pet.injuredMoodAccumulatorMin, 1);
    consumeInterval(
        pet.injuredMoodAccumulatorMin,
        Balance::INJURED_MOOD_INTERVAL_MIN,
        Balance::INJURED_MOOD_LOSS, pet.mood, false);
  } else {
    pet.injuredMoodAccumulatorMin = 0;
  }

  if (pet.poopCount > 0) {
    addAccumulator(pet.dirtyAccumulatorMin, 1);
    while (pet.dirtyAccumulatorMin >=
           Balance::DIRTY_TICK_INTERVAL_MIN) {
      pet.dirtyAccumulatorMin -=
          Balance::DIRTY_TICK_INTERVAL_MIN;
      pet.cleanliness = saturatingSubtract<uint8_t>(
          pet.cleanliness, pet.poopCount);
    }
  } else {
    pet.dirtyAccumulatorMin = 0;
  }

  if (!sleeping) {
    if (pet.nextPoopInMin > 0) {
      pet.nextPoopInMin--;
    }
    if (pet.nextPoopInMin == 0) {
      pet.poopCount = saturatingAdd<uint8_t>(
          pet.poopCount, 1, Balance::POOP_MAX);
      pet.cleanliness = saturatingSubtract<uint8_t>(
          pet.cleanliness, Balance::POOP_CLEANLINESS_IMPACT);
      pet.nextPoopInMin =
          randomizedPoopMinutes(game, pet.stage);
    }
  }

  updateNeglect(pet, 1);

  // Manual rest finishes when energy is full. Scheduled night sleep remains
  // asleep until the clock service reaches the 08:00 wake boundary.
  if (pet.activity == Activity::ManualRest &&
      pet.energy == Balance::STAT_MAX) {
    pet.activity = Activity::Awake;
    pet.energyAccumulatorMin = 0;
  }
}

RuleResult requireActiveActionPet(GameState &game, PetState *&pet) {
  pet = activePet(game);
  if (pet == nullptr) {
    return RuleResult::NoActivePet;
  }
  if (pet->activity != Activity::Awake) {
    return RuleResult::Sleeping;
  }
  return RuleResult::Ok;
}

}  // namespace

void initializeGame(GameState &game, SpeciesId starterId) {
  game = {};
  game.contentVersion = CURRENT_GAME_CONTENT_VERSION;
  game.volume = 5;
  game.randomState = 0x4D595DF4UL;
  game.slots[0].unlocked = true;
  game.slots[0].occupied = true;
  initializePet(game, game.slots[0].pet,
                isValidSpeciesId(starterId) ? starterId : 0);
  game.activeSlot = 0;
  markDexSeen(game, game.slots[0].pet.speciesId);
}

void startNewGamePreservingSettings(GameState &game,
                                    SpeciesId starterId) {
  const uint8_t volume = game.volume;
  const int64_t savedEpoch = game.savedEpochUtc;
  const int16_t timezone = game.timezoneMinutes;
  const ClockQuality clockQuality = game.clockQuality;
  const bool autoSleep = game.autoSleepEnabled;
  initializeGame(game, starterId);
  game.volume = volume;
  game.savedEpochUtc = savedEpoch;
  game.timezoneMinutes = timezone;
  game.clockQuality = clockQuality;
  game.autoSleepEnabled = autoSleep;
}

bool validateGameState(const GameState &game) {
  constexpr int64_t MIN_VALID_EPOCH = 1704067200LL;
  constexpr int64_t MAX_VALID_EPOCH = 4133980800LL;
  const bool epochValid =
      game.savedEpochUtc == 0 ||
      (game.savedEpochUtc >= MIN_VALID_EPOCH &&
       game.savedEpochUtc < MAX_VALID_EPOCH);
  if (game.activeSlot >= Balance::SLOT_COUNT ||
      !game.slots[game.activeSlot].unlocked ||
      !game.slots[game.activeSlot].occupied ||
      game.volume > 10 ||
      game.timezoneMinutes < -12 * 60 ||
      game.timezoneMinutes > 14 * 60 ||
      static_cast<uint8_t>(game.clockQuality) >
          static_cast<uint8_t>(ClockQuality::Ntp) ||
      !epochValid) {
    return false;
  }
  for (uint8_t index = 0; index < Balance::SLOT_COUNT; ++index) {
    const SlotState &slot = game.slots[index];
    if (!slot.occupied) {
      if (slot.lockedByFusion) {
        return false;
      }
      continue;
    }
    const PetState &pet = slot.pet;
    if (!isValidSpeciesId(pet.speciesId) ||
        (pet.preFusionSpeciesId != INVALID_SPECIES_ID &&
         !isValidSpeciesId(pet.preFusionSpeciesId)) ||
        (pet.previousSpeciesId != INVALID_SPECIES_ID &&
         !isValidSpeciesId(pet.previousSpeciesId)) ||
        pet.stage >= STAGE_COUNT ||
        pet.satiety > Balance::STAT_MAX ||
        pet.power > Balance::STAT_MAX ||
        pet.mood > Balance::STAT_MAX ||
        pet.energy > Balance::STAT_MAX ||
        pet.cleanliness > Balance::STAT_MAX ||
        pet.poopCount > Balance::POOP_MAX ||
        pet.winCount > pet.battleCount ||
        pet.fusionPartnerSlot >= Balance::SLOT_COUNT) {
      return false;
    }
    if (pet.fusionPartnerSlot >= 0) {
      const uint8_t partner =
          static_cast<uint8_t>(pet.fusionPartnerSlot);
      if (partner == index ||
          !game.slots[partner].occupied ||
          !game.slots[partner].lockedByFusion) {
        return false;
      }
    }
  }
  return true;
}

void normalizeGameState(GameState &game) {
  if (game.volume > 10) {
    game.volume = 10;
  }
  for (uint8_t index = 0; index < Balance::SLOT_COUNT; ++index) {
    SlotState &slot = game.slots[index];
    if (!slot.occupied) {
      slot.lockedByFusion = false;
      continue;
    }
    clampPet(slot.pet);
    const SpeciesDefinition *definition =
        speciesById(slot.pet.speciesId);
    if (definition != nullptr) {
      slot.pet.stage =
          static_cast<uint8_t>(definition->stage);
    }
  }
  if (game.activeSlot >= Balance::SLOT_COUNT ||
      !game.slots[game.activeSlot].unlocked ||
      !game.slots[game.activeSlot].occupied ||
      game.slots[game.activeSlot].lockedByFusion) {
    for (uint8_t index = 0; index < Balance::SLOT_COUNT; ++index) {
      if (game.slots[index].unlocked &&
          game.slots[index].occupied &&
          !game.slots[index].lockedByFusion) {
        game.activeSlot = index;
        break;
      }
    }
  }
}

bool migrateGameContent(GameState &game) {
  if (game.contentVersion >= CURRENT_GAME_CONTENT_VERSION) {
    return false;
  }

  // Public content versions keep stable IDs. Older validated saves only need
  // normalization against the current stat and slot bounds.
  game.contentVersion = CURRENT_GAME_CONTENT_VERSION;
  normalizeGameState(game);
  return true;
}

PetState *activePet(GameState &game) {
  if (game.activeSlot >= Balance::SLOT_COUNT) {
    return nullptr;
  }
  SlotState &slot = game.slots[game.activeSlot];
  return slot.unlocked && slot.occupied &&
                 !slot.lockedByFusion
             ? &slot.pet
             : nullptr;
}

const PetState *activePet(const GameState &game) {
  if (game.activeSlot >= Balance::SLOT_COUNT) {
    return nullptr;
  }
  const SlotState &slot = game.slots[game.activeSlot];
  return slot.unlocked && slot.occupied &&
                 !slot.lockedByFusion
             ? &slot.pet
             : nullptr;
}

void advanceActivePet(GameState &game, uint32_t elapsedMinutes,
                      bool applyCareSimulation) {
  PetState *pet = activePet(game);
  if (pet == nullptr) {
    return;
  }

  pet->ageMinutes = saturatingAdd<uint32_t>(
      pet->ageMinutes, elapsedMinutes, UINT32_MAX);
  pet->routeCooldownMin =
      saturatingSubtract<uint16_t>(
          pet->routeCooldownMin,
          elapsedMinutes > UINT16_MAX
              ? UINT16_MAX
              : static_cast<uint16_t>(elapsedMinutes));

  if (!applyCareSimulation) {
    return;
  }
  const uint32_t careMinutes =
      elapsedMinutes > Balance::MAX_OFFLINE_CARE_MINUTES
          ? Balance::MAX_OFFLINE_CARE_MINUTES
          : elapsedMinutes;
  for (uint32_t minute = 0; minute < careMinutes; ++minute) {
    advanceCareMinute(game, *pet);
  }
  // Do not silently force an awake pet to sleep just because the device was
  // powered off for more than the two-hour care-simulation window. Scheduled
  // sleep is applied only by the clock-aware service when that option is on.
}

RuleResult feed(GameState &game, FoodKind kind) {
  PetState *pet = nullptr;
  RuleResult result = requireActiveActionPet(game, pet);
  if (result != RuleResult::Ok) {
    return result;
  }
  if (pet->satiety > 90) {
    return RuleResult::AlreadyFull;
  }
  if (kind == FoodKind::Meal) {
    pet->satiety = saturatingAdd<uint8_t>(
        pet->satiety, Balance::MEAL_SATIETY_GAIN,
        Balance::STAT_MAX);
    pet->mood = saturatingAdd<uint8_t>(
        pet->mood, Balance::MEAL_MOOD_GAIN,
        Balance::STAT_MAX);
    if (chance(game, Balance::MEAL_POOP_CHANCE_PERCENT)) {
      pet->poopCount = saturatingAdd<uint8_t>(
          pet->poopCount, 1, Balance::POOP_MAX);
    }
  } else {
    pet->satiety = saturatingAdd<uint8_t>(
        pet->satiety, Balance::SNACK_SATIETY_GAIN,
        Balance::STAT_MAX);
    pet->mood = saturatingAdd<uint8_t>(
        pet->mood, Balance::SNACK_MOOD_GAIN,
        Balance::STAT_MAX);
  }
  return RuleResult::Ok;
}

RuleResult clean(GameState &game) {
  PetState *pet = activePet(game);
  if (pet == nullptr) {
    return RuleResult::NoActivePet;
  }
  if (pet->poopCount == 0) {
    return RuleResult::NothingToClean;
  }
  pet->poopCount = 0;
  pet->cleanliness = Balance::STAT_MAX;
  pet->mood = saturatingAdd<uint8_t>(
      pet->mood, 2, Balance::STAT_MAX);
  pet->dirtyAccumulatorMin = 0;
  pet->dirtyMoodAccumulatorMin = 0;
  return RuleResult::Ok;
}

RuleResult treat(GameState &game) {
  PetState *pet = activePet(game);
  if (pet == nullptr) {
    return RuleResult::NoActivePet;
  }
  if (!pet->injured) {
    return RuleResult::TreatmentNotNeeded;
  }
  pet->injured = false;
  pet->mood = saturatingSubtract<uint8_t>(pet->mood, 2);
  pet->injuredMoodAccumulatorMin = 0;
  return RuleResult::Ok;
}

RuleResult startRest(GameState &game, bool automatic) {
  PetState *pet = activePet(game);
  if (pet == nullptr) {
    return RuleResult::NoActivePet;
  }
  if (!automatic && pet->energy >= Balance::STAT_MAX) {
    return RuleResult::AlreadyFull;
  }
  pet->activity =
      automatic ? Activity::AutoSleep
                : Activity::ManualRest;
  pet->energyAccumulatorMin = 0;
  return RuleResult::Ok;
}

RuleResult wake(GameState &game) {
  PetState *pet = activePet(game);
  if (pet == nullptr) {
    return RuleResult::NoActivePet;
  }
  pet->activity = Activity::Awake;
  pet->energyAccumulatorMin = 0;
  return RuleResult::Ok;
}

TrainingResult train(GameState &game) {
  TrainingResult result = {};
  PetState *pet = nullptr;
  result.result = requireActiveActionPet(game, pet);
  if (result.result != RuleResult::Ok) {
    return result;
  }
  if (pet->injured) {
    result.result = RuleResult::Injured;
    return result;
  }
  if (pet->power >= Balance::STAT_MAX) {
    result.result = RuleResult::PowerFull;
    return result;
  }
  if (pet->energy < Balance::TRAINING_ENERGY_COST) {
    result.result = RuleResult::InsufficientEnergy;
    return result;
  }
  if (pet->satiety < Balance::TRAINING_MIN_SATIETY) {
    result.result = RuleResult::InsufficientSatiety;
    return result;
  }

  pet->energy -= Balance::TRAINING_ENERGY_COST;
  pet->satiety -= Balance::TRAINING_SATIETY_COST;
  // Training is a direct V-pet action: resources are checked once, the short
  // slime animation plays, and a stable reward is granted. No hidden timing
  // grade or progress-bar skill check remains.
  result.powerGain = Balance::TRAINING_POWER_GAIN;
  result.moodGain = Balance::TRAINING_MOOD_GAIN;
  pet->power = saturatingAdd<uint8_t>(
      pet->power, result.powerGain, Balance::STAT_MAX);
  pet->mood = saturatingAdd<uint8_t>(
      pet->mood, result.moodGain, Balance::STAT_MAX);
  pet->trainingCount = saturatingAdd<uint16_t>(
      pet->trainingCount, 1, UINT16_MAX);
  return result;
}

BattleResult resolveBattle(GameState &game, bool won) {
  BattleResult result = {};
  PetState *pet = nullptr;
  result.result = requireActiveActionPet(game, pet);
  if (result.result != RuleResult::Ok) {
    return result;
  }
  if (pet->injured) {
    result.result = RuleResult::Injured;
    return result;
  }
  if (pet->energy < Balance::BATTLE_ENERGY_COST) {
    result.result = RuleResult::InsufficientEnergy;
    return result;
  }
  if (pet->satiety < Balance::BATTLE_MIN_SATIETY) {
    result.result = RuleResult::InsufficientSatiety;
    return result;
  }

  pet->energy -= Balance::BATTLE_ENERGY_COST;
  pet->satiety -= Balance::BATTLE_SATIETY_COST;
  pet->battleCount = saturatingAdd<uint16_t>(
      pet->battleCount, 1, UINT16_MAX);
  result.won = won;
  if (won) {
    pet->winCount = saturatingAdd<uint16_t>(
        pet->winCount, 1, pet->battleCount);
    result.experienceGain = Balance::BATTLE_WIN_XP;
    pet->mood = saturatingAdd<uint8_t>(
        pet->mood, Balance::BATTLE_WIN_MOOD,
        Balance::STAT_MAX);
  } else {
    result.experienceGain = Balance::BATTLE_LOSS_XP;
    pet->mood = saturatingSubtract<uint8_t>(
        pet->mood, Balance::BATTLE_LOSS_MOOD);
    result.becameInjured =
        chance(game,
               Balance::BATTLE_LOSS_INJURY_CHANCE_PERCENT);
    if (result.becameInjured) {
      pet->injured = true;
    }
  }
  pet->experience = saturatingAdd<uint16_t>(
      pet->experience, result.experienceGain, UINT16_MAX);
  return result;
}

RuleResult switchActiveSlot(GameState &game, uint8_t slot) {
  if (slot >= Balance::SLOT_COUNT) {
    return RuleResult::InvalidSlot;
  }
  if (!game.slots[slot].unlocked) {
    return RuleResult::InvalidSlot;
  }
  if (!game.slots[slot].occupied) {
    return RuleResult::SlotEmpty;
  }
  if (game.slots[slot].lockedByFusion) {
    return RuleResult::SlotLocked;
  }
  game.activeSlot = slot;
  return RuleResult::Ok;
}

RuleResult evolveActivePet(GameState &game, SpeciesId target,
                           uint16_t cooldownMinutes) {
  PetState *pet = activePet(game);
  const SpeciesDefinition *definition = speciesById(target);
  if (pet == nullptr) {
    return RuleResult::NoActivePet;
  }
  if (definition == nullptr) {
    return RuleResult::InvalidSpecies;
  }
  if (pet->injured) {
    return RuleResult::Injured;
  }
  if (pet->routeCooldownMin > 0) {
    return RuleResult::CooldownActive;
  }
  if (pet->fusionPartnerSlot >= 0) {
    return RuleResult::InvalidPartner;
  }
  pet->previousSpeciesId = pet->speciesId;
  pet->speciesId = target;
  pet->stage = static_cast<uint8_t>(definition->stage);
  pet->routeCooldownMin = cooldownMinutes;
  pet->careMistakes = 0;
  const uint16_t floor =
      Balance::STAGE_XP_FLOOR[pet->stage];
  if (pet->experience < floor) {
    pet->experience = floor;
  }
  markDexSeen(game, target);
  updateSlotUnlocks(game);
  return RuleResult::Ok;
}

RuleResult degenerateActivePet(GameState &game,
                               uint16_t cooldownMinutes) {
  PetState *pet = activePet(game);
  if (pet == nullptr) {
    return RuleResult::NoActivePet;
  }
  if (pet->routeCooldownMin > 0) {
    return RuleResult::CooldownActive;
  }
  if (pet->fusionPartnerSlot >= 0) {
    return RuleResult::InvalidPartner;
  }
  const SpeciesDefinition *previous =
      speciesById(pet->previousSpeciesId);
  if (previous == nullptr) {
    return RuleResult::NoPreviousForm;
  }
  pet->speciesId = previous->id;
  pet->stage = static_cast<uint8_t>(previous->stage);
  pet->previousSpeciesId = INVALID_SPECIES_ID;
  pet->routeCooldownMin = cooldownMinutes;
  pet->careMistakes = 0;
  markDexSeen(game, pet->speciesId);
  return RuleResult::Ok;
}

RuleResult fuseActivePet(GameState &game, uint8_t partnerSlot,
                         SpeciesId target,
                         uint16_t cooldownMinutes) {
  PetState *pet = activePet(game);
  const SpeciesDefinition *definition = speciesById(target);
  if (pet == nullptr) {
    return RuleResult::NoActivePet;
  }
  if (definition == nullptr) {
    return RuleResult::InvalidSpecies;
  }
  if (partnerSlot >= Balance::SLOT_COUNT ||
      partnerSlot == game.activeSlot) {
    return RuleResult::InvalidPartner;
  }
  SlotState &partner = game.slots[partnerSlot];
  if (!partner.unlocked || !partner.occupied ||
      partner.lockedByFusion ||
      partner.pet.fusionPartnerSlot >= 0) {
    return RuleResult::InvalidPartner;
  }
  if (pet->injured || partner.pet.injured) {
    return RuleResult::Injured;
  }
  if (pet->routeCooldownMin > 0) {
    return RuleResult::CooldownActive;
  }
  pet->preFusionSpeciesId = pet->speciesId;
  pet->fusionPartnerSlot = static_cast<int8_t>(partnerSlot);
  pet->speciesId = target;
  pet->stage = static_cast<uint8_t>(definition->stage);
  pet->routeCooldownMin = cooldownMinutes;
  partner.lockedByFusion = true;
  partner.pet.activity = Activity::NurseryFrozen;
  markDexSeen(game, target);
  updateSlotUnlocks(game);
  return RuleResult::Ok;
}

RuleResult unfuseActivePet(GameState &game) {
  PetState *pet = activePet(game);
  if (pet == nullptr) {
    return RuleResult::NoActivePet;
  }
  if (pet->fusionPartnerSlot < 0 ||
      pet->preFusionSpeciesId == INVALID_SPECIES_ID) {
    return RuleResult::InvalidPartner;
  }
  const uint8_t partnerSlot =
      static_cast<uint8_t>(pet->fusionPartnerSlot);
  if (partnerSlot >= Balance::SLOT_COUNT) {
    return RuleResult::InvalidPartner;
  }
  SlotState &partner = game.slots[partnerSlot];
  const SpeciesDefinition *original =
      speciesById(pet->preFusionSpeciesId);
  if (!partner.occupied || !partner.lockedByFusion ||
      original == nullptr) {
    return RuleResult::InvalidPartner;
  }
  pet->speciesId = original->id;
  pet->stage = static_cast<uint8_t>(original->stage);
  pet->preFusionSpeciesId = INVALID_SPECIES_ID;
  pet->fusionPartnerSlot = -1;
  partner.lockedByFusion = false;
  partner.pet.activity = Activity::Awake;
  return RuleResult::Ok;
}

bool dexSeen(const GameState &game, SpeciesId id) {
  if (!isValidSpeciesId(id)) {
    return false;
  }
  return (game.dex[id / 8] & (1U << (id % 8))) != 0;
}

void markDexSeen(GameState &game, SpeciesId id) {
  if (!isValidSpeciesId(id)) {
    return;
  }
  game.dex[id / 8] |= static_cast<uint8_t>(1U << (id % 8));
}

uint16_t dexSeenCount(const GameState &game) {
  uint16_t count = 0;
  for (uint16_t id = 0; id < SPECIES_COUNT; ++id) {
    if (dexSeen(game, id)) {
      ++count;
    }
  }
  return count;
}

uint32_t nextGameRandom(GameState &game) {
  return nextRandom(game);
}

void updateSlotUnlocks(GameState &game) {
  uint8_t highestStage = 0;
  for (uint8_t index = 0; index < Balance::SLOT_COUNT; ++index) {
    if (game.slots[index].occupied &&
        game.slots[index].pet.stage > highestStage) {
      highestStage = game.slots[index].pet.stage;
    }
  }
  game.slots[0].unlocked = true;
  if (highestStage >= static_cast<uint8_t>(PetStage::Rookie)) {
    game.slots[1].unlocked = true;
  }
  if (highestStage >= static_cast<uint8_t>(PetStage::Champion)) {
    game.slots[2].unlocked = true;
  }
  const uint16_t seen = dexSeenCount(game);
  if (seen >= 25) {
    game.slots[3].unlocked = true;
  }
  if (seen >= 50) {
    game.slots[4].unlocked = true;
  }
}

RuleResult hatchPetInSlot(GameState &game, uint8_t slot,
                          SpeciesId speciesId) {
  if (slot >= Balance::SLOT_COUNT ||
      !game.slots[slot].unlocked) {
    return RuleResult::InvalidSlot;
  }
  if (game.slots[slot].occupied) {
    return RuleResult::SlotLocked;
  }
  if (!isValidSpeciesId(speciesId)) {
    return RuleResult::InvalidSpecies;
  }
  initializePet(game, game.slots[slot].pet, speciesId);
  game.slots[slot].occupied = true;
  game.slots[slot].lockedByFusion = false;
  markDexSeen(game, speciesId);
  updateSlotUnlocks(game);
  return RuleResult::Ok;
}

}  // namespace FullGame
