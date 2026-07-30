#include "FusionRequirements.h"

namespace FullGame {

// Each family's final fusion asks for the Mega-stage creature from the next
// family, wrapping from machine back to ember. Values are independently
// authored for this public edition.
const FusionRequirement FUSION_REQUIREMENTS[FUSION_REQUIREMENT_COUNT] = {
    {5, 6, ANY_FUSION_VALUE, 0, 12, ANY_FUSION_VALUE},
    {12, 13, ANY_FUSION_VALUE, 0, 19, ANY_FUSION_VALUE},
    {19, 20, ANY_FUSION_VALUE, 0, 26, ANY_FUSION_VALUE},
    {26, 27, ANY_FUSION_VALUE, 0, 33, ANY_FUSION_VALUE},
    {33, 34, ANY_FUSION_VALUE, 0, 40, ANY_FUSION_VALUE},
    {40, 41, ANY_FUSION_VALUE, 0, 5, ANY_FUSION_VALUE},
};

const FusionRequirement *fusionRequirement(SpeciesId from, SpeciesId to) {
  for (const FusionRequirement &candidate : FUSION_REQUIREMENTS) {
    if (candidate.from == from && candidate.to == to) return &candidate;
  }
  return nullptr;
}

bool partnerMatchesFusionRequirement(const FusionRequirement &requirement,
                                     SpeciesId partnerSpecies) {
  const SpeciesDefinition *partner = speciesById(partnerSpecies);
  if (partner == nullptr) return false;
  if (requirement.partnerStage == ANY_FUSION_VALUE) {
    return partnerSpecies == requirement.exactPartnerA ||
           partnerSpecies == requirement.exactPartnerB;
  }
  return static_cast<uint8_t>(partner->stage) == requirement.partnerStage &&
         partner->family + 1 == requirement.partnerFamilyCode;
}

}  // namespace FullGame
