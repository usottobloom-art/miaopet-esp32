#include <cassert>
#include <iostream>

#include "../../src/content/EvolutionStatsCatalog.h"

int main() {
  using namespace FullGame;

  for (SpeciesId id = 0; id < SPECIES_COUNT; ++id) {
    const OriginalEvolutionStats *stats =
        originalEvolutionStats(id);
    assert(stats != nullptr);
    assert(stats->reserved == 0);
    assert(stats->minPower <= 100);
    assert(stats->minWinRate <= 100);
    assert(stats->minMood <= 100);
  }
  assert(originalEvolutionStats(SPECIES_COUNT) == nullptr);

  const OriginalEvolutionStats *starter =
      originalEvolutionStats(0);
  assert(starter->minPower == 0);
  assert(starter->minExperience == 0);

  const OriginalEvolutionStats *ultimate =
      originalEvolutionStats(16);
  assert(ultimate->minPower == 0);
  assert(ultimate->minBattles == 0);
  assert(ultimate->minWinRate == 0);
  assert(ultimate->minMood == 0);
  assert(ultimate->minExperience == 0);

  std::cout << "Evolution-stat catalog tests passed\n";
  return 0;
}
