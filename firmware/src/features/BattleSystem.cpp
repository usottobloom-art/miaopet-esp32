#include "BattleSystem.h"

namespace FullGame {
namespace {

uint8_t clampChance(int16_t chance) {
  if (chance < 35) {
    return 35;
  }
  return chance > 80 ? 80 : static_cast<uint8_t>(chance);
}

uint16_t stageTemplateBonus(uint8_t stage) {
  constexpr uint8_t STAGE_BONUS[STAGE_COUNT] = {
      0, 0, 17, 19, 21, 23, 25};
  return STAGE_BONUS[stage];
}

}  // namespace

uint16_t speciesBasePower(SpeciesId speciesId) {
  const SpeciesDefinition *definition = speciesById(speciesId);
  if (definition == nullptr) {
    return 0;
  }
  const uint8_t stage =
      static_cast<uint8_t>(definition->stage);
  return static_cast<uint16_t>(
      35 + stage * 14 + (speciesId * 7U) % 13U);
}

BattleSessionResult runBattle(GameState &game,
                              const BattleSession &session) {
  BattleSessionResult result = {};
  const PetState *pet = activePet(game);
  const SpeciesDefinition *opponent =
      speciesById(session.opponent);
  if (pet == nullptr) {
    result.result = RuleResult::NoActivePet;
    return result;
  }
  if (opponent == nullptr ||
      static_cast<uint8_t>(opponent->stage) != pet->stage ||
      pet->stage < static_cast<uint8_t>(PetStage::Rookie)) {
    result.result = RuleResult::InvalidSpecies;
    return result;
  }

  const uint16_t enemyRating = static_cast<uint16_t>(
      speciesBasePower(session.opponent) +
      stageTemplateBonus(pet->stage));
  BattleRoundReport &report = result.attempt;
  report.playerRating = static_cast<uint16_t>(
      speciesBasePower(pet->speciesId) +
      pet->power * 45U / 100U +
      pet->mood * 15U / 100U +
      pet->energy / 10U);
  report.enemyRating = enemyRating;
  const int16_t delta =
      static_cast<int16_t>(report.playerRating) -
      static_cast<int16_t>(report.enemyRating);
  report.winChancePercent =
      clampChance(static_cast<int16_t>(50 + delta));
  report.won =
      session.attempt.randomPercent < report.winChancePercent;
  result.settlement = resolveBattle(game, report.won);
  result.result = result.settlement.result;
  return result;
}

}  // namespace FullGame
