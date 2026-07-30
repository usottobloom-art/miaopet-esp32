#include <array>
#include <cassert>
#include <iostream>

#include "../../src/content/PlayableRoster.h"
#include "../../src/visual/PetSpriteGenerator.h"

namespace {

int lowestOccupiedRow(const FullGame::PetSprite16 &sprite) {
  for (int row = 15; row >= 0; --row) {
    if (sprite.rows[row] != 0) {
      return row;
    }
  }
  return -1;
}

int litPixelCount(const FullGame::PetSprite16 &sprite) {
  int count = 0;
  for (uint16_t row : sprite.rows) {
    for (uint8_t bit = 0; bit < 16; ++bit) {
      if ((row & (1U << bit)) != 0U) {
        ++count;
      }
    }
  }
  return count;
}

int litPixelCount(const FullGame::TinySprite8 &sprite) {
  int count = 0;
  for (uint8_t row = 0; row < sprite.height; ++row) {
    for (uint8_t bit = 0; bit < sprite.width; ++bit) {
      if ((sprite.rows[row] & (1U << bit)) != 0U) {
        ++count;
      }
    }
  }
  return count;
}

int horizontalClusterCount(uint16_t row) {
  int clusters = 0;
  bool occupied = false;
  for (uint8_t column = 0; column < 16; ++column) {
    const bool next = (row & (0x8000U >> column)) != 0U;
    if (next && !occupied) {
      ++clusters;
    }
    occupied = next;
  }
  return clusters;
}

}  // namespace

