#include "FullSaveRepository.h"

#include "SaveCodecV4.h"

namespace FullGame {
namespace {

constexpr char NVS_NAMESPACE[] = "dvpet4";
constexpr char SLOT_KEYS[2][4] = {"v40", "v41"};

}  // namespace

bool FullSaveRepository::begin() {
  lastError_ = nullptr;
  ready_ = preferences_.begin(NVS_NAMESPACE, false);
  if (!ready_) {
    lastError_ = "无法打开 V4 存档区";
  }
  return ready_;
}

void FullSaveRepository::end() {
  if (ready_) {
    preferences_.end();
  }
  ready_ = false;
}

bool FullSaveRepository::sequenceIsNewer(
    uint32_t candidate, uint32_t reference) {
  return static_cast<int32_t>(candidate - reference) > 0;
}

bool FullSaveRepository::readSlot(uint8_t slot,
                                  SlotRecord &record) {
  record = {};
  if (!ready_ || slot >= 2 ||
      !preferences_.isKey(SLOT_KEYS[slot])) {
    return false;
  }
  const size_t length =
      preferences_.getBytesLength(SLOT_KEYS[slot]);
  if (length == 0 || length > sizeof(record.bytes)) {
    return false;
  }
  if (preferences_.getBytes(
          SLOT_KEYS[slot], record.bytes, length) != length) {
    return false;
  }

  GameState decoded = {};
  uint32_t sequence = 0;
  if (decodeGameStateV4(record.bytes, length, decoded,
                        sequence) != SaveCodecResult::Ok) {
    return false;
  }
  record.valid = true;
  record.sequence = sequence;
  record.length = length;
  return true;
}

int8_t FullSaveRepository::newestSlot(
    SlotRecord records[2]) {
  readSlot(0, records[0]);
  readSlot(1, records[1]);
  if (!records[0].valid && !records[1].valid) {
    return -1;
  }
  return records[1].valid &&
                 (!records[0].valid ||
                  sequenceIsNewer(records[1].sequence,
                                  records[0].sequence))
             ? 1
             : 0;
}

SaveRepositoryResult FullSaveRepository::load(
    GameState &game, uint32_t &sequence) {
  sequence = 0;
  if (!ready_) {
    lastError_ = "V4 存档区尚未初始化";
    return SaveRepositoryResult::NotReady;
  }

  SlotRecord records[2] = {};
  const int8_t slot = newestSlot(records);
  if (slot < 0) {
    lastError_ = "没有可用的 V4 存档";
    return SaveRepositoryResult::NoValidSave;
  }
  const SaveCodecResult result = decodeGameStateV4(
      records[slot].bytes, records[slot].length, game, sequence);
  if (result != SaveCodecResult::Ok) {
    lastError_ = "V4 存档解码失败";
    return SaveRepositoryResult::VerifyFailed;
  }
  lastError_ = nullptr;
  return SaveRepositoryResult::Ok;
}

SaveRepositoryResult FullSaveRepository::save(
    const GameState &game, uint32_t &sequence) {
  if (!ready_) {
    lastError_ = "V4 存档区尚未初始化";
    return SaveRepositoryResult::NotReady;
  }

  SlotRecord records[2] = {};
  const int8_t currentSlot = newestSlot(records);
  const uint8_t targetSlot =
      currentSlot < 0 ? 0
                      : static_cast<uint8_t>(1 - currentSlot);
  const uint32_t nextSequence =
      currentSlot < 0 ? 1
                      : records[currentSlot].sequence + 1;

  uint8_t encoded[MAX_SAVE_V4_BYTES] = {};
  size_t encodedLength = 0;
  if (encodeGameStateV4(game, nextSequence, encoded,
                        sizeof(encoded), encodedLength) !=
      SaveCodecResult::Ok) {
    lastError_ = "V4 存档编码失败";
    return SaveRepositoryResult::EncodeFailed;
  }
  if (preferences_.putBytes(SLOT_KEYS[targetSlot], encoded,
                            encodedLength) != encodedLength) {
    lastError_ = "V4 存档写入不完整";
    return SaveRepositoryResult::WriteFailed;
  }

  SlotRecord verified = {};
  if (!readSlot(targetSlot, verified) ||
      verified.sequence != nextSequence ||
      verified.length != encodedLength) {
    lastError_ = "V4 存档回读校验失败";
    return SaveRepositoryResult::VerifyFailed;
  }

  sequence = nextSequence;
  lastError_ = nullptr;
  return SaveRepositoryResult::Ok;
}

bool FullSaveRepository::hasValidSave() {
  if (!ready_) {
    return false;
  }
  SlotRecord records[2] = {};
  return newestSlot(records) >= 0;
}

}  // namespace FullGame
