#include "SaveGameHandler.h"

#include <cstring>

#include "../GameLogic/GameBalance.h"

namespace {

constexpr char NVS_NAMESPACE[] = "dvpet";
constexpr char V2_SLOT_KEYS[2][3] = {"s0", "s1"};
constexpr char V3_SLOT_KEYS[2][4] = {"v30", "v31"};
constexpr uint32_t SAVE_MAGIC_V3 = 0x44565033UL;  // "DVP3"
constexpr uint16_t SAVE_VERSION_V3 = 3;
constexpr uint32_t SAVE_MAGIC_V2 = 0x44565032UL;  // "DVP2"
constexpr uint16_t SAVE_VERSION_V2 = 2;
constexpr uint32_t SAVE_MAGIC_V1 = 0x44565031UL;  // "DVP1"

constexpr int V1_ADDRESS_DIGIMON_INDEX = 0;
constexpr int V1_ADDRESS_STATE = 2;
constexpr int V1_ADDRESS_AGE = 3;
constexpr int V1_ADDRESS_WEIGHT = 5;
constexpr int V1_ADDRESS_FEED_COUNTER = 7;
constexpr int V1_ADDRESS_CARE_MISTAKES = 9;
constexpr int V1_ADDRESS_TRAINING_COUNTER = 11;
constexpr int V1_ADDRESS_NUMBER_OF_POOPS = 13;
constexpr int V1_ADDRESS_HUNGER = 14;
constexpr int V1_ADDRESS_STRENGTH = 15;
constexpr int V1_ADDRESS_EFFORT = 16;
constexpr int V1_ADDRESS_POOP_TIMER = 17;
constexpr int V1_ADDRESS_AGE_TIMER = 21;
constexpr int V1_ADDRESS_EVOLUTION_TIMER = 25;
constexpr int V1_ADDRESS_DIGIMON_POWER = 29;
constexpr int V1_ADDRESS_SAVE_MAGIC = 64;

constexpr uint32_t MAX_AGE_TIMER_MS = GameBalance::DAY_MS;
constexpr uint32_t MAX_POOP_TIMER_MS = GameBalance::DAY_MS;
constexpr uint32_t MAX_EVOLUTION_TIMER_MS =
    7UL * 24UL * 60UL * 60UL * 1000UL;
constexpr int64_t MIN_VALID_EPOCH = 1704067200LL;   // 2024-01-01
constexpr int64_t MAX_VALID_EPOCH = 4133980800LL;   // 2101-01-01

struct __attribute__((packed)) SavePayloadV2 {
  uint16_t digimonIndex;
  uint8_t state;
  uint16_t age;
  uint16_t weight;
  uint16_t feedCounter;
  uint16_t careMistakes;
  uint16_t trainingCounter;
  uint8_t numberOfPoops;
  uint8_t hunger;
  uint8_t strength;
  uint8_t effort;
  uint8_t digimonPower;
  uint32_t poopTimer;
  uint32_t ageTimer;
  uint32_t evolutionTimer;
};

struct __attribute__((packed)) SaveRecordV2 {
  uint32_t magic;
  uint16_t version;
  uint16_t payloadSize;
  uint32_t sequence;
  uint32_t crc32;
  SavePayloadV2 payload;
};

struct __attribute__((packed)) SavePayloadV3 {
  SavePayloadV2 legacy;
  uint32_t hungerElapsedMs;
  uint8_t fatigue;
  uint8_t activityState;
  uint32_t restElapsedMs;
  uint8_t autoSleepEnabled;
  uint8_t sleepOverride;
  uint16_t singleBattles;
  uint16_t singleWins;
  uint32_t experience;
  uint8_t level;
  int64_t savedEpochUtc;
  int16_t timezoneMinutes;
  uint8_t timeQuality;
};

struct __attribute__((packed)) SaveRecordV3 {
  uint32_t magic;
  uint16_t version;
  uint16_t payloadSize;
  uint32_t sequence;
  uint32_t crc32;
  SavePayloadV3 payload;
};

static_assert(sizeof(SavePayloadV2) == 30, "Unexpected V2 payload");
static_assert(sizeof(SaveRecordV2) == 46, "Unexpected V2 record");
static_assert(sizeof(SavePayloadV3) == 62, "Unexpected V3 payload");
static_assert(sizeof(SaveRecordV3) == 78, "Unexpected V3 record");

uint32_t calculateCrc32(const uint8_t *data, size_t length) {
  uint32_t crc = 0xFFFFFFFFUL;
  for (size_t index = 0; index < length; ++index) {
    crc ^= data[index];
    for (uint8_t bit = 0; bit < 8; ++bit) {
      const uint32_t mask = -(crc & 1UL);
      crc = (crc >> 1) ^ (0xEDB88320UL & mask);
    }
  }
  return ~crc;
}

template <typename Record>
uint32_t calculateRecordCrc(const Record &record) {
  Record copy = record;
  copy.crc32 = 0;
  return calculateCrc32(reinterpret_cast<const uint8_t *>(&copy),
                        sizeof(copy));
}

bool isLegacyPayloadInRange(const SavePayloadV2 &payload) {
  return payload.digimonIndex < N_DIGIMON &&
         payload.state <= 7 &&
         payload.hunger <= GameBalance::HUNGER_MAX &&
         payload.poopTimer < MAX_POOP_TIMER_MS &&
         payload.ageTimer < MAX_AGE_TIMER_MS &&
         payload.evolutionTimer < MAX_EVOLUTION_TIMER_MS;
}

bool isPayloadV3InRange(const SavePayloadV3 &payload) {
  const bool epochValid =
      payload.savedEpochUtc == 0 ||
      (payload.savedEpochUtc >= MIN_VALID_EPOCH &&
       payload.savedEpochUtc < MAX_VALID_EPOCH);
  return isLegacyPayloadInRange(payload.legacy) &&
         payload.legacy.numberOfPoops <= GameBalance::POOP_MAX &&
         payload.hungerElapsedMs < GameBalance::HUNGER_INTERVAL_MS &&
         payload.fatigue <= GameBalance::FATIGUE_MAX &&
         payload.activityState <= ACTIVITY_AUTO_SLEEP &&
         payload.restElapsedMs < GameBalance::REST_INTERVAL_MS &&
         payload.autoSleepEnabled <= 1 &&
         payload.sleepOverride <= 1 &&
         payload.singleWins <= payload.singleBattles &&
         payload.level >= 1 && payload.level <= GameBalance::LEVEL_MAX &&
         payload.timezoneMinutes >= -12 * 60 &&
         payload.timezoneMinutes <= 14 * 60 &&
         payload.timeQuality <= TIME_QUALITY_NTP &&
         epochValid;
}

bool isRecordValid(const SaveRecordV2 &record) {
  return record.magic == SAVE_MAGIC_V2 &&
         record.version == SAVE_VERSION_V2 &&
         record.payloadSize == sizeof(SavePayloadV2) &&
         isLegacyPayloadInRange(record.payload) &&
         record.crc32 == calculateRecordCrc(record);
}

bool isRecordValid(const SaveRecordV3 &record) {
  return record.magic == SAVE_MAGIC_V3 &&
         record.version == SAVE_VERSION_V3 &&
         record.payloadSize == sizeof(SavePayloadV3) &&
         isPayloadV3InRange(record.payload) &&
         record.crc32 == calculateRecordCrc(record);
}

template <typename Record>
bool readTypedSlot(Preferences &preferences, const char *key,
                   Record &record) {
  if (!preferences.isKey(key) ||
      preferences.getBytesLength(key) != sizeof(record)) {
    return false;
  }
  record = {};
  return preferences.getBytes(key, &record, sizeof(record)) ==
             sizeof(record) &&
         isRecordValid(record);
}

bool sequenceIsNewer(uint32_t candidate, uint32_t reference) {
  return static_cast<int32_t>(candidate - reference) > 0;
}

int8_t newestV2Slot(Preferences &preferences, SaveRecordV2 &record) {
  SaveRecordV2 records[2] = {};
  const bool valid0 =
      readTypedSlot(preferences, V2_SLOT_KEYS[0], records[0]);
  const bool valid1 =
      readTypedSlot(preferences, V2_SLOT_KEYS[1], records[1]);
  if (!valid0 && !valid1) {
    return -1;
  }
  const uint8_t slot =
      valid1 && (!valid0 ||
                 sequenceIsNewer(records[1].sequence,
                                 records[0].sequence))
          ? 1
          : 0;
  record = records[slot];
  return slot;
}

int8_t newestV3Slot(Preferences &preferences, SaveRecordV3 &record) {
  SaveRecordV3 records[2] = {};
  const bool valid0 =
      readTypedSlot(preferences, V3_SLOT_KEYS[0], records[0]);
  const bool valid1 =
      readTypedSlot(preferences, V3_SLOT_KEYS[1], records[1]);
  if (!valid0 && !valid1) {
    return -1;
  }
  const uint8_t slot =
      valid1 && (!valid0 ||
                 sequenceIsNewer(records[1].sequence,
                                 records[0].sequence))
          ? 1
          : 0;
  record = records[slot];
  return slot;
}

SavePayloadV2 captureLegacyPayload(const Digimon *digimon) {
  SavePayloadV2 payload = {};
  payload.digimonIndex = digimon->getDigimonIndex();
  payload.state = digimon->getState();
  payload.age = digimon->getAge();
  payload.weight = digimon->getWeight();
  payload.feedCounter = digimon->getFeedCounter();
  payload.careMistakes = digimon->getCareMistakes();
  payload.trainingCounter = digimon->getTrainingCounter();
  payload.numberOfPoops = digimon->getNumberOfPoops();
  payload.hunger = digimon->getHunger();
  payload.strength = digimon->getStrength();
  payload.effort = digimon->getEffort();
  payload.digimonPower = digimon->getDigimonPower();
  payload.poopTimer = digimon->getPoopTimer();
  payload.ageTimer = digimon->getAgeTimer();
  payload.evolutionTimer = digimon->getEvolutionTimer();
  return payload;
}

SavePayloadV3 capturePayloadV3(const Digimon *digimon) {
  SavePayloadV3 payload = {};
  payload.legacy = captureLegacyPayload(digimon);
  payload.hungerElapsedMs = digimon->getHungerElapsedMs();
  payload.fatigue = digimon->getFatigue();
  payload.activityState = digimon->getActivityState();
  payload.restElapsedMs = digimon->getRestElapsedMs();
  payload.autoSleepEnabled = digimon->getAutoSleepEnabled();
  payload.sleepOverride = digimon->getSleepOverride();
  payload.singleBattles = digimon->getSingleBattles();
  payload.singleWins = digimon->getSingleWins();
  payload.experience = digimon->getExperience();
  payload.level = digimon->getLevel();
  payload.savedEpochUtc = digimon->getSavedEpochUtc();
  payload.timezoneMinutes = digimon->getTimezoneMinutes();
  payload.timeQuality = digimon->getTimeQuality();
  return payload;
}

void applyLegacyPayload(const SavePayloadV2 &payload, Digimon *digimon) {
  digimon->setDigimonIndex(payload.digimonIndex);
  digimon->setState(payload.state);
  digimon->setAge(payload.age);
  digimon->setWeight(payload.weight);
  digimon->setFeedCounter(payload.feedCounter);
  digimon->setCareMistakes(payload.careMistakes);
  digimon->setTrainingCounter(payload.trainingCounter);
  digimon->setNumberOfPoopsSafe(payload.numberOfPoops);
  digimon->setHunger(payload.hunger);
  digimon->setStrength(payload.strength);
  digimon->setEffort(payload.effort);
  digimon->setDigimonPower(payload.digimonPower);
  digimon->setPoopTimer(payload.poopTimer);
  digimon->setAgeTimer(payload.ageTimer);
  digimon->setEvolutionTimer(payload.evolutionTimer);
  if (payload.numberOfPoops > GameBalance::POOP_MAX ||
      payload.strength > GameBalance::STRENGTH_MAX ||
      payload.effort > GameBalance::EFFORT_MAX ||
      payload.digimonPower >
          digimon->getProperties()->maxDigimonPower) {
    Serial.println(
        "[SAVE][MIGRATE] Legacy runtime values normalized to V3 caps");
  }
}

void applyPayloadV3(const SavePayloadV3 &payload, Digimon *digimon) {
  applyLegacyPayload(payload.legacy, digimon);
  digimon->setHungerElapsedMs(payload.hungerElapsedMs);
  digimon->setFatigue(payload.fatigue);
  digimon->setActivityState(payload.activityState);
  digimon->setState(payload.activityState);
  digimon->setRestElapsedMs(payload.restElapsedMs);
  digimon->setAutoSleepEnabled(payload.autoSleepEnabled);
  digimon->setSleepOverride(payload.sleepOverride);
  digimon->setSingleBattles(payload.singleBattles);
  digimon->setSingleWins(payload.singleWins);
  digimon->setExperience(payload.experience);
  digimon->setLevel(payload.level);
  digimon->setSavedEpochUtc(payload.savedEpochUtc);
  digimon->setTimezoneMinutes(payload.timezoneMinutes);
  digimon->setTimeQuality(payload.timeQuality);
}

bool readLegacyV1(SavePayloadV2 &payload) {
  if (EEPROM.readULong(V1_ADDRESS_SAVE_MAGIC) != SAVE_MAGIC_V1) {
    return false;
  }
  payload = {};
  payload.digimonIndex = EEPROM.readUShort(V1_ADDRESS_DIGIMON_INDEX);
  payload.state = EEPROM.readByte(V1_ADDRESS_STATE);
  payload.age = EEPROM.readUShort(V1_ADDRESS_AGE);
  payload.weight = EEPROM.readUShort(V1_ADDRESS_WEIGHT);
  payload.feedCounter = EEPROM.readUShort(V1_ADDRESS_FEED_COUNTER);
  payload.careMistakes = EEPROM.readUShort(V1_ADDRESS_CARE_MISTAKES);
  payload.trainingCounter =
      EEPROM.readUShort(V1_ADDRESS_TRAINING_COUNTER);
  payload.numberOfPoops = EEPROM.readByte(V1_ADDRESS_NUMBER_OF_POOPS);
  payload.hunger = EEPROM.readByte(V1_ADDRESS_HUNGER);
  payload.strength = EEPROM.readByte(V1_ADDRESS_STRENGTH);
  payload.effort = EEPROM.readByte(V1_ADDRESS_EFFORT);
  payload.digimonPower = EEPROM.readByte(V1_ADDRESS_DIGIMON_POWER);
  payload.poopTimer = EEPROM.readULong(V1_ADDRESS_POOP_TIMER);
  payload.ageTimer = EEPROM.readULong(V1_ADDRESS_AGE_TIMER);
  payload.evolutionTimer = EEPROM.readULong(V1_ADDRESS_EVOLUTION_TIMER);
  return isLegacyPayloadInRange(payload);
}

uint32_t newestKnownSequence(Preferences &preferences) {
  SaveRecordV2 v2 = {};
  SaveRecordV3 v3 = {};
  const bool hasV2 = newestV2Slot(preferences, v2) >= 0;
  const bool hasV3 = newestV3Slot(preferences, v3) >= 0;
  if (!hasV2) {
    return hasV3 ? v3.sequence : 0;
  }
  if (!hasV3) {
    return v2.sequence;
  }
  return sequenceIsNewer(v3.sequence, v2.sequence)
             ? v3.sequence
             : v2.sequence;
}

}  // namespace

