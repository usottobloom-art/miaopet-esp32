#pragma once

#include "../core/FullPetModel.h"

namespace FullGame {

void initializeGame(GameState &game, SpeciesId starterId);
void startNewGamePreservingSettings(GameState &game,
                                    SpeciesId starterId);
bool validateGameState(const GameState &game);
void normalizeGameState(GameState &game);
// Applies idempotent product-content migrations after a V4 save is decoded.
// Returns true when the state changed and should be saved immediately.
bool migrateGameContent(GameState &game);

PetState *activePet(GameState &game);
const PetState *activePet(const GameState &game);

void advanceActivePet(GameState &game, uint32_t elapsedMinutes,
                      bool applyCareSimulation = true);
RuleResult feed(GameState &game, FoodKind kind);
RuleResult clean(GameState &game);
RuleResult treat(GameState &game);
RuleResult startRest(GameState &game, bool automatic);
RuleResult wake(GameState &game);
TrainingResult train(GameState &game);
BattleResult resolveBattle(GameState &game, bool won);

RuleResult switchActiveSlot(GameState &game, uint8_t slot);
RuleResult evolveActivePet(GameState &game, SpeciesId target,
                           uint16_t cooldownMinutes);
RuleResult degenerateActivePet(GameState &game,
                               uint16_t cooldownMinutes);
RuleResult fuseActivePet(GameState &game, uint8_t partnerSlot,
                         SpeciesId target,
                         uint16_t cooldownMinutes);
RuleResult unfuseActivePet(GameState &game);

bool dexSeen(const GameState &game, SpeciesId id);
void markDexSeen(GameState &game, SpeciesId id);
uint16_t dexSeenCount(const GameState &game);
uint32_t nextGameRandom(GameState &game);
void updateSlotUnlocks(GameState &game);
RuleResult hatchPetInSlot(GameState &game, uint8_t slot,
                          SpeciesId speciesId);

}  // namespace FullGame
