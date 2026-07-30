#include "SaveCodecV4.h"

#include <cstring>

#include "../features/PetRules.h"

namespace FullGame {
namespace {

constexpr size_t HEADER_SIZE = 20;
constexpr size_t PET_SIZE = 50;
constexpr size_t SLOT_SIZE = 53;
constexpr size_t GLOBAL_SIZE =
    4 + 1 + 1 + 4 + 8 + 2 + 1 + 1 +
    Balance::DEX_BYTE_COUNT;
constexpr size_t PAYLOAD_SIZE =
    GLOBAL_SIZE + Balance::SLOT_COUNT * SLOT_SIZE;
constexpr size_t RECORD_SIZE = HEADER_SIZE + PAYLOAD_SIZE;
constexpr size_t CRC_OFFSET = 16;

static_assert(PAYLOAD_SIZE == 311,
              "V4 payload layout changed");
static_assert(RECORD_SIZE == 331,
              "V4 record layout changed");
static_assert(SLOT_SIZE == PET_SIZE + 3,
              "V4 slot layout changed");
static_assert(RECORD_SIZE <= MAX_SAVE_V4_BYTES,
              "V4 record exceeds bounded buffer");

class Writer {
 public:
  Writer(uint8_t *data, size_t capacity)
      : data_(data), capacity_(capacity) {}

  bool write8(uint8_t value) {
    if (position_ + 1 > capacity_) {
      return false;
    }
    data_[position_++] = value;
    return true;
  }

  bool write16(uint16_t value) {
    return write8(static_cast<uint8_t>(value)) &&
           write8(static_cast<uint8_t>(value >> 8));
  }

  bool write32(uint32_t value) {
    return write16(static_cast<uint16_t>(value)) &&
           write16(static_cast<uint16_t>(value >> 16));
  }

  bool write64(uint64_t value) {
    return write32(static_cast<uint32_t>(value)) &&
           write32(static_cast<uint32_t>(value >> 32));
  }

  bool writeBytes(const uint8_t *bytes, size_t length) {
    if (bytes == nullptr || position_ + length > capacity_) {
      return false;
    }
    std::memcpy(data_ + position_, bytes, length);
    position_ += length;
    return true;
  }

  size_t position() const { return position_; }

 private:
  uint8_t *data_;
  size_t capacity_;
  size_t position_ = 0;
};

class Reader {
 public:
  Reader(const uint8_t *data, size_t length)
      : data_(data), length_(length) {}

  bool read8(uint8_t &value) {
    if (position_ + 1 > length_) {
      return false;
    }
    value = data_[position_++];
    return true;
  }

  bool read16(uint16_t &value) {
    uint8_t low = 0;
    uint8_t high = 0;
    if (!read8(low) || !read8(high)) {
      return false;
    }
    value = static_cast<uint16_t>(low) |
            static_cast<uint16_t>(high) << 8;
    return true;
  }

  bool read32(uint32_t &value) {
    uint16_t low = 0;
    uint16_t high = 0;
    if (!read16(low) || !read16(high)) {
      return false;
    }
    value = static_cast<uint32_t>(low) |
            static_cast<uint32_t>(high) << 16;
    return true;
  }

  bool read64(uint64_t &value) {
    uint32_t low = 0;
    uint32_t high = 0;
    if (!read32(low) || !read32(high)) {
      return false;
    }
    value = static_cast<uint64_t>(low) |
            static_cast<uint64_t>(high) << 32;
    return true;
  }

  bool readBytes(uint8_t *bytes, size_t length) {
    if (bytes == nullptr || position_ + length > length_) {
      return false;
    }
    std::memcpy(bytes, data_ + position_, length);
    position_ += length;
    return true;
  }

  size_t position() const { return position_; }