void SaveGameHandler::init() {
  lastError_ = nullptr;
  eepromReady_ = EEPROM.begin(EEPROM_SIZE);
  preferencesReady_ = preferences_.begin(NVS_NAMESPACE, false);
  if (!preferencesReady_) {
    lastError_ = "NVS namespace open failed";
    Serial.println("[SAVE][ERROR] NVS namespace open failed");
  }
  if (!eepromReady_) {
    Serial.println("[SAVE][WARN] Legacy EEPROM unavailable");
  }
}

bool SaveGameHandler::hasSave() {
  if (preferencesReady_) {
    SaveRecordV3 v3 = {};
    SaveRecordV2 v2 = {};
    if (newestV3Slot(preferences_, v3) >= 0 ||
        newestV2Slot(preferences_, v2) >= 0) {
      return true;
    }
  }
  SavePayloadV2 legacy = {};
  return eepromReady_ && readLegacyV1(legacy);
}

bool SaveGameHandler::loadDigimon(Digimon *digimon) {
  if (digimon == nullptr) {
    lastError_ = "Null Digimon on load";
    return false;
  }

  SaveRecordV3 v3 = {};
  SaveRecordV2 v2 = {};
  const bool hasV3 =
      preferencesReady_ && newestV3Slot(preferences_, v3) >= 0;
  const bool hasV2 =
      preferencesReady_ && newestV2Slot(preferences_, v2) >= 0;

  if (hasV3 &&
      (!hasV2 || !sequenceIsNewer(v2.sequence, v3.sequence))) {
    applyPayloadV3(v3.payload, digimon);
    lastError_ = nullptr;
    Serial.print("[SAVE] V3 slot loaded, sequence=");
    Serial.println(v3.sequence);
    return true;
  }

  if (hasV2) {
    applyLegacyPayload(v2.payload, digimon);
    Serial.print("[SAVE] V2 loaded; migrating to V3, sequence=");
    Serial.println(v2.sequence);
    if (saveDigimon(digimon)) {
      Serial.println("[SAVE] V2 to V3 migration verified");
    } else {
      Serial.print("[SAVE][ERROR] V2 migration deferred: ");
      Serial.println(lastError_ == nullptr ? "unknown" : lastError_);
    }
    return true;
  }

  SavePayloadV2 legacy = {};
  if (!eepromReady_ || !readLegacyV1(legacy)) {
    lastError_ = "No valid V3, V2, or V1 save";
    return false;
  }
  applyLegacyPayload(legacy, digimon);
  Serial.println("[SAVE] Legacy V1 loaded; migrating to V3");
  if (saveDigimon(digimon)) {
    Serial.println("[SAVE] V1 to V3 migration verified");
  } else {
    Serial.print("[SAVE][ERROR] V1 migration deferred: ");
    Serial.println(lastError_ == nullptr ? "unknown" : lastError_);
  }
  return true;
}

