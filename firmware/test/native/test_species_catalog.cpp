#include <array>
#include <cassert>
#include <cstring>
#include <iostream>

#include "../../src/content/SpeciesCatalog.h"

int main() {
  using namespace FullGame;

  std::array<uint16_t, STAGE_COUNT> stageCounts = {};
  std::array<uint16_t, FAMILY_COUNT> familyCounts = {};

  for (SpeciesId id = 0; id < SPECIES_COUNT; ++id) {
    const SpeciesDefinition *definition = speciesById(id);
    assert(definition != nullptr);
    assert(definition->id == id);
    assert(definition->nameZh != nullptr);
    assert(std::strlen(definition->nameZh) > 0);
    assert(static_cast<uint8_t>(definition->stage) < STAGE_COUNT);
    assert(definition->family < FAMILY_COUNT);
    assert(definition->family == familyForSpeciesId(id));
    stageCounts[static_cast<uint8_t>(definition->stage)]++;
    familyCounts[definition->family]++;
  }

  const std::array<uint16_t, STAGE_COUNT> expectedStages = {
      6, 6, 6, 6, 6, 6, 6};
  const std::array<uint16_t, FAMILY_COUNT> expectedFamilies = {
      7, 7, 7, 7, 7, 7};

  assert(stageCounts == expectedStages);
  assert(familyCounts == expectedFamilies);
  assert(std::strcmp(speciesById(0)->nameZh, "火种") == 0);
  assert(std::strcmp(speciesById(6)->nameZh, "赤曜王") == 0);
  assert(std::strcmp(speciesById(35)->nameZh, "核种") == 0);
  assert(std::strcmp(speciesById(41)->nameZh, "星舰王") == 0);
  assert(speciesById(SPECIES_COUNT) == nullptr);
  assert(familyForSpeciesId(SPECIES_COUNT) == UINT8_MAX);

  std::cout << "Species catalog tests passed\n";
  return 0;
}