 private:
  const uint8_t *data_;
  size_t length_;
  size_t position_ = 0;
};

bool writePet(Writer &writer, const PetState &pet) {
  return writer.write16(pet.speciesId) &&
         writer.write16(pet.preFusionSpeciesId) &&
         writer.write16(pet.previousSpeciesId) &&
         writer.write8(pet.stage) &&
         writer.write8(pet.satiety) &&
         writer.write8(pet.power) &&
         writer.write8(pet.mood) &&
         writer.write8(pet.energy) &&
         writer.write8(pet.cleanliness) &&
         writer.write8(pet.poopCount) &&
         writer.write8(pet.injured ? 1 : 0) &&
         writer.write8(static_cast<uint8_t>(pet.activity)) &&
         writer.write8(
             static_cast<uint8_t>(pet.fusionPartnerSlot)) &&
         writer.write16(pet.experience) &&
         writer.write32(pet.ageMinutes) &&
         writer.write16(pet.trainingCount) &&
         writer.write16(pet.battleCount) &&
         writer.write16(pet.winCount) &&
         writer.write16(pet.careMistakes) &&
         writer.write16(pet.routeCooldownMin) &&
         writer.write16(pet.nextPoopInMin) &&
         writer.write16(pet.satietyAccumulatorMin) &&
         writer.write16(pet.energyAccumulatorMin) &&
         writer.write16(pet.starvingEnergyAccumulatorMin) &&
         writer.write16(pet.starvingMoodAccumulatorMin) &&
         writer.write16(pet.dirtyMoodAccumulatorMin) &&
         writer.write16(pet.injuredMoodAccumulatorMin) &&
         writer.write16(pet.dirtyAccumulatorMin) &&
         writer.write16(pet.neglectAccumulatorMin);
}

bool readPet(Reader &reader, PetState &pet) {
  uint8_t injured = 0;
  uint8_t activity = 0;
  uint8_t partner = 0;
  if (!reader.read16(pet.speciesId) ||
      !reader.read16(pet.preFusionSpeciesId) ||
      !reader.read16(pet.previousSpeciesId) ||
      !reader.read8(pet.stage) ||
      !reader.read8(pet.satiety) ||
      !reader.read8(pet.power) ||
      !reader.read8(pet.mood) ||
      !reader.read8(pet.energy) ||
      !reader.read8(pet.cleanliness) ||
      !reader.read8(pet.poopCount) ||
      !reader.read8(injured) ||
      !reader.read8(activity) ||
      !reader.read8(partner) ||
      !reader.read16(pet.experience) ||
      !reader.read32(pet.ageMinutes) ||
      !reader.read16(pet.trainingCount) ||
      !reader.read16(pet.battleCount) ||
      !reader.read16(pet.winCount) ||
      !reader.read16(pet.careMistakes) ||
      !reader.read16(pet.routeCooldownMin) ||
      !reader.read16(pet.nextPoopInMin) ||
      !reader.read16(pet.satietyAccumulatorMin) ||
      !reader.read16(pet.energyAccumulatorMin) ||
      !reader.read16(pet.starvingEnergyAccumulatorMin) ||
      !reader.read16(pet.starvingMoodAccumulatorMin) ||
      !reader.read16(pet.dirtyMoodAccumulatorMin) ||
      !reader.read16(pet.injuredMoodAccumulatorMin) ||
      !reader.read16(pet.dirtyAccumulatorMin) ||
      !reader.read16(pet.neglectAccumulatorMin)) {
    return false;
  }
  if (injured > 1 || activity >
                          static_cast<uint8_t>(
                              Activity::NurseryFrozen)) {
    return false;
  }
  pet.injured = injured != 0;
  pet.activity = static_cast<Activity>(activity);
  pet.fusionPartnerSlot = static_cast<int8_t>(partner);
  return true;
}

bool writeSlot(Writer &writer, const SlotState &slot) {
  return writer.write8(slot.unlocked ? 1 : 0) &&
         writer.write8(slot.occupied ? 1 : 0) &&
         writer.write8(slot.lockedByFusion ? 1 : 0) &&
         writePet(writer, slot.pet);
}

bool readSlot(Reader &reader, SlotState &slot) {
  uint8_t unlocked = 0;
  uint8_t occupied = 0;
  uint8_t locked = 0;
  if (!reader.read8(unlocked) ||
      !reader.read8(occupied) ||
      !reader.read8(locked) ||
      unlocked > 1 || occupied > 1 || locked > 1 ||
      !readPet(reader, slot.pet)) {
    return false;
  }
  slot.unlocked = unlocked != 0;
  slot.occupied = occupied != 0;
  slot.lockedByFusion = locked != 0;
  return true;
}

void write32At(uint8_t *data, size_t offset, uint32_t value) {
  data[offset] = static_cast<uint8_t>(value);
  data[offset + 1] = static_cast<uint8_t>(value >> 8);
  data[offset + 2] = static_cast<uint8_t>(value >> 16);
  data[offset + 3] = static_cast<uint8_t>(value >> 24);
}

uint32_t recordCrc(const uint8_t *data, size_t length) {
  uint8_t copy[MAX_SAVE_V4_BYTES] = {};
  if (length > sizeof(copy)) {
    return 0;
  }
  std::memcpy(copy, data, length);
  write32At(copy, CRC_OFFSET, 0);
  return saveCrc32(copy, length);
}

}  // namespace

uint32_t saveCrc32(const uint8_t *data, size_t length) {
  if (data == nullptr) {
    return 0;
  }
  uint32_t crc = 0xFFFFFFFFUL;
  for (size_t index = 0; index < length; ++index) {
    crc ^= data[index];
    for (uint8_t bit = 0; bit < 8; ++bit) {
      const uint32_t mask = -(crc & 1UL);
      crc = (crc >> 1) ^
            (0xEDB88320UL & mask);
    }
  }
  return ~crc;
}

SaveCodecResult encodeGameStateV4(
    const GameState &game, uint32_t sequence,
    uint8_t *output, size_t capacity, size_t &written) {
  written = 0;
  if (output == nullptr) {
    return SaveCodecResult::NullArgument;
  }
  if (!validateGameState(game)) {
    return SaveCodecResult::InvalidState;
  }
  if (capacity < RECORD_SIZE) {
    return SaveCodecResult::BufferTooSmall;
  }

  Writer writer(output, capacity);
  if (!writer.write32(SAVE_MAGIC_V4) ||
      !writer.write16(SAVE_FORMAT_VERSION_V4) ||
      !writer.write16(PAYLOAD_SIZE) ||
      !writer.write32(sequence) ||
      !writer.write32(CONTENT_SCHEMA_VERSION) ||
      !writer.write32(0) ||
      !writer.write32(game.contentVersion) ||
      !writer.write8(game.activeSlot) ||
      !writer.write8(game.volume) ||
      !writer.write32(game.randomState) ||
      !writer.write64(
          static_cast<uint64_t>(game.savedEpochUtc)) ||
      !writer.write16(
          static_cast<uint16_t>(game.timezoneMinutes)) ||
      !writer.write8(
          static_cast<uint8_t>(game.clockQuality)) ||
      !writer.write8(game.autoSleepEnabled ? 1 : 0) ||
      !writer.writeBytes(game.dex, sizeof(game.dex))) {
    return SaveCodecResult::BufferTooSmall;
  }
  for (uint8_t slot = 0; slot < Balance::SLOT_COUNT; ++slot) {
    if (!writeSlot(writer, game.slots[slot])) {
      return SaveCodecResult::BufferTooSmall;
    }
  }
  if (writer.position() != RECORD_SIZE) {
    return SaveCodecResult::WrongPayloadSize;
  }

  write32At(output, CRC_OFFSET,
            recordCrc(output, RECORD_SIZE));
  written = RECORD_SIZE;
  return SaveCodecResult::Ok;
}

SaveCodecResult decodeGameStateV4(
    const uint8_t *input, size_t length, GameState &game,
    uint32_t &sequence) {
  sequence = 0;
  if (input == nullptr) {
    return SaveCodecResult::NullArgument;
  }
  if (length < HEADER_SIZE) {
    return SaveCodecResult::Truncated;
  }

  Reader reader(input, length);
  uint32_t magic = 0;
  uint16_t version = 0;
  uint16_t payloadSize = 0;
  uint32_t contentSchema = 0;
  uint32_t storedCrc = 0;
  if (!reader.read32(magic) ||
      !reader.read16(version) ||
      !reader.read16(payloadSize) ||
      !reader.read32(sequence) ||
      !reader.read32(contentSchema) ||
      !reader.read32(storedCrc)) {
    return SaveCodecResult::Truncated;
  }
  if (magic != SAVE_MAGIC_V4) {
    return SaveCodecResult::WrongMagic;
  }
  if (version != SAVE_FORMAT_VERSION_V4) {
    return SaveCodecResult::WrongVersion;
  }
  if (payloadSize != PAYLOAD_SIZE ||
      length != HEADER_SIZE + payloadSize) {
    return SaveCodecResult::WrongPayloadSize;
  }
  if (contentSchema != CONTENT_SCHEMA_VERSION) {
    return SaveCodecResult::WrongContentVersion;
  }
  if (storedCrc != recordCrc(input, length)) {
    return SaveCodecResult::CrcMismatch;
  }

  GameState decoded = {};
  uint64_t savedEpoch = 0;
  uint16_t timezone = 0;
  uint8_t clockQuality = 0;
  uint8_t autoSleepEnabled = 0;
  if (!reader.read32(decoded.contentVersion) ||
      !reader.read8(decoded.activeSlot) ||
      !reader.read8(decoded.volume) ||
      !reader.read32(decoded.randomState) ||
      !reader.read64(savedEpoch) ||
      !reader.read16(timezone) ||
      !reader.read8(clockQuality) ||
      !reader.read8(autoSleepEnabled) ||
      clockQuality >
          static_cast<uint8_t>(ClockQuality::Ntp) ||
      autoSleepEnabled > 1 ||
      !reader.readBytes(decoded.dex, sizeof(decoded.dex))) {
    return SaveCodecResult::Truncated;
  }
  decoded.savedEpochUtc = static_cast<int64_t>(savedEpoch);
  decoded.timezoneMinutes = static_cast<int16_t>(timezone);
  decoded.clockQuality =
      static_cast<ClockQuality>(clockQuality);
  decoded.autoSleepEnabled = autoSleepEnabled != 0;
  for (uint8_t slot = 0; slot < Balance::SLOT_COUNT; ++slot) {
    if (!readSlot(reader, decoded.slots[slot])) {
      return SaveCodecResult::InvalidState;
    }
  }
  if (reader.position() != length ||
      !validateGameState(decoded)) {
    return SaveCodecResult::InvalidState;
  }
  game = decoded;
  return SaveCodecResult::Ok;
}

}  // namespace FullGame
