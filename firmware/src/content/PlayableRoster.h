#pragma once

#include <cstddef>

#include "SpeciesCatalog.h"

namespace FullGame {

// Public clean-room roster: six original families across all seven stages.
constexpr size_t PLAYABLE_SPECIES_COUNT = SPECIES_COUNT;

extern const SpeciesId PLAYABLE_SPECIES[PLAYABLE_SPECIES_COUNT];

bool isPlayableSpecies(SpeciesId species);
SpeciesId playableSpeciesAt(size_t index);
size_t playableIndexOf(SpeciesId species);
size_t playableCount(PetStage stage, uint8_t family);

// Returns the same ID for public roster members, otherwise INVALID_SPECIES_ID.
SpeciesId playableFallbackFor(SpeciesId legacySpecies);

}  // namespace FullGame
