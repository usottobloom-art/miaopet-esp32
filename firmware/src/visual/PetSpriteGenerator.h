#pragma once

#include <cstdint>

#include "../content/SpeciesCatalog.h"

namespace FullGame {

enum class PetPose : uint8_t {
  Idle = 0,
  Walk,
  Happy,
  Refuse,
  Eat,
  Attack,
  Hit,
  Tired,
  Sleep,
};

struct PetSprite16 {
  uint16_t rows[16] = {};
};

enum class MealStage : uint8_t {
  Full = 0,
  Half,
  Empty,
};

struct TinySprite8 {
  uint8_t rows[8] = {};
  uint8_t width = 0;
  uint8_t height = 0;
};

// Generates original art-directed monochrome sprites from species metadata.
// Both Idle frames remain grounded in the same 16x16 cell: animation changes
// expression, breathing, limbs and family traits instead of translating the
// whole creature.
bool generatePetSprite(SpeciesId speciesId, PetPose pose,
                       uint8_t frame, PetSprite16 &sprite);
// Dedicated original compact battle foe, authored facing the player.
bool generateBattleEnemySprite(PetPose pose, uint8_t frame,
                               PetSprite16 &sprite);
// MIT-upstream compatible three-stage meal icon.
bool generateOriginalMeatSprite(MealStage stage, TinySprite8 &sprite);
// MIT-upstream compatible cleanup icon with a mirrored second frame.
bool generateClassicPoopSprite(uint8_t frame, TinySprite8 &sprite);
uint32_t petSpriteSignature(const PetSprite16 &sprite);

}  // namespace FullGame
