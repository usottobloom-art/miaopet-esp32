#include <cassert>
#include <iostream>

#include "../../src/features/BattleSystem.h"

int main() {
  using namespace FullGame;

  GameState game = {};
  initializeGame(game, 2);
  PetState *pet = activePet(game);
  assert(pet != nullptr);
  pet->energy = 100;
  pet->satiety = 100;
  pet->power = 50;
  pet->mood = 60;

  BattleSession win = {};
  win.opponent = 9;
  win.attempt.randomPercent = 0;
  BattleSessionResult won = runBattle(game, win);
  assert(won.result == RuleResult::Ok);
  assert(won.attempt.won);
  assert(won.settlement.won);
  assert(pet->battleCount == 1);
  assert(pet->winCount == 1);
  assert(pet->experience == Balance::BATTLE_WIN_XP);
  assert(pet->energy == 100 - Balance::BATTLE_ENERGY_COST);
  assert(pet->satiety == 100 - Balance::BATTLE_SATIETY_COST);

  pet->energy = 100;
  pet->satiety = 100;
  BattleSession lose = win;
  lose.attempt.randomPercent = 99;
  BattleSessionResult lost = runBattle(game, lose);
  assert(lost.result == RuleResult::Ok);
  assert(!lost.attempt.won);
  assert(!lost.settlement.won);
  assert(pet->battleCount == 2);
  assert(pet->winCount == 1);
  assert(pet->experience ==
         Balance::BATTLE_WIN_XP + Balance::BATTLE_LOSS_XP);

  assert(won.attempt.winChancePercent >= 35);
  assert(won.attempt.winChancePercent <= 80);
  assert(lost.attempt.winChancePercent >= 35);
  assert(lost.attempt.winChancePercent <= 80);

  BattleSession wrongStage = win;
  wrongStage.opponent = 3;
  const uint16_t battlesBefore = pet->battleCount;
  assert(runBattle(game, wrongStage).result ==
         RuleResult::InvalidSpecies);
  assert(pet->battleCount == battlesBefore);

  GameState baby = {};
  initializeGame(baby, 0);
  BattleSession babyBattle = {};
  babyBattle.opponent = 7;
  assert(runBattle(baby, babyBattle).result ==
         RuleResult::InvalidSpecies);

  std::cout << "Battle system tests passed\n";
  return 0;
}
