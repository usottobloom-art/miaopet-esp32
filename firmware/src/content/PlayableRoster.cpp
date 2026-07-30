#include "PlayableRoster.h"

namespace FullGame {

const SpeciesId PLAYABLE_SPECIES[PLAYABLE_SPECIES_COUNT] = {
    0, 1, 2, 3, 4, 5, 6,
    7, 8, 9, 10, 11, 12, 13,
    14, 15, 16, 17, 18, 19, 20,
    21, 22, 23, 24, 25, 26, 27,
    28, 29, 30, 31, 32, 33, 34,
    35, 36, 37, 38, 39, 40, 41,
};

bool isPlayableSpecies(SpeciesId species) {
  return species < SPECIES_COUNT;
}

SpeciesId playableSpeciesAt(size_t index) {
  return index < PLAYABLE_SPECIES_COUNT ? PLAYABLE_SPECIES[index]
                                        : INVALID_SPECIES_ID;
}

size_t playableIndexOf(SpeciesId species) {
  return isPlayableSpecies(species) ? species : PLAYABLE_SPECIES_COUNT;
}

size_t playableCount(PetStage stage, uint8_t family) {
  if (family >= FAMILY_COUNT || static_cast<uint8_t>(stage) >= STAGE_COUNT) {
    return 0;
  }
  return 1;
}

SpeciesId playableFallbackFor(SpeciesId legacySpecies) {
  return isPlayableSpecies(legacySpecies) ? legacySpecies
                                          : INVALID_SPECIES_ID;
}

}  // namespace FullGame
