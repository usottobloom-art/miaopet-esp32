#pragma once

#include <cstddef>
#include <cstdint>

#include "../core/FullPetModel.h"

namespace FullGame {

constexpr uint32_t SAVE_MAGIC_V4 = 0x44565034UL;  // "DVP4"
constexpr uint16_t SAVE_FORMAT_VERSION_V4 = 4;
constexpr uint32_t CONTENT_SCHEMA_VERSION = 1;
constexpr size_t MAX_SAVE_V4_BYTES = 384;

enum class SaveCodecResult : uint8_t {
  Ok = 0,
  NullArgument,
  BufferTooSmall,
  Truncated,
  WrongMagic,
  WrongVersion,
  WrongPayloadSize,
  WrongContentVersion,
  CrcMismatch,
  InvalidState,
};

SaveCodecResult encodeGameStateV4(
    const GameState &game, uint32_t sequence,
    uint8_t *output, size_t capacity, size_t &written);

SaveCodecResult decodeGameStateV4(
    const uint8_t *input, size_t length, GameState &game,
    uint32_t &sequence);

uint32_t saveCrc32(const uint8_t *data, size_t length);

}  // namespace FullGame
