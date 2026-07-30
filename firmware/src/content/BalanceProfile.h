#pragma once

#include <cstdint>

namespace FullGame {
namespace Balance {

constexpr uint8_t STAT_MAX = 100;
constexpr uint8_t POOP_MAX = 3;
constexpr uint8_t SLOT_COUNT = 5;
constexpr uint16_t DEX_BIT_COUNT = 192;
constexpr uint8_t DEX_BYTE_COUNT = DEX_BIT_COUNT / 8;

constexpr uint8_t INITIAL_SATIETY = 60;
constexpr uint8_t INITIAL_POWER = 0;
constexpr uint8_t INITIAL_MOOD = 65;
constexpr uint8_t INITIAL_ENERGY = 80;
constexpr uint8_t INITIAL_CLEANLINESS = 100;

constexpr uint16_t AWAKE_SATIETY_INTERVAL_MIN = 10;
constexpr uint8_t AWAKE_SATIETY_LOSS = 2;
constexpr uint16_t SLEEP_SATIETY_INTERVAL_MIN = 30;
constexpr uint8_t SLEEP_SATIETY_LOSS = 1;

constexpr uint16_t AWAKE_ENERGY_INTERVAL_MIN = 5;
constexpr uint8_t AWAKE_ENERGY_GAIN = 2;
constexpr uint16_t SLEEP_ENERGY_INTERVAL_MIN = 5;
constexpr uint8_t SLEEP_ENERGY_GAIN = 5;
constexpr uint16_t STARVING_ENERGY_INTERVAL_MIN = 10;
constexpr uint8_t STARVING_ENERGY_LOSS = 2;

constexpr uint16_t STARVING_MOOD_INTERVAL_MIN = 20;
constexpr uint8_t STARVING_MOOD_LOSS = 3;
constexpr uint16_t DIRTY_MOOD_INTERVAL_MIN = 20;
constexpr uint8_t DIRTY_MOOD_LOSS = 2;
constexpr uint16_t INJURED_MOOD_INTERVAL_MIN = 30;
constexpr uint8_t INJURED_MOOD_LOSS = 1;

constexpr uint16_t DIRTY_TICK_INTERVAL_MIN = 10;
constexpr uint8_t POOP_CLEANLINESS_IMPACT = 12;

constexpr uint8_t MEAL_SATIETY_GAIN = 25;
constexpr uint8_t MEAL_MOOD_GAIN = 2;
constexpr uint8_t MEAL_POOP_CHANCE_PERCENT = 15;
constexpr uint8_t SNACK_SATIETY_GAIN = 8;
constexpr uint8_t SNACK_MOOD_GAIN = 6;

constexpr uint8_t TRAINING_ENERGY_COST = 12;
constexpr uint8_t TRAINING_SATIETY_COST = 4;
constexpr uint8_t TRAINING_MIN_SATIETY = 6;
constexpr uint8_t TRAINING_POWER_GAIN = 4;
constexpr uint8_t TRAINING_MOOD_GAIN = 2;

constexpr uint8_t BATTLE_ENERGY_COST = 12;
constexpr uint8_t BATTLE_SATIETY_COST = 5;
constexpr uint8_t BATTLE_MIN_SATIETY = 8;
constexpr uint8_t BATTLE_WIN_XP = 18;
constexpr uint8_t BATTLE_LOSS_XP = 6;
constexpr uint8_t BATTLE_WIN_MOOD = 4;
constexpr uint8_t BATTLE_LOSS_MOOD = 6;
constexpr uint8_t BATTLE_LOSS_INJURY_CHANCE_PERCENT = 25;

constexpr uint16_t MAX_OFFLINE_CARE_MINUTES = 120;
constexpr uint16_t MAX_OFFLINE_GROWTH_MINUTES = 24 * 60;
constexpr uint16_t NEGLECT_FIRST_MISTAKE_MIN = 30;
constexpr uint16_t NEGLECT_REPEAT_MISTAKE_MIN = 60;

constexpr uint16_t POOP_BASE_MINUTES[7] = {
    30, 45, 60, 70, 80, 100, 100};
constexpr uint16_t STAGE_XP_FLOOR[7] = {
    0, 36, 84, 168, 360, 660, 1200};

static_assert(DEX_BYTE_COUNT * 8 >= DEX_BIT_COUNT,
              "Dex bitset must cover all reserved IDs");
static_assert(TRAINING_MIN_SATIETY >= TRAINING_SATIETY_COST,
              "Training must not underflow satiety");
static_assert(BATTLE_MIN_SATIETY >= BATTLE_SATIETY_COST,
              "Battle must not underflow satiety");

}  // namespace Balance
}  // namespace FullGame
