#include "EvolutionStatsCatalog.h"

namespace FullGame {

// The public edition intentionally starts from the stage-level balance curve
// in EvolutionRules.cpp. Per-species offsets are zero until play-test evidence
// supports a deliberate adjustment.
const OriginalEvolutionStats ORIGINAL_EVOLUTION_STATS[SPECIES_COUNT] = {};

const OriginalEvolutionStats *originalEvolutionStats(SpeciesId species) {
  return isValidSpeciesId(species) ? &ORIGINAL_EVOLUTION_STATS[species]
                                   : nullptr;
}

}  // namespace FullGame
