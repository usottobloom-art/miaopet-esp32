#include <cassert>
#include <cstdint>
#include <iostream>

#include "../../src/GameLogic/Digimon.h"

int main() {
  Digimon pet(DIGIMON_SEEDLING);
  pet.setWeight(pet.getProperties()->minWeight);

  pet.advanceTime(EVOLUTION_TIME_BABY1 * 1000UL - 1);
  assert(pet.getDigimonIndex() == DIGIMON_SEEDLING);
  pet.advanceTime(1);
  assert(pet.getDigimonIndex() == DIGIMON_SPROUTLING);
  assert(pet.consumeEvolutionEvent());
  assert(!pet.consumeEvolutionEvent());

  pet.advanceTime(EVOLUTION_TIME_BABY2 * 1000UL);
  assert(pet.getDigimonIndex() == DIGIMON_EMBERLING);
  assert(pet.getWeight() >= pet.getProperties()->minWeight);

  Digimon segmented(DIGIMON_SEEDLING);
  segmented.setWeight(segmented.getProperties()->minWeight);
  segmented.setNumberOfPoopsSafe(0);
  segmented.advanceTime(11UL * 60UL * 1000UL);
  assert(segmented.getDigimonIndex() == DIGIMON_SPROUTLING);
  assert(segmented.getNumberOfPoops() == 3);

  pet.setHunger(0);
  pet.advanceTime(GameBalance::HUNGER_INTERVAL_MS * 3);
  assert(pet.getHunger() == 3);
  pet.startManualRest();
  pet.advanceTime(GameBalance::HUNGER_INTERVAL_MS * 2);
  assert(pet.getHunger() == 3);

  pet.wakeUp(false);
  pet.setFatigue(0);
  for (uint8_t index = 0;
       index < GameBalance::TRAININGS_PER_EFFORT; ++index) {
    assert(pet.train());
  }
  assert(pet.getStrength() == GameBalance::STRENGTH_MAX);
  assert(pet.getEffort() == 1);
  assert(pet.getFatigue() == 80);
  assert(pet.train());
  assert(pet.getFatigue() == GameBalance::FATIGUE_MAX);
  assert(!pet.train());

  Digimon fighter(DIGIMON_EMBERLING);
  fighter.addBattleResult(true, GameBalance::BATTLE_WIN_XP);
  assert(fighter.getSingleBattles() == 1);
  assert(fighter.getSingleWins() == 1);
  assert(fighter.getExperience() == GameBalance::BATTLE_WIN_XP);
  fighter.addBattleResult(true, GameBalance::BATTLE_WIN_XP);
  assert(fighter.getLevel() == 2);
  assert(fighter.getExperience() == 0);

  std::cout << "Digimon model tests passed\n";
  return 0;
}