bool SaveGameHandler::saveDigimon(Digimon *digimon) {
  if (digimon == nullptr) {
    lastError_ = "Null Digimon on save";
    return false;
  }
  if (!preferencesReady_) {
    lastError_ = "NVS unavailable";
    return false;
  }

  SaveRecordV3 newestV3 = {};
  const int8_t currentV3Slot = newestV3Slot(preferences_, newestV3);
  const uint8_t targetSlot = currentV3Slot == 0 ? 1 : 0;

  SaveRecordV3 record = {};
  record.magic = SAVE_MAGIC_V3;
  record.version = SAVE_VERSION_V3;
  record.payloadSize = sizeof(SavePayloadV3);
  record.sequence = newestKnownSequence(preferences_) + 1;
  record.payload = capturePayloadV3(digimon);
  if (!isPayloadV3InRange(record.payload)) {
    lastError_ = "Model values out of V3 range";
    Serial.println("[SAVE][ERROR] Model values out of V3 range");
    return false;
  }
  record.crc32 = calculateRecordCrc(record);

  const size_t written = preferences_.putBytes(
      V3_SLOT_KEYS[targetSlot], &record, sizeof(record));
  if (written != sizeof(record)) {
    lastError_ = "NVS V3 short write";
    return false;
  }

  SaveRecordV3 verified = {};
  if (!readTypedSlot(preferences_, V3_SLOT_KEYS[targetSlot], verified) ||
      std::memcmp(&verified, &record, sizeof(record)) != 0) {
    lastError_ = "NVS V3 readback verification failed";
    return false;
  }

  lastError_ = nullptr;
  Serial.print("[SAVE] V3 slot committed, sequence=");
  Serial.println(record.sequence);
  return true;
}
