#pragma once

#include "../content/EvolutionCatalog.h"
#include "PetRules.h"

namespace FullGame {

enum EvolutionRequirement : uint16_t {
  EvolutionReady = 0,
  MissingRoute = 1U << 0,
  MissingHealth = 1U << 1,
  MissingExperience = 1U << 2,
  MissingPower = 1U << 3,
  MissingMood = 1U << 4,
  MissingBattles = 1U << 5,
  MissingWinRate = 1U << 6,
  TooManyCareMistakes = 1U << 7,
  MissingPartner = 1U << 8,
  RouteCoolingDown = 1U << 9,
};

struct RouteRequirements {
  uint16_t minExperience = 0;
  uint8_t minPower = 0;
  uint8_t minMood = 0;
  uint16_t minBattles = 0;
  uint8_t minWinRate = 0;
  uint8_t maxCareMistakes = UINT8_MAX;
  uint16_t cooldownMinutes = 30;
};

struct EvolutionCheck {
  const EvolutionEdge *edge = nullptr;
  RouteRequirements requirements = {};
  uint16_t missing = MissingRoute;
  int8_t partnerSlot = -1;

  bool ready() const { return missing == EvolutionReady; }
};

RouteRequirements requirementsForRoute(
    const EvolutionEdge &edge);
EvolutionCheck evaluateEvolution(
    const GameState &game, const EvolutionEdge &edge,
    int8_t requestedPartnerSlot = -1);
RuleResult applyEvolution(GameState &game,
                          const EvolutionCheck &check);

}  // namespace FullGame
