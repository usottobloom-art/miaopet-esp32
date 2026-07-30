#pragma once

#include <Arduino.h>

#include "GameBalance.h"

#define N_EVOLUTIONS 1
#define N_DIGIMON 3
#define DIGIMON_EMBERLING 0
#define DIGIMON_SPROUTLING 1
#define DIGIMON_SEEDLING 2

#define TYPE_VACCINE 0
#define TYPE_DATA 1
#define TYPE_VIRUS 2
#define TYPE_FREE 3

#define STAGE_BABY1 0
#define STAGE_BABY2 1
#define STAGE_ROOKIE 2
#define STAGE_ADULT 3
#define STAGE_PERFECT 4
#define STAGE_ULTIMATE 5
#define STAGE_SUPER_ULTIMATE 6

#define POOP_FREQUENCY_BABY1 60 * 3
#define POOP_FREQUENCY_BABY2 60 * 30
#define POOP_FREQUENCY_ROOKIE 60 * 60
#define POOP_FREQUENCY_ADULT 60 * 70
#define POOP_FREQUENCY_PERFECT 60 * 80
#define POOP_FREQUENCY_ULTIMATE 60 * 100

#define EVOLUTION_TIME_BABY1 60 * 10
#define EVOLUTION_TIME_BABY2 60 * 60 * 6
#define EVOLUTION_TIME_ROOKIE 60 * 60 * 24
#define EVOLUTION_TIME_ADULT 60 * 60 * 36
#define EVOLUTION_TIME_PERFECT 60 * 60 * 48

enum PetActivity : uint8_t {
  ACTIVITY_AWAKE = 0,
  ACTIVITY_MANUAL_REST = 1,
  ACTIVITY_AUTO_SLEEP = 2,
};

enum StoredTimeQuality : uint8_t {
  TIME_QUALITY_UNSET = 0,
  TIME_QUALITY_RESTORED_STALE = 1,
  TIME_QUALITY_MANUAL = 2,
  TIME_QUALITY_NTP = 3,
};

struct DigimonProperties {
  const char *digiName;
  uint8_t stage;
  uint16_t minWeight;
  uint8_t stomachCapacity;
  uint8_t maxDigimonPower;
  uint8_t sleepHour;
  uint8_t wakeUpHour;
  unsigned long poopTimeSec;
  unsigned long evolutionTimeSec;
  uint8_t type;
  uint8_t og_slot;
  uint16_t evolutionOptions;
};

struct NormalEvolutionData {
  uint16_t indexOfDigimonAfterEvolution;
  boolean careMistakes;
  uint8_t mustHaveCareMistakes;
  uint8_t optionalCareMistakes;
  boolean careBattles;
  uint8_t mustHaveBattles;
  uint8_t optionalBattles;
  boolean careOverFeed;
  uint8_t mustHaveOverfeed;
  uint8_t optionalOverfeed;
  boolean careEfford;
  uint8_t mustHaveEfford;
  uint8_t optionalEfford;
  boolean careBattledWith;
  uint16_t battledWithDigimonId;
};

const DigimonProperties DIGIMON_DATA[N_DIGIMON] PROGMEM = {
    {"Emberling", STAGE_ROOKIE, 20, 24, 20, 19, 8,
     POOP_FREQUENCY_ROOKIE, EVOLUTION_TIME_ROOKIE, TYPE_DATA, 0x03, 0},
    {"Sproutling", STAGE_BABY2, 10, 16, 0, 19, 8,
     POOP_FREQUENCY_BABY2, EVOLUTION_TIME_BABY2, TYPE_DATA, 0x03, 1},
    {"Seedling", STAGE_BABY1, 5, 4, 0, 19, 8,
     POOP_FREQUENCY_BABY1, EVOLUTION_TIME_BABY1, TYPE_DATA, 0x03, 1},
};

const NormalEvolutionData
    NORMALEVOLUTIONDATA[N_DIGIMON][N_EVOLUTIONS] PROGMEM = {
        {{0, false, 0, 0, false, 0, 0, false, 0, 0, false, 0, 0,
          false, 0}},
        {{DIGIMON_EMBERLING, true, 0, 2, false, 0, 0, false, 0, 0,
          false, 0, 0, false, 0}},
        {{DIGIMON_SPROUTLING, false, 0, 0, false, 0, 0, false, 0, 0,
          false, 0, 0, false, 0}},
};

class Digimon {
 private:
  uint16_t digimonIndex = DIGIMON_SEEDLING;
  const DigimonProperties *properties = &DIGIMON_DATA[DIGIMON_SEEDLING];
  bool evolutionEventPending = false;

  uint8_t state = 0;
  uint16_t age = 0;
  uint16_t weight = 0;
  uint16_t feedCounter = 0;
  uint16_t careMistakes = 0;
  uint16_t trainingCounter = 0;
  uint8_t numberOfPoops = 0;
  uint8_t hunger = GameBalance::HUNGER_MAX;
  uint8_t strength = 0;
  uint8_t effort = 0;
  uint8_t digimonPower = 0;

  uint32_t poopTimer = 0;
  uint32_t ageTimer = 0;
  uint32_t evolutionTimer = 0;
  uint32_t hungerElapsedMs = 0;
  uint8_t fatigue = 0;
  uint8_t activityState = ACTIVITY_AWAKE;
  uint32_t restElapsedMs = 0;
  bool autoSleepEnabled = true;
  bool sleepOverride = false;

  uint16_t singleBattles = 0;
  uint16_t singleWins = 0;
  uint32_t experience = 0;
  uint8_t level = 1;

