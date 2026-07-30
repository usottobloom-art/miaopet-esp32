#pragma once

#include <cstddef>
#include <cstdint>

#include "SpeciesCatalog.h"

namespace FullGame {

enum class RouteKind : uint8_t {
  Normal = 0,
  Fusion = 1,
};

struct EvolutionEdge {
  uint8_t from;
  uint8_t to;
  uint8_t kind;
};

constexpr size_t EVOLUTION_EDGE_COUNT = 36;

extern const EvolutionEdge
    EVOLUTION_EDGES[EVOLUTION_EDGE_COUNT];

bool isValidEvolutionEdge(const EvolutionEdge &edge);
size_t countOutgoingEdges(SpeciesId from,
                          RouteKind kind);
const EvolutionEdge *outgoingEdgeAt(SpeciesId from,
                                    RouteKind kind,
                                    size_t index);

// Product-view helpers for the rights-cleared public roster.
bool isPlayableEvolutionEdge(const EvolutionEdge &edge);
size_t countPlayableOutgoingEdges(SpeciesId from,
                                  RouteKind kind);
const EvolutionEdge *playableOutgoingEdgeAt(
    SpeciesId from, RouteKind kind, size_t index);

}  // namespace FullGame
