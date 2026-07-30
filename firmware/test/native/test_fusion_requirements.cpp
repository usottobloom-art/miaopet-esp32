#include <cassert>
#include <iostream>

#include "../../src/content/EvolutionCatalog.h"
#include "../../src/content/FusionRequirements.h"

int main() {
  using namespace FullGame;

  size_t exactCount = 0;
  for (size_t index = 0;
       index < FUSION_REQUIREMENT_COUNT; ++index) {
    const FusionRequirement &requirement =
        FUSION_REQUIREMENTS[index];
    assert(isValidSpeciesId(requirement.from));
    assert(isValidSpeciesId(requirement.to));
    assert(fusionRequirement(requirement.from,
                             requirement.to) != nullptr);
    bool edgeFound = false;
    for (size_t route = 0;
         route < EVOLUTION_EDGE_COUNT; ++route) {
      const EvolutionEdge &edge = EVOLUTION_EDGES[route];
      if (edge.from == requirement.from &&
          edge.to == requirement.to &&
          edge.kind ==
              static_cast<uint8_t>(RouteKind::Fusion)) {
        edgeFound = true;
        break;
      }
    }
    assert(edgeFound);
    if (requirement.partnerStage == ANY_FUSION_VALUE) {
      ++exactCount;
      assert(requirement.partnerFamilyCode == 0);
      assert(isValidSpeciesId(requirement.exactPartnerA));
    } else {
      assert(requirement.partnerStage == 3 ||
             requirement.partnerStage == 4);
      assert(requirement.partnerFamilyCode >= 1);
      assert(requirement.partnerFamilyCode <= 6);
      assert(requirement.exactPartnerA == ANY_FUSION_VALUE);
      assert(requirement.exactPartnerB == ANY_FUSION_VALUE);
    }
  }
  assert(exactCount == 6);

  const FusionRequirement *emberFusion = fusionRequirement(5, 6);
  assert(emberFusion != nullptr);
  assert(partnerMatchesFusionRequirement(*emberFusion, 12));
  assert(!partnerMatchesFusionRequirement(*emberFusion, 5));

  const FusionRequirement *machineFusion = fusionRequirement(40, 41);
  assert(machineFusion != nullptr);
  assert(partnerMatchesFusionRequirement(*machineFusion, 5));
  assert(!partnerMatchesFusionRequirement(*machineFusion, 40));

  std::cout << "Fusion requirement tests passed\n";
  return 0;
}
