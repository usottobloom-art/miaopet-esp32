#include <array>
#include <cassert>
#include <iostream>

#include "../../src/content/PlayableRoster.h"
#include "../../src/content/EvolutionCatalog.h"
#include "../../src/content/FusionRequirements.h"

int main() {
  using namespace FullGame;

  assert(PLAYABLE_SPECIES_COUNT == 42);

  SpeciesId previous = INVALID_SPECIES_ID;
  std::array<size_t, STAGE_COUNT> stages = {};
  std::array<size_t, FAMILY_COUNT> families = {};
  bool allCuratedFormsHaveRoutes = true;
  for (size_t index = 0; index < PLAYABLE_SPECIES_COUNT; ++index) {
    const SpeciesId id = playableSpeciesAt(index);
    assert(isValidSpeciesId(id));
    assert(isPlayableSpecies(id));
    assert(playableIndexOf(id) == index);
    if (index != 0) {
      assert(id > previous);
    }
    previous = id;
    const SpeciesDefinition *definition = speciesById(id);
    ++stages[static_cast<uint8_t>(definition->stage)];
    ++families[definition->family];
  }

  for (uint8_t stage = 0; stage < STAGE_COUNT; ++stage) {
    assert(stages[stage] > 0);
  }
  for (uint8_t family = 0; family < FAMILY_COUNT; ++family) {
    assert(families[family] == 7);
    for (uint8_t stage = 0; stage < STAGE_COUNT; ++stage) {
      assert(playableCount(static_cast<PetStage>(stage), family) > 0);
    }
  }

  assert(playableSpeciesAt(PLAYABLE_SPECIES_COUNT) ==
         INVALID_SPECIES_ID);
  assert(playableIndexOf(5) == 5);
  assert(playableFallbackFor(5) == 5);
  assert(playableFallbackFor(INVALID_SPECIES_ID) ==
         INVALID_SPECIES_ID);

  // Every curated non-final form must retain at least one route to another
  // curated form; otherwise reducing the roster would strand that pet.
  for (size_t index = 0; index < PLAYABLE_SPECIES_COUNT; ++index) {
    const SpeciesId id = playableSpeciesAt(index);
    const SpeciesDefinition *definition = speciesById(id);
    if (definition->stage >= PetStage::Mega) {
      continue;
    }
    const size_t outgoing =
        countPlayableOutgoingEdges(id, RouteKind::Normal) +
        countPlayableOutgoingEdges(id, RouteKind::Fusion);
    if (outgoing == 0) {
      allCuratedFormsHaveRoutes = false;
      std::cerr << "curated pet has no curated route: " << id
                << " stage="
                << static_cast<unsigned>(definition->stage)
                << "\n";
    }
  }
  assert(allCuratedFormsHaveRoutes);

  // All curated forms must be reachable from one of the six family eggs when
  // following curated route endpoints. Fusion conditions are tested by the
  // evolution rules suite; this test protects the reduced roster topology.
  std::array<bool, SPECIES_COUNT> reachable = {};
  const SpeciesId starters[FAMILY_COUNT] = {0, 7, 14, 21, 28, 35};
  for (SpeciesId starter : starters) {
    reachable[starter] = true;
  }
  bool changed = true;
  while (changed) {
    changed = false;
    for (size_t route = 0; route < EVOLUTION_EDGE_COUNT; ++route) {
      const EvolutionEdge &edge = EVOLUTION_EDGES[route];
      if (reachable[edge.from] &&
          isPlayableEvolutionEdge(edge) &&
          !reachable[edge.to]) {
        reachable[edge.to] = true;
        changed = true;
      }
    }
  }
  for (size_t index = 0; index < PLAYABLE_SPECIES_COUNT; ++index) {
    const SpeciesId id = playableSpeciesAt(index);
    if (!reachable[id]) {
      std::cerr << "curated pet is unreachable: " << id << "\n";
    }
    assert(reachable[id]);
  }

  // The nine final forms are fusion endpoints. A curated source and an
  // obtainable curated partner must remain available for each one.
  for (size_t finalIndex = 0; finalIndex < PLAYABLE_SPECIES_COUNT;
       ++finalIndex) {
    const SpeciesId finalId = playableSpeciesAt(finalIndex);
    if (speciesById(finalId)->stage != PetStage::MegaPlus) {
      continue;
    }
    bool satisfiable = false;
    for (size_t route = 0; route < EVOLUTION_EDGE_COUNT; ++route) {
      const EvolutionEdge &edge = EVOLUTION_EDGES[route];
      if (edge.to != finalId ||
          edge.kind != static_cast<uint8_t>(RouteKind::Fusion) ||
          !isPlayableSpecies(edge.from)) {
        continue;
      }
      const FusionRequirement *requirement =
          fusionRequirement(edge.from, edge.to);
      if (requirement == nullptr) {
        continue;
      }
      if (requirement->exactPartnerA != ANY_FUSION_VALUE) {
        satisfiable =
            isPlayableSpecies(requirement->exactPartnerA) ||
            (requirement->exactPartnerB != ANY_FUSION_VALUE &&
             isPlayableSpecies(requirement->exactPartnerB));
      } else if (requirement->partnerFamilyCode > 0 &&
                 requirement->partnerFamilyCode <= FAMILY_COUNT &&
                 requirement->partnerStage < STAGE_COUNT) {
        satisfiable = playableCount(
                          static_cast<PetStage>(
                              requirement->partnerStage),
                          requirement->partnerFamilyCode - 1) > 0;
      }
      if (satisfiable) {
        break;
      }
    }
    if (!satisfiable) {
      std::cerr << "final form lacks curated fusion pair: "
                << finalId << "\n";
    }
    assert(satisfiable);
  }

  std::cout << "Playable roster tests passed, count="
            << PLAYABLE_SPECIES_COUNT << "\n";
  return 0;
}
