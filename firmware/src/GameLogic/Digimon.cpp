#include "Digimon.h"

#include <limits>

namespace {

template <typename T>
T saturatingAdd(T value, T amount, T maximum) {
  return amount > maximum - value ? maximum : value + amount;
}

template <typename T>
T saturatingSubtract(T value, T amount) {
  return amount >= value ? 0 : value - amount;
}

}  // namespace

Digimon::Digimon(uint16_t index) {
  setDigimonIndex(index);
}

void Digimon::setDigimonIndex(uint16_t value) {
  digimonIndex = value < N_DIGIMON ? value : DIGIMON_SEEDLING;
  properties = &DIGIMON_DATA[digimonIndex];
}

void Digimon::loop(uint32_t deltaMs) {
  advanceTime(deltaMs);
}

void Digimon::advanceTime(uint32_t deltaMs) {
  uint32_t remaining = deltaMs;
  while (remaining > 0) {
    uint32_t step = remaining;
    if (properties->evolutionOptions > 0) {
      const uint32_t threshold =
          properties->evolutionTimeSec * 1000UL;
      if (threshold > evolutionTimer) {
        step = min<uint32_t>(step, threshold - evolutionTimer);
      }
    }

    advanceAge(step);
    if (activityState == ACTIVITY_AWAKE) {
      advanceNeeds(step);
    } else {
      advanceRest(step);
    }
    // Advance exactly to an evolution boundary before processing the
    // remainder with the new species' hunger/poop timing.
    advanceEvolution(step);
    remaining -= step;
  }
}

void Digimon::advanceAge(uint32_t deltaMs) {
  const uint64_t total = static_cast<uint64_t>(ageTimer) + deltaMs;
  const uint32_t days = total / GameBalance::DAY_MS;
  ageTimer = total % GameBalance::DAY_MS;
  age = saturatingAdd<uint16_t>(
      age,
      days > std::numeric_limits<uint16_t>::max()
          ? std::numeric_limits<uint16_t>::max()
          : static_cast<uint16_t>(days),
      std::numeric_limits<uint16_t>::max());
}

void Digimon::advanceNeeds(uint32_t deltaMs) {
  uint64_t hungerTotal =
      static_cast<uint64_t>(hungerElapsedMs) + deltaMs;
  const uint32_t hungerSteps =
      hungerTotal / GameBalance::HUNGER_INTERVAL_MS;
  hungerElapsedMs = hungerTotal % GameBalance::HUNGER_INTERVAL_MS;
  hunger = saturatingAdd<uint8_t>(
      hunger,
      hungerSteps > UINT8_MAX ? UINT8_MAX
                              : static_cast<uint8_t>(hungerSteps),
      GameBalance::HUNGER_MAX);

  const uint32_t poopPeriodMs = properties->poopTimeSec * 1000UL;
  if (poopPeriodMs == 0) {
    return;
  }

  const uint64_t poopTotal = static_cast<uint64_t>(poopTimer) + deltaMs;
  const uint32_t poopEvents = poopTotal / poopPeriodMs;
  poopTimer = poopTotal % poopPeriodMs;
  const uint8_t available =
      GameBalance::POOP_MAX > numberOfPoops
          ? GameBalance::POOP_MAX - numberOfPoops
          : 0;
  const uint8_t added =
      poopEvents > available ? available : static_cast<uint8_t>(poopEvents);
  numberOfPoops += added;
  loseWeight(added);
}

void Digimon::advanceRest(uint32_t deltaMs) {
  const uint64_t total = static_cast<uint64_t>(restElapsedMs) + deltaMs;
  const uint32_t steps = total / GameBalance::REST_INTERVAL_MS;
  restElapsedMs = total % GameBalance::REST_INTERVAL_MS;

  const uint32_t recovery =
      steps * GameBalance::REST_FATIGUE_RECOVERY;
  fatigue = saturatingSubtract<uint8_t>(
      fatigue, recovery > UINT8_MAX ? UINT8_MAX
                                    : static_cast<uint8_t>(recovery));

  if (activityState == ACTIVITY_MANUAL_REST && fatigue == 0) {
    wakeUp(false);
  }
}

bool Digimon::evolutionRequirementsMet(
    const NormalEvolutionData &evolution) const {
  if (evolution.careMistakes) {
    const uint16_t maximum =
        evolution.mustHaveCareMistakes + evolution.optionalCareMistakes;
    if (careMistakes < evolution.mustHaveCareMistakes ||
        careMistakes > maximum) {
      return false;
    }
  }
  return true;
}

void Digimon::advanceEvolution(uint32_t deltaMs) {
  uint64_t remaining = deltaMs;

  while (remaining > 0 && properties->evolutionOptions > 0) {
    const uint32_t threshold = properties->evolutionTimeSec * 1000UL;
    if (threshold == 0) {
      return;
    }

    const uint32_t needed =
        evolutionTimer >= threshold ? 0 : threshold - evolutionTimer;
    if (remaining < needed) {
      evolutionTimer += static_cast<uint32_t>(remaining);
      return;
    }

    remaining -= needed;
    evolutionTimer = threshold;
    const NormalEvolutionData evolution =
        NORMALEVOLUTIONDATA[digimonIndex][0];
    if (!evolutionRequirementsMet(evolution)) {
      return;
    }

    evolveTo(evolution.indexOfDigimonAfterEvolution);
  }
}

