#pragma once

#include <cstddef>
#include <cstdint>

#include "SpeciesCatalog.h"

namespace FullGame {

struct OriginalEvolutionStats {
  uint16_t minPower;
  uint16_t reserved;
  uint16_t minBattles;
  uint8_t minWinRate;
  uint8_t minMood;
  uint16_t minExperience;
};

extern const OriginalEvolutionStats
    ORIGINAL_EVOLUTION_STATS[SPECIES_COUNT];

const OriginalEvolutionStats *originalEvolutionStats(
    SpeciesId species);

}  // namespace FullGame