  int64_t savedEpochUtc = 0;
  int16_t timezoneMinutes = GameBalance::DEFAULT_TIMEZONE_MINUTES;
  uint8_t timeQuality = TIME_QUALITY_UNSET;

  void advanceAge(uint32_t deltaMs);
  void advanceNeeds(uint32_t deltaMs);
  void advanceRest(uint32_t deltaMs);
  void advanceEvolution(uint32_t deltaMs);
  bool evolutionRequirementsMet(const NormalEvolutionData &evolution) const;
  void evolveTo(uint16_t newIndex);

 public:
  explicit Digimon(uint16_t index);

  void loop(uint32_t deltaMs);
  void advanceTime(uint32_t deltaMs);
  bool consumeEvolutionEvent();

  bool feedMeat();
  bool feedPill();
  bool train();
  void startManualRest();
  void startAutoSleep();
  void wakeUp(bool suppressAutoSleep);
  void addBattleResult(bool won, uint8_t xpReward);

  void setProperties(const DigimonProperties *newProperties) {
    properties = newProperties;
  }
  void setDigimonIndex(uint16_t value);
  void setState(uint8_t value) { state = value; }
  void setAge(uint16_t value) { age = value; }
  void setWeight(uint16_t value) { weight = value; }
  void setFeedCounter(uint16_t value) { feedCounter = value; }
  void setCareMistakes(uint16_t value) { careMistakes = value; }
  void setTrainingCounter(uint16_t value) { trainingCounter = value; }
  void setPoopTimer(uint32_t value) { poopTimer = value; }
  void setAgeTimer(uint32_t value) { ageTimer = value; }
  void setEvolutionTimer(uint32_t value) { evolutionTimer = value; }
  void setNumberOfPoops(uint8_t value) { numberOfPoops = value; }
  void setHunger(uint8_t value) { hunger = value; }
  void setStrength(uint8_t value) {
    strength = min<uint8_t>(value, GameBalance::STRENGTH_MAX);
  }
  void setEffort(uint8_t value) {
    effort = min<uint8_t>(value, GameBalance::EFFORT_MAX);
  }
  void setDigimonPower(uint8_t value) {
    digimonPower =
        min<uint8_t>(value, properties->maxDigimonPower);
  }
  void setHungerElapsedMs(uint32_t value) { hungerElapsedMs = value; }
  void setFatigue(uint8_t value) {
    fatigue = min<uint8_t>(value, GameBalance::FATIGUE_MAX);
  }
  void setActivityState(uint8_t value) { activityState = value; }
  void setRestElapsedMs(uint32_t value) { restElapsedMs = value; }
  void setAutoSleepEnabled(bool value) { autoSleepEnabled = value; }
  void setSleepOverride(bool value) { sleepOverride = value; }
  void setSingleBattles(uint16_t value) { singleBattles = value; }
  void setSingleWins(uint16_t value) { singleWins = value; }
  void setExperience(uint32_t value) { experience = value; }
  void setLevel(uint8_t value) { level = value; }
  void setSavedEpochUtc(int64_t value) { savedEpochUtc = value; }
  void setTimezoneMinutes(int16_t value) { timezoneMinutes = value; }
  void setTimeQuality(uint8_t value) { timeQuality = value; }

  uint16_t getDigimonIndex() const { return digimonIndex; }
  const DigimonProperties *getProperties() const { return properties; }
  uint8_t getState() const { return state; }
  uint16_t getAge() const { return age; }
  uint16_t getWeight() const { return weight; }
  uint16_t getFeedCounter() const { return feedCounter; }
  uint16_t getCareMistakes() const { return careMistakes; }
  uint16_t getTrainingCounter() const { return trainingCounter; }
  uint32_t getPoopTimer() const { return poopTimer; }
  uint32_t getAgeTimer() const { return ageTimer; }
  uint32_t getEvolutionTimer() const { return evolutionTimer; }
  uint8_t getNumberOfPoops() const { return numberOfPoops; }
  uint8_t getHunger() const { return hunger; }
  uint8_t getStrength() const { return strength; }
  uint8_t getEffort() const { return effort; }
  uint8_t getDigimonPower() const { return digimonPower; }
  uint32_t getHungerElapsedMs() const { return hungerElapsedMs; }
  uint8_t getFatigue() const { return fatigue; }
  uint8_t getActivityState() const { return activityState; }
  uint32_t getRestElapsedMs() const { return restElapsedMs; }
  bool getAutoSleepEnabled() const { return autoSleepEnabled; }
  bool getSleepOverride() const { return sleepOverride; }
  uint16_t getSingleBattles() const { return singleBattles; }
  uint16_t getSingleWins() const { return singleWins; }
  uint32_t getExperience() const { return experience; }
  uint8_t getLevel() const { return level; }
  int64_t getSavedEpochUtc() const { return savedEpochUtc; }
  int16_t getTimezoneMinutes() const { return timezoneMinutes; }
  uint8_t getTimeQuality() const { return timeQuality; }

  bool isAwake() const { return activityState == ACTIVITY_AWAKE; }
  bool isBaby() const { return properties->stage < STAGE_ROOKIE; }

  void reduceHunger(uint8_t amount);
  void addWeight(uint16_t amount);
  void loseWeight(uint16_t amount);
  void addStrength(uint8_t amount);
  void loseStrength(uint8_t amount);
  void addDigimonPower(uint8_t amount);
  void setNumberOfPoopsSafe(uint8_t value);
};