int main() {
  using namespace FullGame;

  constexpr std::array<SpeciesId, 3> lockedRoute = {2, 6, 24};
  constexpr std::array<PetPose, 9> poses = {
      PetPose::Idle, PetPose::Walk, PetPose::Happy,
      PetPose::Refuse, PetPose::Eat, PetPose::Attack,
      PetPose::Hit, PetPose::Tired, PetPose::Sleep};

  // The locked signature route uses three fully authored sprite sets. Every
  // action has two real frames, remains grounded, and cannot collapse into
  // another member's silhouette.
  for (PetPose pose : poses) {
    std::array<uint32_t, 3> frameZeroSignatures = {};
    std::array<uint32_t, 3> frameOneSignatures = {};
    for (size_t member = 0; member < lockedRoute.size(); ++member) {
      PetSprite16 frameZero = {};
      PetSprite16 frameOne = {};
      assert(generatePetSprite(lockedRoute[member], pose, 0, frameZero));
      assert(generatePetSprite(lockedRoute[member], pose, 1, frameOne));
      frameZeroSignatures[member] = petSpriteSignature(frameZero);
      frameOneSignatures[member] = petSpriteSignature(frameOne);
      assert(frameZeroSignatures[member] != 0);
      assert(frameOneSignatures[member] != 0);
      assert(frameZeroSignatures[member] != frameOneSignatures[member]);
      assert(lowestOccupiedRow(frameZero) == 15);
      assert(lowestOccupiedRow(frameOne) == 15);
      for (size_t previous = 0; previous < member; ++previous) {
        assert(frameZeroSignatures[previous] !=
               frameZeroSignatures[member]);
        assert(frameOneSignatures[previous] !=
               frameOneSignatures[member]);
      }
    }
  }

  std::array<uint32_t, PLAYABLE_SPECIES_COUNT> signatures = {};
  for (SpeciesId id = 0; id < SPECIES_COUNT; ++id) {
    PetSprite16 idleHigh = {};
    PetSprite16 idleLow = {};
    PetSprite16 attack = {};
    PetSprite16 sleep = {};
    PetSprite16 eatOpen = {};
    PetSprite16 eatClosed = {};
    assert(generatePetSprite(id, PetPose::Idle, 0, idleHigh));
    assert(generatePetSprite(id, PetPose::Idle, 1, idleLow));
    assert(generatePetSprite(id, PetPose::Attack, 1, attack));
    assert(generatePetSprite(id, PetPose::Sleep, 0, sleep));
    assert(generatePetSprite(id, PetPose::Eat, 0, eatClosed));
    assert(generatePetSprite(id, PetPose::Eat, 1, eatOpen));
    const uint32_t high = petSpriteSignature(idleHigh);
    assert(high != 0);
    assert(petSpriteSignature(idleLow) != high);
    // Both breathing frames stay on the same ground line; no whole-sprite
    // bounce is permitted.
    assert(lowestOccupiedRow(idleHigh) == 15);
    assert(lowestOccupiedRow(idleLow) == 15);
    assert(petSpriteSignature(attack) != high);
    assert(petSpriteSignature(sleep) != high);
    assert(petSpriteSignature(eatClosed) !=
           petSpriteSignature(eatOpen));
  }

  for (size_t index = 0; index < PLAYABLE_SPECIES_COUNT; ++index) {
    PetSprite16 idle = {};
    assert(generatePetSprite(playableSpeciesAt(index),
                             PetPose::Idle, 0, idle));
    signatures[index] = petSpriteSignature(idle);
    for (size_t previous = 0; previous < index; ++previous) {
      if (signatures[previous] == signatures[index]) {
        std::cerr << "duplicate curated sprites: "
                  << playableSpeciesAt(previous) << " and "
                  << playableSpeciesAt(index) << "\n";
      }
      assert(signatures[previous] != signatures[index]);
    }
  }

  PetSprite16 invalid = {};
  assert(!generatePetSprite(
      INVALID_SPECIES_ID, PetPose::Idle, 0, invalid));

  PetSprite16 player = {};
  PetSprite16 foeIdle0 = {};
  PetSprite16 foeIdle1 = {};
  PetSprite16 foeAttack = {};
  PetSprite16 foeHit = {};
  assert(generatePetSprite(2, PetPose::Idle, 0, player));
  assert(generateBattleEnemySprite(PetPose::Idle, 0, foeIdle0));
  assert(generateBattleEnemySprite(PetPose::Idle, 1, foeIdle1));
  assert(generateBattleEnemySprite(PetPose::Attack, 1, foeAttack));
  assert(generateBattleEnemySprite(PetPose::Hit, 1, foeHit));
  assert(lowestOccupiedRow(foeIdle0) == 15);
  assert(lowestOccupiedRow(foeIdle1) == 15);
  // The original clockwork beetle uses the full horizontal cell while
  // keeping a low arena profile.
  for (uint8_t row = 0; row < 6; ++row) {
    assert(foeIdle0.rows[row] == 0);
  }
  assert(litPixelCount(foeIdle0) <=
         litPixelCount(player) + 20);
  assert(horizontalClusterCount(foeIdle0.rows[15]) == 4);
  assert(horizontalClusterCount(foeIdle1.rows[15]) == 4);
  assert(foeIdle0.rows[7] != 0);
  assert(foeIdle0.rows[11] != 0);
  assert(petSpriteSignature(foeIdle0) !=
         petSpriteSignature(foeIdle1));
  assert(petSpriteSignature(foeAttack) !=
         petSpriteSignature(foeIdle0));
  assert(petSpriteSignature(foeHit) !=
         petSpriteSignature(foeIdle0));

  TinySprite8 mealFull = {};
  TinySprite8 mealHalf = {};
  TinySprite8 mealEmpty = {};
  assert(generateOriginalMeatSprite(MealStage::Full, mealFull));
  assert(generateOriginalMeatSprite(MealStage::Half, mealHalf));
  assert(generateOriginalMeatSprite(MealStage::Empty, mealEmpty));
  assert(mealFull.width == 8 && mealFull.height == 8);
  assert(litPixelCount(mealFull) > litPixelCount(mealHalf));
  assert(litPixelCount(mealHalf) > litPixelCount(mealEmpty));
  // Lock the exact upstream SYMBOL_MEAT/10/11 bytes, not merely silhouettes.
  assert(mealFull.rows[0] == 0b00000011);
  assert(mealFull.rows[3] == 0b01011110);
  assert(mealFull.rows[7] == 0b11000000);
  assert(mealHalf.rows[1] == 0b00001101);
  assert(mealHalf.rows[4] == 0b00101100);
  assert(mealEmpty.rows[1] == 0b00000101);
  assert(mealEmpty.rows[3] == 0b00010100);
  assert(mealEmpty.rows[7] == 0b11000000);
  TinySprite8 invalidMeal = {};
  assert(!generateOriginalMeatSprite(
      static_cast<MealStage>(255), invalidMeal));

  TinySprite8 poopCurlLeft = {};
  TinySprite8 poopCurlRight = {};
  assert(generateClassicPoopSprite(0, poopCurlLeft));
  assert(generateClassicPoopSprite(1, poopCurlRight));
  assert(poopCurlLeft.width == 8 && poopCurlLeft.height == 8);
  assert(poopCurlLeft.rows[0] != poopCurlRight.rows[0]);
  assert(poopCurlLeft.rows[0] == 0b10000000);
  assert(poopCurlRight.rows[0] == 0b00000001);
  assert(poopCurlLeft.rows[7] == 0b01111110);
  assert(poopCurlRight.rows[7] == 0b01111110);
  assert(litPixelCount(poopCurlLeft) ==
         litPixelCount(poopCurlRight));

  std::cout << "Pet sprite generator tests passed, curated="
            << PLAYABLE_SPECIES_COUNT << "\n";
  return 0;
}
