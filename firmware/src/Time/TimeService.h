#pragma once

#include <Arduino.h>
#include <WiFiManager.h>

#include "../GameLogic/Digimon.h"

class TimeService {
 public:
  enum class State : uint8_t {
    Idle,
    Connecting,
    WaitingForNtp,
    ConfigPortal,
  };

  void begin(Digimon *digimon);
  void loop();
  bool requestProvisioning();
  bool setManualLocalTime(uint16_t year, uint8_t month, uint8_t day,
                          uint8_t hour, uint8_t minute);

  bool getLocalTime(struct tm &local) const;
  bool isTrusted() const;
  bool isStale() const;
  bool isBusy() const { return state_ != State::Idle; }
  bool consumeStateChanged();
  bool consumeUserSyncResult(bool &succeeded);
  void prepareForSave();
  State getState() const { return state_; }
  const char *getAccessPointName() const { return accessPointName_; }
  const char *getAccessPointPassword() const {
    return CONFIG_PORTAL_PASSWORD;
  }

 private:
  static constexpr char CONFIG_PORTAL_PASSWORD[] = "miao8888";
  static constexpr time_t MINIMUM_VALID_EPOCH = 1704067200;  // 2024-01-01

  static TimeService *instance_;
  static void onNtpSynchronized(struct timeval *timeValue);

  Digimon *digimon_ = nullptr;
  WiFiManager wifiManager_;
  State state_ = State::Idle;
  uint32_t stateStartedAt_ = 0;
  volatile bool ntpCallbackReceived_ = false;
  bool stateChanged_ = false;
  bool runtimeTrusted_ = false;
  bool persistedWasTrusted_ = false;
  bool offlineProgressConsumed_ = false;
  bool userProvisioning_ = false;
  bool userSyncResultAvailable_ = false;
  bool userSyncSucceeded_ = false;
  int64_t persistedEpochUtc_ = 0;
  uint32_t bootMillis_ = 0;
  char accessPointName_[24] = {};

  void startStoredWifiConnection();
  void startNtp();
  void finishNtpSynchronization();
  void stopWifi();
  void restoreSavedClock();
  void applyTrustedEpoch(time_t epoch, uint8_t quality);
  void advanceOfflineProgress(time_t trustedEpoch);
  void applyScheduleForEpoch(time_t utcEpoch);
  void finishUserSyncResult(bool succeeded);
};
