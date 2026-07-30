#include <cassert>
#include <iostream>

#include "../../src/features/EvolutionRules.h"

namespace {

void makeRouteReady(FullGame::PetState &pet) {
  pet.experience = 2000;
  pet.power = 100;
  pet.mood = 100;
  pet.energy = 100;
  pet.satiety = 100;
  pet.battleCount = 100;
  pet.winCount = 100;
  pet.careMistakes = 0;
}

}  // namespace

int main() {
  using namespace FullGame;

  EvolutionEdge champion = {2, 3, static_cast<uint8_t>(RouteKind::Normal)};
  const RouteRequirements championRequirements =
      requirementsForRoute(champion);
  assert(championRequirements.minExperience == 168);
  assert(championRequirements.minPower == 20);
  assert(championRequirements.minMood == 40);
  assert(championRequirements.minBattles == 5);
  assert(championRequirements.minWinRate == 30);

  EvolutionEdge finalFusion = {5, 6, static_cast<uint8_t>(RouteKind::Fusion)};
  const RouteRequirements finalRequirements =
      requirementsForRoute(finalFusion);
  assert(finalRequirements.minExperience == 1200);
  assert(finalRequirements.minPower == 85);
  assert(finalRequirements.minMood == 60);
  assert(finalRequirements.minBattles == 60);
  assert(finalRequirements.minWinRate == 60);
  assert(finalRequirements.cooldownMinutes == 60);

  GameState normal = {};
  initializeGame(normal, 2);
  makeRouteReady(*activePet(normal));
  const EvolutionEdge *normalEdge = outgoingEdgeAt(2, RouteKind::Normal, 0);
  assert(normalEdge != nullptr && normalEdge->to == 3);
  const EvolutionCheck normalCheck = evaluateEvolution(normal, *normalEdge);
  assert(normalCheck.ready());
  assert(applyEvolution(normal, normalCheck) == RuleResult::Ok);
  assert(activePet(normal)->speciesId == 3);
  activePet(normal)->routeCooldownMin = 0;
  assert(degenerateActivePet(normal, 30) == RuleResult::Ok);
  assert(activePet(normal)->speciesId == 2);

  GameState fusion = {};
  initializeGame(fusion, 5);
  fusion.slots[1].unlocked = true;
  assert(hatchPetInSlot(fusion, 1, 12) == RuleResult::Ok);
  makeRouteReady(*activePet(fusion));
  makeRouteReady(fusion.slots[1].pet);
  const EvolutionEdge *fusionEdge = outgoingEdgeAt(5, RouteKind::Fusion, 0);
  assert(fusionEdge != nullptr && fusionEdge->to == 6);
  const EvolutionCheck fusionCheck = evaluateEvolution(fusion, *fusionEdge);
  assert(fusionCheck.ready());
  assert(fusionCheck.partnerSlot == 1);
  assert(applyEvolution(fusion, fusionCheck) == RuleResult::Ok);
  assert(activePet(fusion)->speciesId == 6);
  assert(fusion.slots[1].lockedByFusion);
  assert(validateGameState(fusion));
  assert(unfuseActivePet(fusion) == RuleResult::Ok);
  assert(activePet(fusion)->speciesId == 5);

  std::cout << "Evolution rules tests passed\n";
  return 0;
}
