#ifndef XIAOMIAO_FULL_GAME_V4

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <esp_heap_caps.h>

#include "Button2.h"
#include "GameLogic/Digimon.h"
#include "GameLogic/ESP32DigimonDataLoader.h"
#include "GameLogic/GameBalance.h"
#include "GameLogic/ScreenStateMachine.h"
#include "SaveGame/SaveGameHandler.h"
#include "Time/TimeService.h"
#include "VPetLCD/DisplayAdapter/TFT_eSPI_Displayadapter.h"
#include "VPetLCD/ESP32SpriteManager.h"
#include "VPetLCD/Screens/AgeWeightScreen.h"
#include "VPetLCD/Screens/AnimationScreens/EatingAnimationScreen.h"
#include "VPetLCD/Screens/ClockScreen.h"
#include "VPetLCD/Screens/DigimonNameScreen.h"
#include "VPetLCD/Screens/DigimonWatchingScreen.h"
#include "VPetLCD/Screens/HeartsScreen.h"
#include "VPetLCD/Screens/MessageScreen.h"
#include "VPetLCD/Screens/PercentageScreen.h"
#include "VPetLCD/Screens/ProgressBarScreen.h"
#include "VPetLCD/Screens/SelectionScreen.h"
#include "VPetLCD/Screens/TimeSetScreen.h"
#include "VPetLCD/Screens/ValueScreen.h"
#include "VPetLCD/VPetLCD.h"
#include "VPetLCD/VPetLCDMenuBar32p.h"

