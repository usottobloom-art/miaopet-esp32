#pragma once

#include <Arduino.h>

namespace GameBalance {

constexpr uint8_t HUNGER_MAX = 10;
constexpr uint32_t HUNGER_INTERVAL_MS = 30UL * 60UL * 1000UL;
constexpr uint8_t MEAT_HUNGER_RECOVERY = 2;
constexpr uint16_t MEAT_WEIGHT_GAIN = 1;

constexpr uint8_t STRENGTH_MAX = 4;
constexpr uint8_t EFFORT_MAX = 4;
constexpr uint8_t TRAINING_STRENGTH_GAIN = 1;
constexpr uint8_t TRAININGS_PER_EFFORT = 4;
constexpr uint8_t TRAINING_FATIGUE_GAIN = 20;

constexpr uint8_t FATIGUE_MAX = 100;
constexpr uint32_t REST_INTERVAL_MS = 60UL * 1000UL;
constexpr uint8_t REST_FATIGUE_RECOVERY = 2;

constexpr uint8_t POOP_MAX = 4;
constexpr uint32_t DAY_MS = 24UL * 60UL * 60UL * 1000UL;
constexpr uint32_t MAX_OFFLINE_SECONDS = 24UL * 60UL * 60UL;

constexpr uint8_t BATTLE_ROUNDS = 3;
constexpr uint8_t BATTLE_WINS_REQUIRED = 2;
constexpr uint8_t BATTLE_BASE_POWER = 10;
constexpr uint8_t BATTLE_STRENGTH_FACTOR = 2;
constexpr uint8_t BATTLE_LEVEL_FACTOR = 2;
constexpr uint8_t BATTLE_STAGE_FACTOR = 4;
constexpr uint8_t BATTLE_RANDOM_MAX = 5;
constexpr uint8_t BATTLE_FATIGUE_GAIN = 10;
constexpr uint8_t BATTLE_WIN_XP = 10;
constexpr uint8_t BATTLE_LOSS_XP = 3;
constexpr uint8_t LEVEL_MAX = 99;
constexpr uint16_t XP_PER_LEVEL_FACTOR = 20;

constexpr int16_t DEFAULT_TIMEZONE_MINUTES = 8 * 60;
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 10UL * 1000UL;
constexpr uint32_t NTP_SYNC_TIMEOUT_MS = 10UL * 1000UL;
constexpr uint32_t CONFIG_PORTAL_TIMEOUT_MS = 3UL * 60UL * 1000UL;

static_assert(HUNGER_INTERVAL_MS > 0, "Hunger interval must be positive");
static_assert(REST_INTERVAL_MS > 0, "Rest interval must be positive");
static_assert(TRAININGS_PER_EFFORT > 0,
              "Effort training divisor must be positive");
static_assert(BATTLE_WINS_REQUIRED <= BATTLE_ROUNDS,
              "Battle wins cannot exceed rounds");

}  // namespace GameBalance
