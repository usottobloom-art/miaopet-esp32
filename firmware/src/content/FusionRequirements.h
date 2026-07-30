#pragma once

#include <cstddef>
#include <cstdint>

#include "SpeciesCatalog.h"

namespace FullGame {

constexpr uint8_t ANY_FUSION_VALUE = 0xFF;
constexpr size_t FUSION_REQUIREMENT_COUNT = 6;

struct FusionRequirement {
  SpeciesId from;
  SpeciesId to;
  uint8_t partnerStage;
  uint8_t partnerFamilyCode;
  uint8_t exactPartnerA;
  uint8_t exactPartnerB;
};

extern const FusionRequirement
    FUSION_REQUIREMENTS[FUSION_REQUIREMENT_COUNT];

const FusionRequirement *fusionRequirement(
    SpeciesId from, SpeciesId to);
bool partnerMatchesFusionRequirement(
    const FusionRequirement &requirement,
    SpeciesId partnerSpecies);

}  // namespace FullGame
