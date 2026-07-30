#include <cassert>
#include <iostream>

#include "../../src/features/PetRules.h"

int main() {
  using namespace FullGame;

  GameState game = {};
  initializeGame(game, 0);
  assert(validateGameState(game));
  assert(game.activeSlot == 0);
  assert(activePet(game)->speciesId == 0);
  assert(activePet(game)->satiety == Balance::INITIAL_SATIETY);
  assert(activePet(game)->mood == Balance::INITIAL_MOOD);
  assert(dexSeen(game, 0));

  advanceActivePet(game, 10);
  assert(activePet(game)->ageMinutes == 10);
  assert(activePet(game)->satiety ==
         Balance::INITIAL_SATIETY - 2);
  assert(activePet(game)->energy >=
         Balance::INITIAL_ENERGY);

  assert(feed(game, FoodKind::Meal) == RuleResult::Ok);
  assert(activePet(game)->satiety > Balance::INITIAL_SATIETY);

  const uint8_t energyBeforeTraining = activePet(game)->energy;
  const TrainingResult training =
      train(game);
  assert(training.result == RuleResult::Ok);
  assert(training.powerGain == Balance::TRAINING_POWER_GAIN);
  assert(training.moodGain == Balance::TRAINING_MOOD_GAIN);
  assert(activePet(game)->power == Balance::TRAINING_POWER_GAIN);
  assert(activePet(game)->energy ==
         energyBeforeTraining -
             Balance::TRAINING_ENERGY_COST);

  activePet(game)->satiety = 100;
  activePet(game)->energy = 100;
  const BattleResult win = resolveBattle(game, true);
  assert(win.result == RuleResult::Ok);
  assert(win.won);
  assert(win.experienceGain == Balance::BATTLE_WIN_XP);
  assert(activePet(game)->battleCount == 1);
  assert(activePet(game)->winCount == 1);
  assert(activePet(game)->experience ==
         Balance::BATTLE_WIN_XP);

  activePet(game)->routeCooldownMin = 0;
  assert(evolveActivePet(game, 1, 30) == RuleResult::Ok);
  assert(activePet(game)->speciesId == 1);
  assert(activePet(game)->stage ==
         static_cast<uint8_t>(PetStage::BabyII));
  assert(dexSeen(game, 1));

  game.slots[1].unlocked = true;
  game.slots[1].occupied = true;
  game.slots[1].pet = {};
  game.slots[1].pet.speciesId = 7;
  game.slots[1].pet.stage =
      static_cast<uint8_t>(PetStage::BabyI);
  game.slots[1].pet.satiety = 60;
  game.slots[1].pet.mood = 65;
  game.slots[1].pet.energy = 80;
  game.slots[1].pet.cleanliness = 100;

  activePet(game)->routeCooldownMin = 0;
  assert(fuseActivePet(game, 1, 6, 30) == RuleResult::Ok);
  assert(activePet(game)->speciesId == 6);
  assert(game.slots[1].lockedByFusion);
  assert(switchActiveSlot(game, 1) == RuleResult::SlotLocked);
  assert(unfuseActivePet(game) == RuleResult::Ok);
  assert(activePet(game)->speciesId == 1);
  assert(!game.slots[1].lockedByFusion);
  assert(validateGameState(game));

  activePet(game)->satiety = 0;
  activePet(game)->energy = 20;
  activePet(game)->mood = 20;
  activePet(game)->cleanliness = 0;
  activePet(game)->injured = true;
  advanceActivePet(game, 120);
  assert(activePet(game)->ageMinutes == 130);
  assert(activePet(game)->energy < 20);
  assert(activePet(game)->mood < 20);
  assert(activePet(game)->careMistakes >= 2);

  activePet(game)->poopCount = 2;
  assert(clean(game) == RuleResult::Ok);
  assert(activePet(game)->poopCount == 0);
  assert(activePet(game)->cleanliness == 100);
  assert(treat(game) == RuleResult::Ok);
  assert(!activePet(game)->injured);

  GameState resting = {};
  initializeGame(resting, 2);
  activePet(resting)->energy = 40;
  assert(startRest(resting, false) == RuleResult::Ok);
  assert(activePet(resting)->activity == Activity::ManualRest);
  assert(feed(resting, FoodKind::Meal) == RuleResult::Sleeping);
  const uint8_t energyBeforeRest = activePet(resting)->energy;
  advanceActivePet(resting, Balance::SLEEP_ENERGY_INTERVAL_MIN);
  assert(activePet(resting)->energy > energyBeforeRest);
  assert(wake(resting) == RuleResult::Ok);
  assert(activePet(resting)->activity == Activity::Awake);
  assert(startRest(resting, true) == RuleResult::Ok);
  assert(activePet(resting)->activity == Activity::AutoSleep);
  assert(wake(resting) == RuleResult::Ok);

  GameState fullEnergySchedule = {};
  initializeGame(fullEnergySchedule, 2);
  activePet(fullEnergySchedule)->energy = Balance::STAT_MAX;
  assert(startRest(fullEnergySchedule, true) == RuleResult::Ok);
  assert(activePet(fullEnergySchedule)->activity ==
         Activity::AutoSleep);
  advanceActivePet(fullEnergySchedule,
                   Balance::SLEEP_ENERGY_INTERVAL_MIN);
  assert(activePet(fullEnergySchedule)->activity ==
         Activity::AutoSleep);

  GameState broken = game;
  broken.slots[0].pet.winCount =
      broken.slots[0].pet.battleCount + 1;
  assert(!validateGameState(broken));
  normalizeGameState(broken);
  assert(validateGameState(broken));

  GameState restarted = game;
  restarted.volume = 8;
  restarted.savedEpochUtc = 1785067200LL;
  restarted.timezoneMinutes = 9 * 60;
  restarted.clockQuality = ClockQuality::Ntp;
  restarted.autoSleepEnabled = false;
  startNewGamePreservingSettings(restarted, 14);
  assert(activePet(restarted)->speciesId == 14);
  assert(restarted.volume == 8);
  assert(restarted.savedEpochUtc == 1785067200LL);
  assert(restarted.timezoneMinutes == 9 * 60);
  assert(restarted.clockQuality == ClockQuality::Ntp);
  assert(!restarted.autoSleepEnabled);
  assert(dexSeenCount(restarted) == 1);
  assert(validateGameState(restarted));

  // A public content-version bump preserves IDs and player progress while
  // normalizing state, and the migration remains idempotent.
  GameState legacyProduct = {};
  initializeGame(legacyProduct, 1);
  legacyProduct.contentVersion = 1;
  PetState *legacyPet = activePet(legacyProduct);
  legacyPet->experience = 321;
  legacyPet->ageMinutes = 654;
  legacyPet->previousSpeciesId = 1;
  legacyPet->preFusionSpeciesId = 1;
  assert(migrateGameContent(legacyProduct));
  legacyPet = activePet(legacyProduct);
  assert(legacyProduct.contentVersion ==
         CURRENT_GAME_CONTENT_VERSION);
  assert(legacyPet->speciesId == 1);
  assert(legacyPet->previousSpeciesId == 1);
  assert(legacyPet->preFusionSpeciesId == 1);
  assert(legacyPet->stage ==
         static_cast<uint8_t>(PetStage::BabyII));
  assert(legacyPet->experience == 321);
  assert(legacyPet->ageMinutes == 654);
  assert(dexSeen(legacyProduct, 1));
  assert(validateGameState(legacyProduct));
  assert(!migrateGameContent(legacyProduct));

  std::cout << "Full pet rules tests passed\n";
  return 0;
}
