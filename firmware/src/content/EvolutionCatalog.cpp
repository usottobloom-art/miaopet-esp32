#include "EvolutionCatalog.h"

#include "FusionRequirements.h"
#include "PlayableRoster.h"

namespace FullGame {

// Six independently designed seven-stage families. The first five steps are
// normal growth; the final step is a fusion that needs a partner from the next
// family. This compact graph is easy to understand and fully testable.
const EvolutionEdge EVOLUTION_EDGES[EVOLUTION_EDGE_COUNT] = {
    {0, 1, 0}, {1, 2, 0}, {2, 3, 0}, {3, 4, 0}, {4, 5, 0}, {5, 6, 1},
    {7, 8, 0}, {8, 9, 0}, {9, 10, 0}, {10, 11, 0}, {11, 12, 0}, {12, 13, 1},
    {14, 15, 0}, {15, 16, 0}, {16, 17, 0}, {17, 18, 0}, {18, 19, 0}, {19, 20, 1},
    {21, 22, 0}, {22, 23, 0}, {23, 24, 0}, {24, 25, 0}, {25, 26, 0}, {26, 27, 1},
    {28, 29, 0}, {29, 30, 0}, {30, 31, 0}, {31, 32, 0}, {32, 33, 0}, {33, 34, 1},
    {35, 36, 0}, {36, 37, 0}, {37, 38, 0}, {38, 39, 0}, {39, 40, 0}, {40, 41, 1},
};

static_assert(sizeof(EVOLUTION_EDGES) / sizeof(EVOLUTION_EDGES[0]) ==
                  EVOLUTION_EDGE_COUNT,
              "Evolution route count changed");

bool isValidEvolutionEdge(const EvolutionEdge &edge) {
  return isValidSpeciesId(edge.from) && isValidSpeciesId(edge.to) &&
         edge.from != edge.to &&
         edge.kind <= static_cast<uint8_t>(RouteKind::Fusion);
}

size_t countOutgoingEdges(SpeciesId from, RouteKind kind) {
  if (!isValidSpeciesId(from)) return 0;
  const uint8_t expected = static_cast<uint8_t>(kind);
  size_t count = 0;
  for (const EvolutionEdge &edge : EVOLUTION_EDGES) {
    if (edge.from == from && edge.kind == expected) ++count;
  }
  return count;
}

const EvolutionEdge *outgoingEdgeAt(SpeciesId from, RouteKind kind,
                                    size_t index) {
  if (!isValidSpeciesId(from)) return nullptr;
  const uint8_t expected = static_cast<uint8_t>(kind);
  for (const EvolutionEdge &edge : EVOLUTION_EDGES) {
    if (edge.from == from && edge.kind == expected) {
      if (index == 0) return &edge;
      --index;
    }
  }
  return nullptr;
}

bool isPlayableEvolutionEdge(const EvolutionEdge &edge) {
  if (!isValidEvolutionEdge(edge) || !isPlayableSpecies(edge.to)) return false;
  return edge.kind == static_cast<uint8_t>(RouteKind::Normal) ||
         fusionRequirement(edge.from, edge.to) != nullptr;
}

size_t countPlayableOutgoingEdges(SpeciesId from, RouteKind kind) {
  return countOutgoingEdges(from, kind);
}

const EvolutionEdge *playableOutgoingEdgeAt(SpeciesId from, RouteKind kind,
                                             size_t index) {
  return outgoingEdgeAt(from, kind, index);
}

}  // namespace FullGame
