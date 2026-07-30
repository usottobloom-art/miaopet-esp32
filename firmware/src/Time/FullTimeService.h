#pragma once

#include <Arduino.h>
#include <WiFiManager.h>

#include "../core/FullPetModel.h"
#include "../features/TimeProgress.h"

namespace FullGame {

class FullTimeService {
 public:
  enum class State : uint8_t {
    Idle,
    Connecting,
    WaitingForNtp,
    ConfigPortal,
  };

  void begin(GameState *game);
  void loop();
  bool requestProvisioning();
  bool setManualLocalTime(uint16_t year, uint8_t month,
                          uint8_t day, uint8_t hour,
                          uint8_t minute);
  bool getLocalTime(struct tm &local) const;
  bool isTrusted() const { return runtimeTrusted_; }
  bool isBusy() const { return state_ != State::Idle; }
  bool consumeStateChanged();
  bool consumeUserSyncResult(bool &succeeded);
  void prepareForSave();
  const OfflineProgressReport &offlineReport() const {
    return offlineReport_;
  }
  const char *accessPointName() const { return accessPointName_; }
  const char *accessPointPassword() const {
    return CONFIG_PORTAL_PASSWORD;
  }

 private:
  static constexpr char CONFIG_PORTAL_PASSWORD[] = "miao8888";
  static constexpr time_t MINIMUM_VALID_EPOCH = 1704067200;
  static FullTimeService *instance_;
  static void onNtpSynchronized(struct timeval *);

  GameState *game_ = nullptr;
  WiFiManager wifiManager_;
  State state_ = State::Idle;
  uint32_t stateStartedAt_ = 0;
  uint32_t bootMillis_ = 0;
  volatile bool ntpCallbackReceived_ = false;
  bool runtimeTrusted_ = false;
  bool offlineProgressConsumed_ = false;
  bool stateChanged_ = false;
  bool userProvisioning_ = false;
  bool userSyncResultAvailable_ = false;
  bool userSyncSucceeded_ = false;
  char accessPointName_[24] = {};
  OfflineProgressReport offlineReport_ = {};

  void startStoredWifiConnection();
  void startNtp();
  void finishNtpSynchronization();
  void applyTrustedEpoch(time_t epoch, ClockQuality quality);
  void finishUserSyncResult(bool succeeded);
  void stopWifi();
};

}  // namespace FullGame
