#include "EvolutionRules.h"

#include "../content/EvolutionStatsCatalog.h"
#include "../content/FusionRequirements.h"

namespace FullGame {
namespace {

constexpr uint16_t MIN_EXPERIENCE[STAGE_COUNT] = {
    0, 36, 84, 168, 360, 660, 1200};
constexpr uint8_t MIN_POWER[STAGE_COUNT] = {
    0, 0, 0, 20, 40, 65, 85};
constexpr uint8_t MIN_MOOD[STAGE_COUNT] = {
    0, 0, 40, 40, 45, 50, 60};
constexpr uint16_t MIN_BATTLES[STAGE_COUNT] = {
    0, 0, 0, 5, 15, 30, 60};
constexpr uint8_t MIN_WIN_RATE[STAGE_COUNT] = {
    0, 0, 0, 30, 40, 50, 60};

// Neutral references for optional per-species tuning. A zero entry in the
// public catalog resolves to these stage baselines, so the default curve stays
// predictable and easy to explain.
constexpr uint16_t REFERENCE_EXPERIENCE[STAGE_COUNT] = {
    0, 36, 84, 168, 360, 660, 1200};
constexpr uint8_t REFERENCE_POWER[STAGE_COUNT] = {
    0, 0, 0, 20, 40, 65, 85};
constexpr uint8_t REFERENCE_MOOD[STAGE_COUNT] = {
    0, 0, 40, 40, 45, 50, 60};
constexpr uint16_t REFERENCE_BATTLES[STAGE_COUNT] = {
    0, 0, 0, 5, 15, 30, 60};
constexpr uint8_t REFERENCE_WIN_RATE[STAGE_COUNT] = {
    0, 0, 0, 30, 40, 50, 60};

uint16_t adjustedRequirement(uint16_t baseline,
                             uint16_t original,
                             uint16_t median,
                             uint8_t divisor,
                             uint16_t maximum) {
  if (original == 0 && median > 0) {
    original = median;
  }
  const int32_t delta =
      (static_cast<int32_t>(original) -
       static_cast<int32_t>(median)) /
      divisor;
  int32_t result = static_cast<int32_t>(baseline) + delta;
  if (result < 0) {
    result = 0;
  }
  if (result > maximum) {
    result = maximum;
  }
  return static_cast<uint16_t>(result);
}

bool matchingFusionPartner(const GameState &game,
                           uint8_t slot,
                           const EvolutionEdge &edge) {
  if (slot >= Balance::SLOT_COUNT ||
      slot == game.activeSlot) {
    return false;
  }
  const SlotState &candidate = game.slots[slot];
  if (!candidate.unlocked || !candidate.occupied ||
      candidate.lockedByFusion || candidate.pet.injured ||
      candidate.pet.fusionPartnerSlot >= 0) {
    return false;
  }
  const FusionRequirement *requirement =
      fusionRequirement(edge.from, edge.to);
  return requirement != nullptr &&
         partnerMatchesFusionRequirement(
             *requirement, candidate.pet.speciesId);
}

uint8_t winRate(const PetState &pet) {
  return pet.battleCount == 0
             ? 0
             : static_cast<uint8_t>(
                   static_cast<uint32_t>(pet.winCount) * 100UL /
                   pet.battleCount);
}

}  // namespace

RouteRequirements requirementsForRoute(
    const EvolutionEdge &edge) {
  RouteRequirements requirements = {};
  const SpeciesDefinition *target = speciesById(edge.to);
  if (target == nullptr) {
    return requirements;
  }
  const uint8_t stage = static_cast<uint8_t>(target->stage);
  const OriginalEvolutionStats *original =
      originalEvolutionStats(edge.to);
  if (original != nullptr) {
    requirements.minExperience = adjustedRequirement(
        MIN_EXPERIENCE[stage], original->minExperience,
        REFERENCE_EXPERIENCE[stage], 4, 1400);
    requirements.minPower = static_cast<uint8_t>(
        adjustedRequirement(
            MIN_POWER[stage], original->minPower,
            REFERENCE_POWER[stage], 3, 100));
    requirements.minMood = static_cast<uint8_t>(
        adjustedRequirement(
            MIN_MOOD[stage], original->minMood,
            REFERENCE_MOOD[stage], 3, 100));
    requirements.minBattles = adjustedRequirement(
        MIN_BATTLES[stage], original->minBattles,
        REFERENCE_BATTLES[stage], 2, 100);
    requirements.minWinRate = static_cast<uint8_t>(
        adjustedRequirement(
            MIN_WIN_RATE[stage], original->minWinRate,
            REFERENCE_WIN_RATE[stage], 3, 100));
  } else {
    requirements.minExperience = MIN_EXPERIENCE[stage];
    requirements.minPower = MIN_POWER[stage];
    requirements.minMood = MIN_MOOD[stage];
    requirements.minBattles = MIN_BATTLES[stage];
    requirements.minWinRate = MIN_WIN_RATE[stage];
  }
  if (edge.kind == static_cast<uint8_t>(RouteKind::Fusion)) {
    requirements.cooldownMinutes = 60;
  }
  return requirements;
}

EvolutionCheck evaluateEvolution(
    const GameState &game, const EvolutionEdge &edge,
    int8_t requestedPartnerSlot) {
  EvolutionCheck check = {};
  check.edge = &edge;
  check.requirements = requirementsForRoute(edge);
  check.missing = EvolutionReady;
  const PetState *pet = activePet(game);
  if (pet == nullptr || !isValidEvolutionEdge(edge) ||
      edge.from != pet->speciesId) {
    check.missing |= MissingRoute;
    return check;
  }
  if (pet->injured) {
    check.missing |= MissingHealth;
  }
  if (pet->routeCooldownMin > 0) {
    check.missing |= RouteCoolingDown;
  }
  if (pet->experience < check.requirements.minExperience) {
    check.missing |= MissingExperience;
  }
  if (pet->power < check.requirements.minPower) {
    check.missing |= MissingPower;
  }
  if (pet->mood < check.requirements.minMood) {
    check.missing |= MissingMood;
  }
  if (pet->battleCount < check.requirements.minBattles) {
    check.missing |= MissingBattles;
  } else if (winRate(*pet) < check.requirements.minWinRate) {
    check.missing |= MissingWinRate;
  }
  if (check.requirements.maxCareMistakes != UINT8_MAX &&
      pet->careMistakes >
          check.requirements.maxCareMistakes) {
    check.missing |= TooManyCareMistakes;
  }

  if (edge.kind == static_cast<uint8_t>(RouteKind::Fusion)) {
    if (requestedPartnerSlot >= 0 &&
        matchingFusionPartner(
            game,
            static_cast<uint8_t>(requestedPartnerSlot),
            edge)) {
      check.partnerSlot = requestedPartnerSlot;
    } else if (requestedPartnerSlot < 0) {
      for (uint8_t slot = 0; slot < Balance::SLOT_COUNT;
           ++slot) {
        if (matchingFusionPartner(game, slot, edge)) {
          check.partnerSlot = static_cast<int8_t>(slot);
          break;
        }
      }
    }
    if (check.partnerSlot < 0) {
      check.missing |= MissingPartner;
    }
  }
  return check;
}

RuleResult applyEvolution(GameState &game,
                          const EvolutionCheck &check) {
  if (!check.ready() || check.edge == nullptr) {
    return check.missing & MissingPartner
               ? RuleResult::InvalidPartner
               : RuleResult::InvalidSpecies;
  }
  if (check.edge->kind ==
      static_cast<uint8_t>(RouteKind::Fusion)) {
    return fuseActivePet(
        game, static_cast<uint8_t>(check.partnerSlot),
        check.edge->to, check.requirements.cooldownMinutes);
  }
  return evolveActivePet(game, check.edge->to,
                         check.requirements.cooldownMinutes);
}

}  // namespace FullGame
