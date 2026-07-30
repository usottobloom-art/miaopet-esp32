#include "PetSpriteGenerator.h"

namespace FullGame {
namespace {

void pixel(PetSprite16 &s, int8_t x, int8_t y, bool on = true) {
  if (x < 0 || x >= 16 || y < 0 || y >= 16) return;
  const uint16_t mask = static_cast<uint16_t>(0x8000U >> x);
  if (on) s.rows[y] |= mask;
  else s.rows[y] &= static_cast<uint16_t>(~mask);
}

void line(PetSprite16 &s, int8_t x0, int8_t x1, int8_t y,
          bool on = true) {
  for (int8_t x = x0; x <= x1; ++x) pixel(s, x, y, on);
}

void column(PetSprite16 &s, int8_t x, int8_t y0, int8_t y1) {
  for (int8_t y = y0; y <= y1; ++y) pixel(s, x, y);
}

void box(PetSprite16 &s, int8_t x0, int8_t y0,
         int8_t x1, int8_t y1) {
  line(s, x0, x1, y0); line(s, x0, x1, y1);
  column(s, x0, y0, y1); column(s, x1, y0, y1);
}

void drawHatchling(PetSprite16 &s, uint8_t family, uint8_t stage,
                   bool phase) {
  const int8_t top = phase ? 5 : 4;
  line(s, 5, 10, top);
  pixel(s, 4, top + 1); pixel(s, 11, top + 1);
  column(s, 3, top + 2, 12); column(s, 12, top + 2, 12);
  line(s, 4, 11, 13); line(s, 5, 10, 14);
  line(s, 4, 6, 15); line(s, 9, 11, 15);
  pixel(s, 6, top + 4); pixel(s, 9, top + 4);
  line(s, 7, 8, top + 6);
  const uint8_t tokenX = static_cast<uint8_t>(4 + family);
  pixel(s, tokenX, top - 1);
  pixel(s, family < 3 ? tokenX + 1 : tokenX - 1, top - 2);
  if (stage == 1) {
    pixel(s, 7, 11);
    pixel(s, 8, 11);
  }
}

void drawEmber(PetSprite16 &s, bool phase) {
  line(s, 4, 10, 3); pixel(s, 3, 4); pixel(s, 11, 4);
  column(s, 2, 5, 8); column(s, 12, 5, 8);
  line(s, 3, 11, 9); line(s, 6, 10, 10);
  column(s, 5, 11, 14); column(s, 10, 11, 14);
  line(s, 3, 6, 15); line(s, 9, 12, 15);
  line(s, 0, 3, phase ? 7 : 8); pixel(s, 13, 7); pixel(s, 14, 6);
  pixel(s, 6, 5); pixel(s, 10, 5); line(s, 7, 9, 7);
}

void drawMoss(PetSprite16 &s, bool phase) {
  pixel(s, 5, 1); pixel(s, 4, 0); pixel(s, 10, 1); pixel(s, 11, 0);
  box(s, 4, 2, 11, 10); column(s, 7, 3, 9); column(s, 8, 3, 9);
  line(s, 1, 3, phase ? 6 : 7); line(s, 12, 14, phase ? 7 : 6);
  line(s, 1, 4, 11); line(s, 11, 14, 11);
  line(s, 3, 6, 15); line(s, 9, 12, 15);
  pixel(s, 5, 5); pixel(s, 10, 5);
}

void drawTide(PetSprite16 &s, bool phase) {
  line(s, 3, 10, 4); pixel(s, 2, 5); pixel(s, 11, 5);
  column(s, 1, 6, 9); column(s, 12, 6, 10);
  line(s, 2, 11, 11); pixel(s, 4, 6); line(s, 5, 8, 8);
  pixel(s, 13, 7); pixel(s, 14, phase ? 6 : 8);
  pixel(s, 15, 5); pixel(s, 15, 9); pixel(s, 14, 10);
  line(s, 5, 10, 14); line(s, 4, 7, 15); line(s, 9, 12, 15);
  pixel(s, 7, 3); pixel(s, 8, 2); pixel(s, 9, 3);
}

void drawShadow(PetSprite16 &s, bool phase) {
  pixel(s, 3, 0); pixel(s, 4, 1); pixel(s, 11, 0); pixel(s, 10, 1);
  box(s, 3, 2, 12, 9); pixel(s, 5, 5); pixel(s, 10, 5);
  line(s, 6, 9, 7); column(s, 5, 10, 14); column(s, 10, 10, 14);
  line(s, phase ? 1 : 2, 4, 11); line(s, 11, phase ? 14 : 13, 11);
  line(s, 3, 6, 15); line(s, 9, 12, 15);
  pixel(s, 13, 12); pixel(s, 14, 11); pixel(s, 15, phase ? 10 : 12);
}

void drawSky(PetSprite16 &s, bool phase) {
  pixel(s, 7, 2); pixel(s, 8, 0); pixel(s, 9, 2);
  box(s, 4, 3, 11, 10); pixel(s, 6, 5); pixel(s, 9, 5);
  line(s, 5, 9, 8); line(s, 0, 3, phase ? 6 : 8);
  line(s, 12, 15, phase ? 8 : 6);
  column(s, 6, 11, 14); column(s, 9, 11, 14);
  line(s, 4, 7, 15); line(s, 8, 11, 15);
}

void drawMachine(PetSprite16 &s, bool phase) {
  column(s, 8, 0, 1); line(s, 5, 11, 2); box(s, 3, 3, 12, 9);
  line(s, 5, 10, 5); pixel(s, 6, 5, false); pixel(s, 9, 5, false);
  line(s, 6, 9, 8); box(s, 5, 10, 10, 14);
  line(s, phase ? 1 : 2, 4, 11); line(s, 11, phase ? 14 : 13, 11);
  line(s, 3, 6, 15); line(s, 9, 12, 15);
}

void addStage(PetSprite16 &s, uint8_t stage) {
  if (stage >= 3) { pixel(s, 1, 3); pixel(s, 14, 3); }
  if (stage >= 4) { pixel(s, 1, 12); pixel(s, 14, 12); }
  if (stage >= 5) { pixel(s, 2, 1); pixel(s, 13, 1); }
  if (stage >= 6) { line(s, 0, 2, 0); line(s, 13, 15, 0); }
}

void applyPose(PetSprite16 &s, PetPose pose, bool phase) {
  switch (pose) {
    case PetPose::Walk: pixel(s, phase ? 5 : 10, 14, false); break;
    case PetPose::Happy: line(s, 5, 6, 6); line(s, 9, 10, 6); break;
    case PetPose::Refuse: line(s, 6, 9, 8); break;
    case PetPose::Eat:
      if (phase) box(s, 6, 7, 9, 10);
      else line(s, 6, 9, 9);
      break;
    case PetPose::Attack: line(s, 12, 15, 9); break;
    case PetPose::Hit: pixel(s, 5, 5, false); pixel(s, 6, 6); break;
    case PetPose::Tired: line(s, 5, 7, 6); line(s, 9, 11, 6); break;
    case PetPose::Sleep:
      line(s, 5, 7, 6); line(s, 9, 11, 6);
      line(s, phase ? 12 : 13, 15, phase ? 2 : 3);
      break;
    case PetPose::Idle: break;
  }
}

void drawArenaFoe(PetSprite16 &s, bool phase) {
  // Original low-profile clockwork beetle, facing left toward the player.
  pixel(s, 3, 6); pixel(s, 2, 6); pixel(s, 4, 7);
  box(s, 4, 7, 12, 11); pixel(s, 5, 8); line(s, 7, 10, 9);
  pixel(s, 13, 8); pixel(s, 14, 7); pixel(s, 14, 11);
  line(s, 2, 5, phase ? 13 : 14); line(s, 7, 9, phase ? 14 : 13);
  line(s, 11, 14, phase ? 13 : 14);
  pixel(s, 1, 15); pixel(s, 5, 15); pixel(s, 10, 15); pixel(s, 15, 15);
}

}  // namespace

bool generatePetSprite(SpeciesId speciesId, PetPose pose,
                       uint8_t frame, PetSprite16 &sprite) {
  const SpeciesDefinition *definition = speciesById(speciesId);
  if (definition == nullptr) { sprite = {}; return false; }
  sprite = {};
  const bool phase = (frame & 1U) != 0;
  const uint8_t stage = static_cast<uint8_t>(definition->stage);
  if (stage < 2) drawHatchling(sprite, definition->family, stage, phase);
  else {
    switch (definition->family) {
      case 0: drawEmber(sprite, phase); break;
      case 1: drawMoss(sprite, phase); break;
      case 2: drawTide(sprite, phase); break;
      case 3: drawShadow(sprite, phase); break;
      case 4: drawSky(sprite, phase); break;
      default: drawMachine(sprite, phase); break;
    }
    addStage(sprite, stage);
  }
  applyPose(sprite, pose, phase);
  return true;
}

bool generateBattleEnemySprite(PetPose pose, uint8_t frame,
                               PetSprite16 &sprite) {
  sprite = {};
  const bool phase = (frame & 1U) != 0;
  drawArenaFoe(sprite, phase);
  if (pose == PetPose::Attack) line(sprite, 0, 4, 10);
  if (pose == PetPose::Hit) pixel(sprite, 4, 8, false);
  return true;
}

bool generateOriginalMeatSprite(MealStage stage, TinySprite8 &sprite) {
  static constexpr uint8_t FRAMES[3][8] = {
      {0x03, 0x1D, 0x2A, 0x5E, 0x7E, 0x7C, 0xB8, 0xC0},
      {0x03, 0x0D, 0x1E, 0x16, 0x2C, 0x50, 0xA0, 0xC0},
      {0x03, 0x05, 0x0A, 0x14, 0x28, 0x50, 0xA0, 0xC0},
  };
  const uint8_t index = static_cast<uint8_t>(stage);
  if (index >= 3) { sprite = {}; return false; }
  sprite = {}; sprite.width = 8; sprite.height = 8;
  for (uint8_t row = 0; row < 8; ++row) sprite.rows[row] = FRAMES[index][row];
  return true;
}

bool generateClassicPoopSprite(uint8_t frame, TinySprite8 &sprite) {
  static constexpr uint8_t FRAMES[2][8] = {
      {0x80, 0x42, 0x81, 0x12, 0x18, 0x34, 0x5E, 0x7E},
      {0x01, 0x42, 0x81, 0x48, 0x18, 0x2C, 0x7A, 0x7E},
  };
  sprite = {}; sprite.width = 8; sprite.height = 8;
  for (uint8_t row = 0; row < 8; ++row) sprite.rows[row] = FRAMES[frame & 1U][row];
  return true;
}

uint32_t petSpriteSignature(const PetSprite16 &sprite) {
  uint32_t hash = 2166136261UL;
  for (uint8_t row = 0; row < 16; ++row) {
    hash ^= sprite.rows[row] & 0xFFU; hash *= 16777619UL;
    hash ^= sprite.rows[row] >> 8; hash *= 16777619UL;
  }
  return hash;
}

}  // namespace FullGame