void Digimon::evolveTo(uint16_t newIndex) {
  setDigimonIndex(newIndex);
  evolutionTimer = 0;
  if (weight < properties->minWeight) {
    weight = properties->minWeight;
  }
  if (digimonPower > properties->maxDigimonPower) {
    digimonPower = properties->maxDigimonPower;
  }
  evolutionEventPending = true;
}

bool Digimon::consumeEvolutionEvent() {
  const bool pending = evolutionEventPending;
  evolutionEventPending = false;
  return pending;
}

bool Digimon::feedMeat() {
  reduceHunger(GameBalance::MEAT_HUNGER_RECOVERY);
  addWeight(GameBalance::MEAT_WEIGHT_GAIN);
  feedCounter = saturatingAdd<uint16_t>(
      feedCounter, 1, std::numeric_limits<uint16_t>::max());
  return true;
}

bool Digimon::feedPill() {
  addWeight(2);
  addStrength(2);
  addDigimonPower(2);
  feedCounter = saturatingAdd<uint16_t>(
      feedCounter, 1, std::numeric_limits<uint16_t>::max());
  return true;
}

bool Digimon::train() {
  if (fatigue >= GameBalance::FATIGUE_MAX) {
    return false;
  }

  addStrength(GameBalance::TRAINING_STRENGTH_GAIN);
  addDigimonPower(1);
  trainingCounter = saturatingAdd<uint16_t>(
      trainingCounter, 1, std::numeric_limits<uint16_t>::max());
  effort = min<uint8_t>(
      GameBalance::EFFORT_MAX,
      trainingCounter / GameBalance::TRAININGS_PER_EFFORT);
  fatigue = saturatingAdd<uint8_t>(
      fatigue, GameBalance::TRAINING_FATIGUE_GAIN,
      GameBalance::FATIGUE_MAX);
  return true;
}

void Digimon::startManualRest() {
  activityState = ACTIVITY_MANUAL_REST;
  state = activityState;
  restElapsedMs = 0;
}

void Digimon::startAutoSleep() {
  activityState = ACTIVITY_AUTO_SLEEP;
  state = activityState;
  restElapsedMs = 0;
}

void Digimon::wakeUp(bool suppressAutoSleep) {
  activityState = ACTIVITY_AWAKE;
  state = ACTIVITY_AWAKE;
  restElapsedMs = 0;
  if (suppressAutoSleep) {
    sleepOverride = true;
  }
}

void Digimon::addBattleResult(bool won, uint8_t xpReward) {
  singleBattles = saturatingAdd<uint16_t>(
      singleBattles, 1, std::numeric_limits<uint16_t>::max());
  if (won) {
    singleWins = saturatingAdd<uint16_t>(
        singleWins, 1, std::numeric_limits<uint16_t>::max());
  }
  fatigue = saturatingAdd<uint8_t>(
      fatigue, GameBalance::BATTLE_FATIGUE_GAIN,
      GameBalance::FATIGUE_MAX);
  experience = saturatingAdd<uint32_t>(
      experience, xpReward, std::numeric_limits<uint32_t>::max());

  while (level < GameBalance::LEVEL_MAX) {
    const uint32_t threshold =
        static_cast<uint32_t>(GameBalance::XP_PER_LEVEL_FACTOR) * level;
    if (experience < threshold) {
      break;
    }
    experience -= threshold;
    level++;
  }
}

void Digimon::reduceHunger(uint8_t amount) {
  hunger = saturatingSubtract<uint8_t>(hunger, amount);
}

void Digimon::addWeight(uint16_t amount) {
  weight = saturatingAdd<uint16_t>(
      weight, amount, std::numeric_limits<uint16_t>::max());
}

void Digimon::loseWeight(uint16_t amount) {
  weight = saturatingSubtract<uint16_t>(weight, amount);
}

void Digimon::addStrength(uint8_t amount) {
  if (strength > GameBalance::STRENGTH_MAX) {
    return;
  }
  strength = saturatingAdd<uint8_t>(
      strength, amount, GameBalance::STRENGTH_MAX);
}

void Digimon::loseStrength(uint8_t amount) {
  strength = saturatingSubtract<uint8_t>(strength, amount);
}

void Digimon::addDigimonPower(uint8_t amount) {
  if (digimonPower > properties->maxDigimonPower) {
    return;
  }
  digimonPower = saturatingAdd<uint8_t>(
      digimonPower, amount, properties->maxDigimonPower);
}

void Digimon::setNumberOfPoopsSafe(uint8_t value) {
  numberOfPoops = min<uint8_t>(value, GameBalance::POOP_MAX);
}