namespace {

constexpr uint16_t DISPLAY_WIDTH = 160;
constexpr uint16_t DISPLAY_HEIGHT = 128;
constexpr uint8_t LCD_SCALE = 4;
constexpr uint8_t LCD_Y = 48;

constexpr uint8_t KEY_UP = 2;
constexpr uint8_t KEY_DOWN = 13;
constexpr uint8_t KEY_LEFT = 27;
constexpr uint8_t KEY_RIGHT = 35;
constexpr uint8_t KEY_A = 34;
constexpr uint8_t KEY_B = 12;
constexpr uint8_t BUZZER_PIN = 14;
constexpr uint8_t LIGHT_SENSOR_PIN = 36;
constexpr uint8_t BUZZER_CHANNEL = 0;

constexpr uint8_t NUMBER_OF_SCREENS = 19;
constexpr uint8_t NUMBER_OF_SIGNALS = 4;
constexpr uint8_t CONFIRM_SIGNAL = 0;
constexpr uint8_t NEXT_SIGNAL = 1;
constexpr uint8_t BACK_SIGNAL = 2;
constexpr uint8_t PREVIOUS_SIGNAL = 3;

constexpr uint32_t SAVE_INTERVAL_MS = 10UL * 60UL * 1000UL;
constexpr uint32_t SAVE_DEBOUNCE_MS = 1000;

uint16_t digiIndex = DIGIMON_BOTAMON;
Digimon digimon(digiIndex);

TFT_eSPI tft;
TFT_eSprite frameBuffer(&tft);
TFT_eSPI_DisplayAdapter displayAdapter(&frameBuffer, DISPLAY_WIDTH,
                                        DISPLAY_HEIGHT);
ESP32SpriteManager spriteManager;
ESP32DigimonDataLoader dataLoader;
SaveGameHandler saveGame;
TimeService timeService;

VPetLCD screen(&displayAdapter, &spriteManager, 40, 16);
VPetLCDMenuBar32p menuBar(7, 5, DISPLAY_WIDTH);

V20::DigimonWatchingScreen digimonScreen(
    &spriteManager, digimon.getDigimonIndex(), -8, 40, 0, 0);
V20::DigimonNameScreen digiNameScreen(
    &spriteManager,
    dataLoader.getDigimonProperties(digiIndex)->digiName,
    digimon.getDigimonIndex(), 24);
V20::AgeWeightScreen ageWeightScreen(5, 21);
V20::HeartsScreen hungryScreen("饥饿", 2, 4);
V20::HeartsScreen strengthScreen("力量", 0, 4);
V20::HeartsScreen effortScreen("努力", 0, 4);
V20::ProgressBarScreen dpScreen("能量", 29, 40);
V20::ProgressBarScreen fatigueScreen("疲劳", 29, 0);
V20::ProgressBarScreen experienceScreen("经验", 29, 0);
V20::ValueScreen levelScreen("等级", 1);
V20::PercentageScreen singleWinScreen("胜率", 'S', 0);
V20::SelectionScreen foodSelection(true);
V20::SelectionScreen fightSelection(true);
V20::SelectionScreen restSelection(false);
V20::SelectionScreen settingsSelection(false);
V20::ClockScreen clockScreen(false);
V20::EatingAnimationScreen eatingAnimationScreen(
    &spriteManager, digimon.getDigimonIndex());
V20::MessageScreen messageScreen;
V20::TimeSetScreen timeSetScreen;

ScreenStateMachine stateMachine(NUMBER_OF_SCREENS, NUMBER_OF_SIGNALS);

uint8_t digimonScreenId = stateMachine.addScreen(&digimonScreen);
uint8_t digiNameScreenId = stateMachine.addScreen(&digiNameScreen);
uint8_t ageWeightScreenId = stateMachine.addScreen(&ageWeightScreen);
uint8_t hungryScreenId = stateMachine.addScreen(&hungryScreen);
uint8_t strengthScreenId = stateMachine.addScreen(&strengthScreen);
uint8_t effortScreenId = stateMachine.addScreen(&effortScreen);
uint8_t dpScreenId = stateMachine.addScreen(&dpScreen);
uint8_t fatigueScreenId = stateMachine.addScreen(&fatigueScreen);
uint8_t experienceScreenId = stateMachine.addScreen(&experienceScreen);
uint8_t levelScreenId = stateMachine.addScreen(&levelScreen);
uint8_t singleWinScreenId = stateMachine.addScreen(&singleWinScreen);
uint8_t foodSelectionId = stateMachine.addScreen(&foodSelection);
uint8_t fightSelectionId = stateMachine.addScreen(&fightSelection);
uint8_t restSelectionId = stateMachine.addScreen(&restSelection);
uint8_t settingsSelectionId = stateMachine.addScreen(&settingsSelection);
uint8_t clockScreenId = stateMachine.addScreen(&clockScreen);
uint8_t eatingAnimationScreenId =
    stateMachine.addScreen(&eatingAnimationScreen);
uint8_t messageScreenId = stateMachine.addScreen(&messageScreen);
uint8_t timeSetScreenId = stateMachine.addScreen(&timeSetScreen);

Button2 buttonUp(KEY_UP);
Button2 buttonDown(KEY_DOWN);
Button2 buttonLeft(KEY_LEFT);
Button2 buttonRight(KEY_RIGHT);
Button2 buttonA(KEY_A);
Button2 buttonB(KEY_B);

uint32_t buzzerStopAt = 0;
uint32_t lastSaveAt = 0;
uint32_t lastScheduleCheckAt = 0;
bool savePending = false;
unsigned long lastDelta = 1;
uint8_t observedActivity = ACTIVITY_AWAKE;

void playTone(uint16_t frequency, uint16_t durationMs) {
  ledcWriteTone(BUZZER_CHANNEL, frequency);
  buzzerStopAt = millis() + durationMs;
}

void serviceBuzzer() {
  if (buzzerStopAt != 0 &&
      static_cast<int32_t>(millis() - buzzerStopAt) >= 0) {
    ledcWriteTone(BUZZER_CHANNEL, 0);
    buzzerStopAt = 0;
  }
}

void markSavePending() {
  savePending = true;
}

void serviceSave(bool force = false) {
  const uint32_t now = millis();
  const bool debouncedPending =
      savePending && (now - lastSaveAt >= SAVE_DEBOUNCE_MS);
  const bool periodicSave = now - lastSaveAt >= SAVE_INTERVAL_MS;

  if (!force && !debouncedPending && !periodicSave) {
    return;
  }

  timeService.prepareForSave();
  lastSaveAt = now;
  if (saveGame.saveDigimon(&digimon)) {
    savePending = false;
    Serial.println("[SAVE] Digimon V3 state committed");
  } else {
    savePending = true;
    Serial.print("[SAVE][ERROR] Commit deferred: ");
    Serial.println(saveGame.getLastError() == nullptr
                       ? "unknown error"
                       : saveGame.getLastError());
  }
}

void showMessage(const char *line1, const char *line2 = "") {
  messageScreen.setMessage(line1, line2);
  stateMachine.setCurrentScreen(messageScreenId);
}

void applyDigimonAppearance() {
  digiIndex = digimon.getDigimonIndex();
  const DigimonProperties *properties =
      dataLoader.getDigimonProperties(digiIndex);
  digimon.setProperties(properties);
  digimonScreen.setDigimonSpriteIndex(digiIndex);
  digiNameScreen.setDigimonSpriteIndex(digiIndex);
  digiNameScreen.setDigimonName(properties->digiName);
  eatingAnimationScreen.setDigimonSpriteIndex(digiIndex);
}

void updateStatusScreens() {
  const uint8_t hunger =
      min<uint8_t>(digimon.getHunger(), GameBalance::HUNGER_MAX);
  const uint8_t maxPower = digimon.getProperties()->maxDigimonPower;
  const uint16_t powerPercentage =
      maxPower == 0 ? 0
                    : min<uint16_t>(
                          100, (digimon.getDigimonPower() * 100U) / maxPower);
  const uint32_t xpThreshold =
      static_cast<uint32_t>(GameBalance::XP_PER_LEVEL_FACTOR) *
      digimon.getLevel();
  const uint16_t xpPercentage =
      digimon.getLevel() >= GameBalance::LEVEL_MAX
          ? 100
          : min<uint32_t>(100,
                          xpThreshold == 0
                              ? 0
                              : digimon.getExperience() * 100UL /
                                    xpThreshold);
  const uint16_t winPercentage =
      digimon.getSingleBattles() == 0
          ? 0
          : min<uint32_t>(
                100, static_cast<uint32_t>(digimon.getSingleWins()) *
                         100UL / digimon.getSingleBattles());

  hungryScreen.setHearts(4 - (4 * hunger) / GameBalance::HUNGER_MAX);
  strengthScreen.setHearts(
      min<uint8_t>(digimon.getStrength(), GameBalance::STRENGTH_MAX));
  effortScreen.setHearts(
      min<uint8_t>(digimon.getEffort(), GameBalance::EFFORT_MAX));
  dpScreen.setFillPercentage(powerPercentage);
  fatigueScreen.setFillPercentage(digimon.getFatigue());
  experienceScreen.setFillPercentage(xpPercentage);
  levelScreen.setValue(digimon.getLevel());
  singleWinScreen.setPercentage(winPercentage);
  ageWeightScreen.setAge(digimon.getAge());
  ageWeightScreen.setWeight(digimon.getWeight());
}

bool resolveSingleBattle() {
  uint8_t playerRounds = 0;
  for (uint8_t round = 0; round < GameBalance::BATTLE_ROUNDS; ++round) {
    const uint16_t playerScore =
        GameBalance::BATTLE_BASE_POWER + digimon.getDigimonPower() +
        GameBalance::BATTLE_STRENGTH_FACTOR * digimon.getStrength() +
        digimon.getEffort() +
        GameBalance::BATTLE_LEVEL_FACTOR * digimon.getLevel() +
        random(0, GameBalance::BATTLE_RANDOM_MAX + 1);
    const uint16_t enemyScore =
        GameBalance::BATTLE_BASE_POWER +
        GameBalance::BATTLE_STAGE_FACTOR * digimon.getProperties()->stage +
        GameBalance::BATTLE_LEVEL_FACTOR * digimon.getLevel() +
        random(0, GameBalance::BATTLE_RANDOM_MAX + 1);
    if (playerScore >= enemyScore) {
      playerRounds++;
    }
  }

  const bool won = playerRounds >= GameBalance::BATTLE_WINS_REQUIRED;
  digimon.addBattleResult(
      won, won ? GameBalance::BATTLE_WIN_XP
               : GameBalance::BATTLE_LOSS_XP);
  markSavePending();
  playTone(won ? 2600 : 700, won ? 180 : 260);
  Serial.print("[BATTLE] result=");
  Serial.print(won ? "win" : "loss");
  Serial.print(" rounds=");
  Serial.println(playerRounds);
  return won;
}

void seedTimeEditor() {
  struct tm local = {};
  if (timeService.getLocalTime(local)) {
    timeSetScreen.setDateTime(local.tm_year + 1900, local.tm_mon + 1,
                              local.tm_mday, local.tm_hour,
                              local.tm_min);
  } else {
    timeSetScreen.setDateTime(2026, 1, 1, 12, 0);
  }
}

void confirmTimeEditor() {
  if (timeService.setManualLocalTime(
          timeSetScreen.year(), timeSetScreen.month(),
          timeSetScreen.day(), timeSetScreen.hour(),
          timeSetScreen.minute())) {
    markSavePending();
    showMessage("时间", "已设置");
  } else {
    showMessage("时间", "ERROR");
  }
}

void sendButtonSignal(uint8_t signal, const char *name) {
  Serial.print("[KEY] ");
  Serial.println(name);
  stateMachine.sendSignal(signal);
  playTone(2300, 22);
}

void handleDirectionalButton(const char *name, uint8_t normalSignal,
                             int8_t timeAction) {
  if (stateMachine.getCurrentScreen() == &timeSetScreen) {
    switch (timeAction) {
      case 0:
        timeSetScreen.incrementSelected();
        break;
      case 1:
        timeSetScreen.decrementSelected();
        break;
      case 2:
        timeSetScreen.selectPreviousField();
        break;
      case 3:
        timeSetScreen.selectNextField();
        break;
    }
    playTone(2300, 22);
    return;
  }
  if (!digimon.isAwake()) {
    playTone(500, 35);
    return;
  }
  sendButtonSignal(normalSignal, name);
}

void handleConfirmButton() {
  if (stateMachine.getCurrentScreen() == &timeSetScreen) {
    confirmTimeEditor();
    playTone(2300, 22);
    return;
  }
  if (!digimon.isAwake()) {
    playTone(500, 35);
    return;
  }
  sendButtonSignal(CONFIRM_SIGNAL, "A");
}

void handleBackButton() {
  if (stateMachine.getCurrentScreen() == &timeSetScreen) {
    stateMachine.setCurrentScreen(settingsSelectionId);
    playTone(2300, 22);
    return;
  }
  if (stateMachine.getCurrentScreen() == &digimonScreen &&
      !digimon.isAwake()) {
    digimon.wakeUp(digimon.getActivityState() == ACTIVITY_AUTO_SLEEP);
    observedActivity = digimon.getActivityState();
    markSavePending();
    playTone(2300, 60);
    return;
  }
  sendButtonSignal(BACK_SIGNAL, "B");
}

void configureButtons() {
  buttonUp.setPressedHandler([](Button2 &) {
    handleDirectionalButton("UP", PREVIOUS_SIGNAL, 0);
  });
  buttonDown.setPressedHandler([](Button2 &) {
    handleDirectionalButton("DOWN", NEXT_SIGNAL, 1);
  });
  buttonLeft.setPressedHandler([](Button2 &) {
    handleDirectionalButton("LEFT", PREVIOUS_SIGNAL, 2);
  });
  buttonRight.setPressedHandler([](Button2 &) {
    handleDirectionalButton("RIGHT", NEXT_SIGNAL, 3);
  });
  buttonA.setPressedHandler([](Button2 &) { handleConfirmButton(); });
  buttonB.setPressedHandler([](Button2 &) { handleBackButton(); });
}

void pollButtons() {
  buttonUp.loop();
  buttonDown.loop();
  buttonLeft.loop();
  buttonRight.loop();
  buttonA.loop();
  buttonB.loop();
}

void configureScreens() {
  for (uint8_t index = 0; index < 7; ++index) {
    menuBar.setIconOnIndex(index, index);
  }

  screen.setMenuBar(&menuBar);
  screen.setLCDPos(0, LCD_Y);
  screen.setLcdScale(LCD_SCALE);

  constexpr uint8_t x = 4;
  ageWeightScreen.setPos(x, 0);
  hungryScreen.setPos(x, 0);
  strengthScreen.setPos(x, 0);
  effortScreen.setPos(x, 0);
  dpScreen.setPos(x, 0);
  fatigueScreen.setPos(x, 0);
  experienceScreen.setPos(x, 0);
  levelScreen.setPos(x, 0);
  singleWinScreen.setPos(x, 0);
  clockScreen.setPos(x, 0);
  eatingAnimationScreen.setPos(x, 0);
  messageScreen.setPos(0, 0);
  timeSetScreen.setPos(x, 0);

  foodSelection.addOption("肉", SYMBOL_MEAT);
  foodSelection.addOption("药", SYMBOL_PILL);

  fightSelection.setShowIcons(false);
  fightSelection.addOption("单人");
  fightSelection.addOption("组队");

  restSelection.addOption("休息");
  restSelection.addOption("作息");

  settingsSelection.addOption("时间");
  settingsSelection.addOption("同步");
}

void addSelectionTransitions(uint8_t screenId,
                             V20::SelectionScreen *selection) {
  stateMachine.addTransition(screenId, screenId, NEXT_SIGNAL);
  stateMachine.addTransitionAction(
      screenId, NEXT_SIGNAL, [selection]() { selection->nextSelection(); });
  stateMachine.addTransition(screenId, screenId, PREVIOUS_SIGNAL);
  stateMachine.addTransitionAction(
      screenId, PREVIOUS_SIGNAL,
      [selection]() { selection->previousSelection(); });
}

void configureStatusTransitions() {
  const uint8_t ids[] = {
      digiNameScreenId, ageWeightScreenId, hungryScreenId,
      strengthScreenId, effortScreenId, dpScreenId,
      fatigueScreenId, experienceScreenId, levelScreenId,
      singleWinScreenId};
  const size_t count = sizeof(ids) / sizeof(ids[0]);
  for (size_t i = 0; i < count; ++i) {
    stateMachine.addTransition(ids[i], ids[(i + 1) % count],
                               NEXT_SIGNAL);
    stateMachine.addTransition(ids[i], ids[(i + count - 1) % count],
                               PREVIOUS_SIGNAL);
  }
}

void configureStateMachine() {
  applyDigimonAppearance();

  eatingAnimationScreen.setAnimationEndAction(
      []() { stateMachine.setCurrentScreen(foodSelectionId); });

  for (uint8_t screenId = 1; screenId <= NUMBER_OF_SCREENS;
       ++screenId) {
    stateMachine.addTransition(screenId, digimonScreenId, BACK_SIGNAL);
  }

  configureStatusTransitions();
  addSelectionTransitions(foodSelectionId, &foodSelection);
  addSelectionTransitions(fightSelectionId, &fightSelection);
  addSelectionTransitions(restSelectionId, &restSelection);
  addSelectionTransitions(settingsSelectionId, &settingsSelection);

  stateMachine.addTransition(digimonScreenId, clockScreenId,
                             BACK_SIGNAL);
  stateMachine.addTransition(clockScreenId, digimonScreenId,
                             BACK_SIGNAL);
  stateMachine.addTransition(messageScreenId, digimonScreenId,
                             CONFIRM_SIGNAL);

  stateMachine.addTransition(digimonScreenId, digimonScreenId,
                             NEXT_SIGNAL);
  stateMachine.addTransitionAction(
      digimonScreenId, NEXT_SIGNAL, []() { menuBar.nextSelection(); });
  stateMachine.addTransition(digimonScreenId, digimonScreenId,
                             PREVIOUS_SIGNAL);
  stateMachine.addTransitionAction(
      digimonScreenId, PREVIOUS_SIGNAL,
      []() { menuBar.previousSelection(); });

  stateMachine.addTransition(digimonScreenId, digimonScreenId,
                             CONFIRM_SIGNAL);
  stateMachine.addTransitionAction(
      digimonScreenId, CONFIRM_SIGNAL, []() {
        switch (menuBar.getSelection()) {
          case 0:
            updateStatusScreens();
            stateMachine.setCurrentScreen(digiNameScreenId);
            break;
          case 1:
            foodSelection.setSelection(0);
            stateMachine.setCurrentScreen(foodSelectionId);
            break;
          case 2:
            if (!digimon.train()) {
              showMessage("太累", "休息");
            } else {
              markSavePending();
              playTone(1500, 90);
            }
            break;
          case 3:
            fightSelection.setSelection(0);
            stateMachine.setCurrentScreen(fightSelectionId);
            break;
          case 4:
            digimonScreen.flushPoop();
            digimon.setNumberOfPoopsSafe(0);
            markSavePending();
            break;
          case 5:
            restSelection.setSelection(0);
            stateMachine.setCurrentScreen(restSelectionId);
            break;
          case 6:
            settingsSelection.setSelection(0);
            stateMachine.setCurrentScreen(settingsSelectionId);
            break;
        }
      });

  stateMachine.addTransition(foodSelectionId, foodSelectionId,
                             CONFIRM_SIGNAL);
  stateMachine.addTransitionAction(
      foodSelectionId, CONFIRM_SIGNAL, []() {
        if (foodSelection.getSelection() == 0) {
          digimon.feedMeat();
          eatingAnimationScreen.setSprites(
              SYMBOL_MEAT, SYMBOL_HALF_MEAT, SYMBOL_EMPTY_MEAT);
        } else {
          digimon.feedPill();
          eatingAnimationScreen.setSprites(
              SYMBOL_PILL, SYMBOL_HALF_PILL, SYMBOL_EMPTY);
        }
        eatingAnimationScreen.startAnimation();
        stateMachine.setCurrentScreen(eatingAnimationScreenId);
        markSavePending();
      });

  stateMachine.addTransition(eatingAnimationScreenId,
                             foodSelectionId, CONFIRM_SIGNAL);
  stateMachine.addTransitionAction(
      eatingAnimationScreenId, CONFIRM_SIGNAL,
      []() { eatingAnimationScreen.abortAnimation(); });

  stateMachine.addTransition(fightSelectionId, fightSelectionId,
                             CONFIRM_SIGNAL);
  stateMachine.addTransitionAction(
      fightSelectionId, CONFIRM_SIGNAL, []() {
        if (fightSelection.getSelection() == 1) {
          showMessage("组队", "未开放");
        } else if (digimon.isBaby()) {
          showMessage("太小", "未开放");
        } else if (digimon.getFatigue() >= GameBalance::FATIGUE_MAX) {
          showMessage("太累", "休息");
        } else {
          showMessage(resolveSingleBattle() ? "胜利" : "失败",
                      "B BACK");
        }
      });

  stateMachine.addTransition(restSelectionId, restSelectionId,
                             CONFIRM_SIGNAL);
  stateMachine.addTransitionAction(
      restSelectionId, CONFIRM_SIGNAL, []() {
        if (restSelection.getSelection() == 0) {
          if (digimon.isAwake()) {
            digimon.startManualRest();
            showMessage("休息", "ON");
          } else {
            digimon.wakeUp(false);
            showMessage("休息", "OFF");
          }
          observedActivity = digimon.getActivityState();
        } else {
          digimon.setAutoSleepEnabled(
              !digimon.getAutoSleepEnabled());
          if (!digimon.getAutoSleepEnabled() &&
              digimon.getActivityState() == ACTIVITY_AUTO_SLEEP) {
            digimon.wakeUp(false);
            observedActivity = digimon.getActivityState();
          }
          showMessage("作息",
                      digimon.getAutoSleepEnabled() ? "ON" : "OFF");
        }
        markSavePending();
      });

  stateMachine.addTransition(settingsSelectionId,
                             settingsSelectionId, CONFIRM_SIGNAL);
  stateMachine.addTransitionAction(
      settingsSelectionId, CONFIRM_SIGNAL, []() {
        if (settingsSelection.getSelection() == 0) {
          seedTimeEditor();
          stateMachine.setCurrentScreen(timeSetScreenId);
        } else if (timeService.requestProvisioning()) {
          showMessage(timeService.getAccessPointName(),
                      timeService.getAccessPointPassword());
        } else {
          showMessage("联网", "BUSY");
        }
      });
}

void initializeSaveState() {
  saveGame.init();

  if (saveGame.hasSave() && saveGame.loadDigimon(&digimon)) {
    if (saveGame.getLastError() != nullptr) {
      markSavePending();
    }
    Serial.println("[SAVE] Existing state loaded");
  } else {
    const DigimonProperties *properties =
        dataLoader.getDigimonProperties(digimon.getDigimonIndex());
    digimon.setWeight(properties->minWeight);
    markSavePending();
    Serial.println("[SAVE] New Digimon state created");
  }
  observedActivity = digimon.getActivityState();
}

void serviceClockAndSchedule() {
  struct tm local = {};
  const bool hasTime = timeService.getLocalTime(local);
  clockScreen.setValid(hasTime);
  if (hasTime) {
    clockScreen.setHours(local.tm_hour);
    clockScreen.setMinutes(local.tm_min);
    clockScreen.setSeconds(local.tm_sec);
  }

  if (millis() - lastScheduleCheckAt < 1000) {
    return;
  }
  lastScheduleCheckAt = millis();

  if (!hasTime || !digimon.getAutoSleepEnabled()) {
    return;
  }

  const uint8_t sleepHour = digimon.getProperties()->sleepHour;
  const uint8_t wakeHour = digimon.getProperties()->wakeUpHour;
  const bool scheduledSleep =
      local.tm_hour >= sleepHour || local.tm_hour < wakeHour;

  if (scheduledSleep) {
    if (digimon.isAwake() && !digimon.getSleepOverride()) {
      digimon.startAutoSleep();
      markSavePending();
    }
  } else {
    if (digimon.getActivityState() == ACTIVITY_AUTO_SLEEP) {
      digimon.wakeUp(false);
      markSavePending();
    }
    if (digimon.getSleepOverride()) {
      digimon.setSleepOverride(false);
      markSavePending();
    }
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println();
  Serial.println("XiaoMiao DigimonVPet V3 starting");

  ledcSetup(BUZZER_CHANNEL, 2000, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);
  playTone(1800, 100);

  randomSeed(analogRead(LIGHT_SENSOR_PIN));
  initializeSaveState();

  tft.init();
  tft.setRotation(3);
  tft.invertDisplay(false);
  tft.fillScreen(0x86CE);

  configureButtons();
  configureScreens();
  configureStateMachine();
  timeService.begin(&digimon);

  Serial.print("[DISPLAY] ");
  Serial.print(tft.width());
  Serial.print('x');
  Serial.println(tft.height());
  Serial.print("[HEAP] Free bytes: ");
  Serial.println(heap_caps_get_free_size(MALLOC_CAP_8BIT));
  Serial.println(
      "[READY] D-pad=select, A=confirm, B=back/clock/wake");
}

void loop() {
  const unsigned long frameStartedAt = millis();
  bool urgentSave = false;

  pollButtons();
  serviceBuzzer();
  timeService.loop();
  if (timeService.consumeStateChanged()) {
    markSavePending();
    urgentSave = true;
  }
  bool syncSucceeded = false;
  if (timeService.consumeUserSyncResult(syncSucceeded)) {
    showMessage("同步", syncSucceeded ? "OK" : "失败");
  }
  serviceClockAndSchedule();

  digimon.loop(lastDelta);
  if (digimon.consumeEvolutionEvent()) {
    applyDigimonAppearance();
    markSavePending();
    showMessage("进化", digimon.getProperties()->digiName);
    playTone(2800, 350);
    Serial.print("[EVOLUTION] New Digimon: ");
    Serial.println(digimon.getProperties()->digiName);
  }

  if (observedActivity != digimon.getActivityState()) {
    observedActivity = digimon.getActivityState();
    markSavePending();
  }
  digimonScreen.setSleeping(!digimon.isAwake());
  digimonScreen.setNumberOfPoop(digimon.getNumberOfPoops());
  digimonScreen.loop(lastDelta);
  digiNameScreen.loop(lastDelta);

  if (stateMachine.getCurrentScreen() == &eatingAnimationScreen) {
    eatingAnimationScreen.loop(lastDelta);
  }

  serviceSave(urgentSave);
  screen.renderScreen(stateMachine.getCurrentScreen());

  delay(5);
  lastDelta = millis() - frameStartedAt;
}

#endif  // XIAOMIAO_FULL_GAME_V4
