#include "FullTimeService.h"

#include <WiFi.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include <time.h>

#include "BuildTimeSeed.h"

namespace FullGame {
namespace {

constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 12000;
constexpr uint32_t NTP_SYNC_TIMEOUT_MS = 12000;
constexpr uint32_t CONFIG_PORTAL_TIMEOUT_MS = 120000;

bool isLeapYear(uint16_t year) {
  return (year % 4 == 0 && year % 100 != 0) ||
         year % 400 == 0;
}

uint8_t daysInMonth(uint16_t year, uint8_t month) {
  constexpr uint8_t DAYS[] = {
      31, 28, 31, 30, 31, 30,
      31, 31, 30, 31, 30, 31};
  if (month == 2 && isLeapYear(year)) {
    return 29;
  }
  return month >= 1 && month <= 12 ? DAYS[month - 1] : 0;
}

int64_t daysFromCivil(int32_t year, uint8_t month, uint8_t day) {
  year -= month <= 2;
  const int32_t era =
      (year >= 0 ? year : year - 399) / 400;
  const uint32_t yearOfEra =
      static_cast<uint32_t>(year - era * 400);
  const uint32_t dayOfYear =
      (153U * (month + (month > 2 ? -3 : 9)) + 2U) /
          5U +
      day - 1U;
  const uint32_t dayOfEra =
      yearOfEra * 365U + yearOfEra / 4U -
      yearOfEra / 100U + dayOfYear;
  return static_cast<int64_t>(era) * 146097LL +
         dayOfEra - 719468LL;
}

}  // namespace

FullTimeService *FullTimeService::instance_ = nullptr;
constexpr char FullTimeService::CONFIG_PORTAL_PASSWORD[];

void FullTimeService::begin(GameState *game) {
  game_ = game;
  instance_ = this;
  bootMillis_ = millis();
  wifiManager_.setDebugOutput(false);
  wifiManager_.setConfigPortalBlocking(false);
  wifiManager_.setConfigPortalTimeout(
      CONFIG_PORTAL_TIMEOUT_MS / 1000UL);

  const uint64_t chipId = ESP.getEfuseMac();
  snprintf(accessPointName_, sizeof(accessPointName_),
           "M-%04X",
           static_cast<unsigned int>(chipId & 0xFFFFU));

  bool buildTimeApplied = false;
#if defined(XIAOMIAO_BUILD_EPOCH_UTC) && \
    defined(XIAOMIAO_BUILD_TZ_MINUTES)
  constexpr int64_t BUILD_EPOCH_UTC =
      static_cast<int64_t>(XIAOMIAO_BUILD_EPOCH_UTC);
  constexpr int32_t BUILD_TZ_MINUTES =
      static_cast<int32_t>(XIAOMIAO_BUILD_TZ_MINUTES);
  if (game_ != nullptr &&
      shouldApplyBuildTimeSeed(
          game_->savedEpochUtc, BUILD_EPOCH_UTC)) {
    if (validBuildTimezoneMinutes(BUILD_TZ_MINUTES)) {
      game_->timezoneMinutes =
          static_cast<int16_t>(BUILD_TZ_MINUTES);
    }
    applyTrustedEpoch(
        static_cast<time_t>(BUILD_EPOCH_UTC),
        ClockQuality::Manual);
    buildTimeApplied = true;
    Serial.print("[TIME4] Mac build time applied epoch=");
    Serial.print(
        static_cast<unsigned long>(BUILD_EPOCH_UTC));
    Serial.print(" timezone=");
    Serial.println(game_->timezoneMinutes);
  }
#endif
  if (!buildTimeApplied && game_ != nullptr &&
      game_->savedEpochUtc >= MINIMUM_VALID_EPOCH) {
    struct timeval value = {};
    value.tv_sec =
        static_cast<time_t>(game_->savedEpochUtc);
    settimeofday(&value, nullptr);
    runtimeTrusted_ =
        game_->clockQuality == ClockQuality::Manual ||
        game_->clockQuality == ClockQuality::Ntp;
  }
  startStoredWifiConnection();
}

void FullTimeService::startStoredWifiConnection() {
  WiFi.mode(WIFI_STA);
  if (WiFi.SSID().isEmpty()) {
    stopWifi();
    return;
  }
  WiFi.begin();
  state_ = State::Connecting;
  stateStartedAt_ = millis();
  Serial.println("[TIME4] Connecting stored Wi-Fi");
}

void FullTimeService::loop() {
  switch (state_) {
    case State::Idle:
      return;
    case State::Connecting:
      if (WiFi.status() == WL_CONNECTED) {
        startNtp();
      } else if (millis() - stateStartedAt_ >=
                 WIFI_CONNECT_TIMEOUT_MS) {
        finishUserSyncResult(false);
        stopWifi();
      }
      return;
    case State::WaitingForNtp:
      if (ntpCallbackReceived_) {
        finishNtpSynchronization();
      } else if (millis() - stateStartedAt_ >=
                 NTP_SYNC_TIMEOUT_MS) {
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
                 CONFIG_PORTAL_TIMEOUT_MS) {
        wifiManager_.stopConfigPortal();
        finishUserSyncResult(false);
        stopWifi();
      }
      return;
  }
}

bool FullTimeService::requestProvisioning() {
  if (state_ != State::Idle) {
    return false;
  }
  WiFi.mode(WIFI_AP_STA);
  wifiManager_.startConfigPortal(
      accessPointName_, CONFIG_PORTAL_PASSWORD);
  userProvisioning_ = true;
  state_ = State::ConfigPortal;
  stateStartedAt_ = millis();
  return true;
}

void FullTimeService::startNtp() {
  ntpCallbackReceived_ = false;
  sntp_set_time_sync_notification_cb(onNtpSynchronized);
  configTime(0, 0, "pool.ntp.org", "time.cloudflare.com",
             "time.google.com");
  state_ = State::WaitingForNtp;
  stateStartedAt_ = millis();
}

void FullTimeService::onNtpSynchronized(struct timeval *) {
  if (instance_ != nullptr) {
    instance_->ntpCallbackReceived_ = true;
  }
}

void FullTimeService::finishNtpSynchronization() {
  const time_t now = time(nullptr);
  if (now < MINIMUM_VALID_EPOCH) {
    finishUserSyncResult(false);
    stopWifi();
    return;
  }
  applyTrustedEpoch(now, ClockQuality::Ntp);
  finishUserSyncResult(true);
  stopWifi();
}

void FullTimeService::applyTrustedEpoch(
    time_t epoch, ClockQuality quality) {
  if (game_ == nullptr) {
    return;
  }
  if (!offlineProgressConsumed_) {
    offlineProgressConsumed_ = true;
    offlineReport_ = applyTrustedTime(
        *game_, epoch, (millis() - bootMillis_) / 1000UL,
        quality);
  } else {
    game_->savedEpochUtc = epoch;
    game_->clockQuality = quality;
  }
  struct timeval value = {};
  value.tv_sec = epoch;
  settimeofday(&value, nullptr);
  runtimeTrusted_ = true;
  stateChanged_ = true;
}

bool FullTimeService::setManualLocalTime(
    uint16_t year, uint8_t month, uint8_t day,
    uint8_t hour, uint8_t minute) {
  if (game_ == nullptr || state_ != State::Idle ||
      year < 2024 || year > 2099 ||
      month < 1 || month > 12 ||
      day < 1 || day > daysInMonth(year, month) ||
      hour > 23 || minute > 59) {
    return false;
  }
  const int64_t localEpoch =
      daysFromCivil(year, month, day) * 86400LL +
      static_cast<int64_t>(hour) * 3600LL +
      static_cast<int64_t>(minute) * 60LL;
  const time_t epoch = static_cast<time_t>(
      localEpoch -
      static_cast<int64_t>(game_->timezoneMinutes) * 60LL);
  if (epoch < MINIMUM_VALID_EPOCH) {
    return false;
  }
  applyTrustedEpoch(epoch, ClockQuality::Manual);
  return true;
}

bool FullTimeService::getLocalTime(struct tm &local) const {
  if (game_ == nullptr || !runtimeTrusted_) {
    return false;
  }
  const time_t now = time(nullptr);
  if (now < MINIMUM_VALID_EPOCH) {
    return false;
  }
  const time_t adjusted =
      now + static_cast<time_t>(
                game_->timezoneMinutes) *
                60;
  gmtime_r(&adjusted, &local);
  return true;
}

bool FullTimeService::consumeStateChanged() {
  const bool result = stateChanged_;
  stateChanged_ = false;
  return result;
}

bool FullTimeService::consumeUserSyncResult(bool &succeeded) {
  if (!userSyncResultAvailable_) {
    return false;
  }
  succeeded = userSyncSucceeded_;
  userSyncResultAvailable_ = false;
  return true;
}

void FullTimeService::prepareForSave() {
  if (game_ == nullptr ||
      (!runtimeTrusted_ &&
       game_->clockQuality == ClockQuality::Unknown)) {
    return;
  }
  const time_t now = time(nullptr);
  if (now >= MINIMUM_VALID_EPOCH) {
    game_->savedEpochUtc = now;
  }
}

void FullTimeService::finishUserSyncResult(bool succeeded) {
  if (!userProvisioning_) {
    return;
  }
  userProvisioning_ = false;
  userSyncSucceeded_ = succeeded;
  userSyncResultAvailable_ = true;
}

void FullTimeService::stopWifi() {
  sntp_stop();
  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_OFF);
  state_ = State::Idle;
  stateStartedAt_ = 0;
}

}  // namespace FullGame
