#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "../core/FullPetModel.h"
#include "SaveCodecV4.h"

namespace FullGame {

enum class SaveRepositoryResult : uint8_t {
  Ok = 0,
  NotReady,
  NoValidSave,
  EncodeFailed,
  WriteFailed,
  VerifyFailed,
};

class FullSaveRepository {
 public:
  bool begin();
  void end();

  SaveRepositoryResult load(GameState &game, uint32_t &sequence);
  SaveRepositoryResult save(const GameState &game,
                            uint32_t &sequence);
  bool hasValidSave();

  const char *lastError() const { return lastError_; }

 private:
  struct SlotRecord {
    bool valid = false;
    uint32_t sequence = 0;
    size_t length = 0;
    uint8_t bytes[MAX_SAVE_V4_BYTES] = {};
  };

  static bool sequenceIsNewer(uint32_t candidate,
                              uint32_t reference);
  bool readSlot(uint8_t slot, SlotRecord &record);
  int8_t newestSlot(SlotRecord records[2]);

  Preferences preferences_;
  bool ready_ = false;
  const char *lastError_ = nullptr;
};

}  // namespace FullGame
