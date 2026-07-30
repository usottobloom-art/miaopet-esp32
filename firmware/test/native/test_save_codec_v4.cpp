#include <array>
#include <cassert>
#include <cstring>
#include <iostream>

#include "../../src/features/PetRules.h"
#include "../../src/storage/SaveCodecV4.h"

int main() {
  using namespace FullGame;

  GameState source = {};
  initializeGame(source, 0);
  source.contentVersion = 7;
  source.volume = 8;
  source.savedEpochUtc = 1785067200LL;
  source.timezoneMinutes = 8 * 60;
  source.clockQuality = ClockQuality::Ntp;
  source.autoSleepEnabled = false;
  source.slots[1].unlocked = true;
  source.slots[1].occupied = true;
  source.slots[1].pet = {};
  source.slots[1].pet.speciesId = 33;
  source.slots[1].pet.stage =
      static_cast<uint8_t>(PetStage::BabyI);
  source.slots[1].pet.satiety = 44;
  source.slots[1].pet.power = 12;
  source.slots[1].pet.mood = 73;
  source.slots[1].pet.energy = 88;
  source.slots[1].pet.cleanliness = 92;
  source.slots[1].pet.nextPoopInMin = 18;
  markDexSeen(source, 33);
  assert(validateGameState(source));

  std::array<uint8_t, MAX_SAVE_V4_BYTES> encoded = {};
  size_t written = 0;
  assert(encodeGameStateV4(
             source, 42, encoded.data(), encoded.size(),
             written) == SaveCodecResult::Ok);
  assert(written == 331);

  GameState decoded = {};
  uint32_t sequence = 0;
  assert(decodeGameStateV4(
             encoded.data(), written, decoded, sequence) ==
         SaveCodecResult::Ok);
  assert(sequence == 42);
  assert(decoded.contentVersion == source.contentVersion);
  assert(decoded.volume == source.volume);
  assert(decoded.savedEpochUtc == source.savedEpochUtc);
  assert(decoded.timezoneMinutes == source.timezoneMinutes);
  assert(decoded.clockQuality == ClockQuality::Ntp);
  assert(!decoded.autoSleepEnabled);
  assert(decoded.slots[0].pet.speciesId == 0);
  assert(decoded.slots[1].pet.speciesId == 33);
  assert(decoded.slots[1].pet.mood == 73);
  assert(dexSeen(decoded, 0));
  assert(dexSeen(decoded, 33));
  assert(validateGameState(decoded));

  std::array<uint8_t, MAX_SAVE_V4_BYTES> corrupted = encoded;
  corrupted[written - 1] ^= 0x80;
  assert(decodeGameStateV4(
             corrupted.data(), written, decoded, sequence) ==
         SaveCodecResult::CrcMismatch);
  assert(decodeGameStateV4(
             encoded.data(), written - 1, decoded, sequence) ==
         SaveCodecResult::WrongPayloadSize);

  GameState invalid = source;
  invalid.slots[0].pet.winCount = 2;
  invalid.slots[0].pet.battleCount = 1;
  assert(encodeGameStateV4(
             invalid, 43, encoded.data(), encoded.size(),
             written) == SaveCodecResult::InvalidState);

  std::cout << "V4 save codec tests passed\n";
  return 0;
}
