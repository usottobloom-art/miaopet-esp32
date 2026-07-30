#include "TimeService.h"

#include <WiFi.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include <time.h>

#include "../GameLogic/GameBalance.h"

namespace {

bool isLeapYear(uint16_t year) {
  return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

uint8_t daysInMonth(uint16_t year, uint8_t month) {
  constexpr uint8_t DAYS[] = {
      31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month == 2 && isLeapYear(year)) {
    return 29;
  }
  return month >= 1 && month <= 12 ? DAYS[month - 1] : 0;
}

int64_t daysFromCivil(int32_t year, uint8_t month, uint8_t day) {
  year -= month <= 2;
  const int32_t era = (year >= 0 ? year : year - 399) / 400;
  const uint32_t yearOfEra =
      static_cast<uint32_t>(year - era * 400);
  const uint32_t dayOfYear =
      (153U * (month + (month > 2 ? -3 : 9)) + 2U) / 5U +
      day - 1U;
  const uint32_t dayOfEra =
      yearOfEra * 365U + yearOfEra / 4U - yearOfEra / 100U +
      dayOfYear;
  return static_cast<int64_t>(era) * 146097LL + dayOfEra - 719468LL;
}

}  // namespace

TimeService *TimeService::instance_ = nullptr;
constexpr char TimeService::CONFIG_PORTAL_PASSWORD[];

void TimeService::begin(Digimon *digimon) {
  digimon_ = digimon;
  instance_ = this;
  bootMillis_ = millis();
  persistedEpochUtc_ =
      digimon_ == nullptr ? 0 : digimon_->getSavedEpochUtc();
  persistedWasTrusted_ =
      digimon_ != nullptr &&
      (digimon_->getTimeQuality() == TIME_QUALITY_NTP ||
       digimon_->getTimeQuality() == TIME_QUALITY_MANUAL);
  wifiManager_.setDebugOutput(false);
  wifiManager_.setConfigPortalBlocking(false);
  wifiManager_.setConfigPortalTimeout(
      GameBalance::CONFIG_PORTAL_TIMEOUT_MS / 1000UL);

  const uint64_t chipId = ESP.getEfuseMac();
  snprintf(accessPointName_, sizeof(accessPointName_),
           "M-%04X",
           static_cast<unsigned int>(chipId & 0xFFFFU));

  restoreSavedClock();
  startStoredWifiConnection();
}

void TimeService::restoreSavedClock() {
  if (digimon_ == nullptr ||
      digimon_->getSavedEpochUtc() < MINIMUM_VALID_EPOCH) {
    return;
  }

  struct timeval value = {};
  value.tv_sec = static_cast<time_t>(digimon_->getSavedEpochUtc());
  settimeofday(&value, nullptr);
}

void TimeService::startStoredWifiConnection() {
  WiFi.mode(WIFI_STA);
  if (WiFi.SSID().isEmpty()) {
    stopWifi();
    return;
  }

  WiFi.begin();
  state_ = State::Connecting;
  stateStartedAt_ = millis();
  Serial.println("[TIME] Connecting with stored Wi-Fi credentials");
}

void TimeService::loop() {
  switch (state_) {
    case State::Idle:
      return;
    case State::Connecting:
      if (WiFi.status() == WL_CONNECTED) {
        startNtp();
      } else if (millis() - stateStartedAt_ >=
                 GameBalance::WIFI_CONNECT_TIMEOUT_MS) {
        Serial.println("[TIME][WARN] Wi-Fi connection timed out");
        finishUserSyncResult(false);
        stopWifi();
      }
      return;
    case State::WaitingForNtp:
      if (ntpCallbackReceived_) {
        finishNtpSynchronization();
      } else if (millis() - stateStartedAt_ >=
                 GameBalance::NTP_SYNC_TIMEOUT_MS) {
        Serial.println("[TIME][WARN] NTP synchronization timed out");
        finishUserSyncResult(false);
        stopWifi();
      }
      return;
    case State::ConfigPortal:
      wifiManager_.process();
      if (WiFi.status() == WL_CONNECTED) {
        wifiManager_.stopConfigPortal();
        startNtp();
      } else if (millis() - stateStartedAt_ >=
                 GameBalance::CONFIG_PORTAL_TIMEOUT_MS) {
        Serial.println("[TIME][WARN] Configuration portal timed out");
        wifiManager_.stopConfigPortal();
        finishUserSyncResult(false);
        stopWifi();
      }
      return;
  }
}

bool TimeService::requestProvisioning() {
  if (state_ != State::Idle) {
    return false;
  }

  WiFi.mode(WIFI_AP_STA);
  // In WiFiManager's non-blocking mode startConfigPortal() returns the
  // connection result (false until a station connects), not whether the
  // portal was created. The AP and web portal are already active here.
  wifiManager_.startConfigPortal(accessPointName_, CONFIG_PORTAL_PASSWORD);
  userProvisioning_ = true;
  state_ = State::ConfigPortal;
  stateStartedAt_ = millis();
  Serial.print("[TIME] Configuration portal started: ");
  Serial.println(accessPointName_);
  return true;
}

void TimeService::startNtp() {
  ntpCallbackReceived_ = false;
  sntp_set_time_sync_notification_cb(onNtpSynchronized);
  configTime(0, 0, "pool.ntp.org", "time.cloudflare.com",
             "time.google.com");
  state_ = State::WaitingForNtp;
  stateStartedAt_ = millis();
  Serial.println("[TIME] Waiting for NTP");
}

void TimeService::onNtpSynchronized(struct timeval *) {
  if (instance_ != nullptr) {
    instance_->ntpCallbackReceived_ = true;
  }
}

void TimeService::finishNtpSynchronization() {
  const time_t now = time(nullptr);
  if (now < MINIMUM_VALID_EPOCH) {
    Serial.println("[TIME][ERROR] NTP returned an invalid epoch");
    finishUserSyncResult(false);
    stopWifi();
    return;
  }

  applyTrustedEpoch(now, TIME_QUALITY_NTP);
  Serial.println("[TIME] NTP synchronized");
  finishUserSyncResult(true);
  stopWifi();
}

void TimeService::applyTrustedEpoch(time_t epoch, uint8_t quality) {
  if (digimon_ == nullptr) {
    return;
  }

  if (!offlineProgressConsumed_) {
    offlineProgressConsumed_ = true;
    advanceOfflineProgress(epoch);
  }

  struct timeval value = {};
  value.tv_sec = epoch;
  settimeofday(&value, nullptr);
  digimon_->setSavedEpochUtc(epoch);
  digimon_->setTimeQuality(quality);
  runtimeTrusted_ = true;
  stateChanged_ = true;
}

void TimeService::advanceOfflineProgress(time_t trustedEpoch) {
  if (digimon_ == nullptr || !persistedWasTrusted_ ||
      persistedEpochUtc_ < MINIMUM_VALID_EPOCH ||
      trustedEpoch <= persistedEpochUtc_) {
    return;
  }

  const uint32_t poweredSeconds = (millis() - bootMillis_) / 1000UL;
  const int64_t rawElapsed = trustedEpoch - persistedEpochUtc_;
  if (rawElapsed <= poweredSeconds) {
    return;
  }

  const uint64_t offlineSeconds =
      static_cast<uint64_t>(rawElapsed - poweredSeconds);
  const uint32_t capped =
      offlineSeconds > GameBalance::MAX_OFFLINE_SECONDS
          ? GameBalance::MAX_OFFLINE_SECONDS
          : static_cast<uint32_t>(offlineSeconds);
  time_t cursor = trustedEpoch - poweredSeconds - capped;
  uint32_t remaining = capped;

  // One-minute chunks are small enough to cross the 19:00/08:00 schedule
  // and the current minute-aligned evolution thresholds accurately, while
  // bounding the loop to 1440 iterations for the 24-hour offline cap.
  while (remaining > 0) {
    applyScheduleForEpoch(cursor);
    const time_t localCursor =
        cursor +
        static_cast<time_t>(digimon_->getTimezoneMinutes()) * 60;
    const uint8_t second =
        static_cast<uint8_t>((localCursor % 60 + 60) % 60);
    const uint32_t toMinuteBoundary = second == 0 ? 60 : 60 - second;
    const uint32_t step =
        min<uint32_t>(remaining, toMinuteBoundary);
    digimon_->advanceTime(step * 1000UL);
    cursor += step;
    remaining -= step;
  }

  Serial.print("[TIME] Schedule-aware offline progress, seconds=");
  Serial.println(capped);
}

void TimeService::applyScheduleForEpoch(time_t utcEpoch) {
  if (digimon_ == nullptr || !digimon_->getAutoSleepEnabled()) {
    return;
  }
  const time_t localEpoch =
      utcEpoch +
      static_cast<time_t>(digimon_->getTimezoneMinutes()) * 60;
  struct tm local = {};
  gmtime_r(&localEpoch, &local);
  const bool scheduledSleep =
      local.tm_hour >= digimon_->getProperties()->sleepHour ||
      local.tm_hour < digimon_->getProperties()->wakeUpHour;

  if (scheduledSleep) {
    if (digimon_->isAwake() && !digimon_->getSleepOverride()) {
      digimon_->startAutoSleep();
    }
  } else {
    if (digimon_->getActivityState() == ACTIVITY_AUTO_SLEEP) {
      digimon_->wakeUp(false);
    }
    if (digimon_->getSleepOverride()) {
      digimon_->setSleepOverride(false);
    }
  }
}

bool TimeService::setManualLocalTime(uint16_t year, uint8_t month,
                                     uint8_t day, uint8_t hour,
                                     uint8_t minute) {
  if (digimon_ == nullptr || state_ != State::Idle ||
      year < 2024 || year > 2099 ||
      month < 1 || month > 12 || day < 1 || day > 31 ||
      day > daysInMonth(year, month) || hour > 23 || minute > 59) {
    return false;
  }

  const int64_t localEpoch =
      daysFromCivil(year, month, day) * 86400LL +
      static_cast<int64_t>(hour) * 3600LL +
      static_cast<int64_t>(minute) * 60LL;
  const time_t interpretedAsUtc = static_cast<time_t>(localEpoch);
  if (interpretedAsUtc < MINIMUM_VALID_EPOCH) {
    return false;
  }
  const time_t epoch =
      interpretedAsUtc -
      static_cast<time_t>(digimon_->getTimezoneMinutes()) * 60;
  applyTrustedEpoch(epoch, TIME_QUALITY_MANUAL);
  return true;
}

bool TimeService::getLocalTime(struct tm &local) const {
  const time_t now = time(nullptr);
  if (now < MINIMUM_VALID_EPOCH || digimon_ == nullptr ||
      !runtimeTrusted_) {
    return false;
  }
  const time_t adjusted =
      now + static_cast<time_t>(digimon_->getTimezoneMinutes()) * 60;
  gmtime_r(&adjusted, &local);
  return true;
}

bool TimeService::isTrusted() const {
  return runtimeTrusted_;
}

bool TimeService::isStale() const {
  return digimon_ != nullptr && !runtimeTrusted_ &&
         digimon_->getSavedEpochUtc() >= MINIMUM_VALID_EPOCH;
}

bool TimeService::consumeStateChanged() {
  const bool changed = stateChanged_;
  stateChanged_ = false;
  return changed;
}

bool TimeService::consumeUserSyncResult(bool &succeeded) {
  if (!userSyncResultAvailable_) {
    return false;
  }
  succeeded = userSyncSucceeded_;
  userSyncResultAvailable_ = false;
  return true;
}

void TimeService::prepareForSave() {
  if (digimon_ == nullptr ||
      (!runtimeTrusted_ && !persistedWasTrusted_)) {
    return;
  }
  const time_t now = time(nullptr);
  if (now >= MINIMUM_VALID_EPOCH) {
    digimon_->setSavedEpochUtc(now);
  }
}

void TimeService::finishUserSyncResult(bool succeeded) {
  if (!userProvisioning_) {
    return;
  }
  userProvisioning_ = false;
  userSyncSucceeded_ = succeeded;
  userSyncResultAvailable_ = true;
}

void TimeService::stopWifi() {
  sntp_stop();
  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_OFF);
  state_ = State::Idle;
  stateStartedAt_ = 0;
}
