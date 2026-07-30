#pragma once

#include "PetRules.h"

namespace FullGame {

struct BattleRoundInput {
  uint8_t randomPercent = 0;
};

struct BattleRoundReport {
  uint16_t playerRating = 0;
  uint16_t enemyRating = 0;
  uint8_t winChancePercent = 0;
  bool won = false;
};

struct BattleSession {
  SpeciesId opponent = INVALID_SPECIES_ID;
  BattleRoundInput attempt = {};
};

struct BattleSessionResult {
  RuleResult result = RuleResult::Ok;
  BattleRoundReport attempt = {};
  BattleResult settlement = {};
};

uint16_t speciesBasePower(SpeciesId speciesId);
BattleSessionResult runBattle(GameState &game,
                              const BattleSession &session);

}  // namespace FullGame
