#pragma once

#include <cstddef>
#include <cstdint>

namespace FullGame {

using SpeciesId = uint16_t;

constexpr SpeciesId INVALID_SPECIES_ID = UINT16_MAX;
constexpr size_t SPECIES_COUNT = 42;
constexpr uint8_t STAGE_COUNT = 7;
constexpr uint8_t FAMILY_COUNT = 6;

enum class PetStage : uint8_t {
  BabyI = 0,
  BabyII = 1,
  Rookie = 2,
  Champion = 3,
  Ultimate = 4,
  Mega = 5,
  MegaPlus = 6,
};

struct SpeciesDefinition {
  SpeciesId id;
  PetStage stage;
  uint8_t family;
  const char *nameZh;
};

extern const SpeciesDefinition SPECIES_CATALOG[SPECIES_COUNT];

const SpeciesDefinition *speciesById(SpeciesId id);
bool isValidSpeciesId(SpeciesId id);
uint8_t familyForSpeciesId(SpeciesId id);
const char *stageNameZh(PetStage stage);

}  // namespace FullGame
