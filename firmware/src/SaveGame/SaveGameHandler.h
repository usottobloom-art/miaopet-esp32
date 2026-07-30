#pragma once

#include <Arduino.h>
#include <EEPROM.h>
#include <Preferences.h>

#include "../GameLogic/Digimon.h"

class SaveGameHandler {
 public:
  SaveGameHandler() = default;

  void init();
  bool hasSave();
  bool loadDigimon(Digimon *digimon);
  bool saveDigimon(Digimon *digimon);
  const char *getLastError() const { return lastError_; }

 private:
  static constexpr size_t EEPROM_SIZE = 256;

  Preferences preferences_;
  bool preferencesReady_ = false;
  bool eepromReady_ = false;
  const char *lastError_ = nullptr;
};
