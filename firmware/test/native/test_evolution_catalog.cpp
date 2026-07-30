#include <array>
#include <cassert>
#include <iostream>

#include "../../src/content/EvolutionCatalog.h"

int main() {
  using namespace FullGame;

  size_t normalCount = 0;
  size_t fusionCount = 0;
  std::array<bool, SPECIES_COUNT> hasIncoming = {};
  std::array<bool, SPECIES_COUNT> hasOutgoing = {};

  for (size_t index = 0; index < EVOLUTION_EDGE_COUNT; ++index) {
    const EvolutionEdge &edge = EVOLUTION_EDGES[index];
    assert(isValidEvolutionEdge(edge));
    hasIncoming[edge.to] = true;
    hasOutgoing[edge.from] = true;
    if (edge.kind == static_cast<uint8_t>(RouteKind::Normal)) {
      ++normalCount;
    } else {
      ++fusionCount;
    }
  }

  assert(normalCount == 30);
  assert(fusionCount == 6);
  assert(countOutgoingEdges(0, RouteKind::Normal) == 1);
  assert(countOutgoingEdges(5, RouteKind::Fusion) == 1);
  const EvolutionEdge *finalRoute = outgoingEdgeAt(5, RouteKind::Fusion, 0);
  assert(finalRoute != nullptr && finalRoute->to == 6);
  assert(countPlayableOutgoingEdges(0, RouteKind::Normal) == 1);
  const EvolutionEdge *firstRoute =
      playableOutgoingEdgeAt(0, RouteKind::Normal, 0);
  assert(firstRoute != nullptr && firstRoute->to == 1);
  assert(countPlayableOutgoingEdges(6, RouteKind::Normal) == 0);
  assert(countPlayableOutgoingEdges(6, RouteKind::Fusion) == 0);
  assert(hasIncoming[41]);

  std::cout << "Evolution catalog tests passed\n";
  return 0;
}
