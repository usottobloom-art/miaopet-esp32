#ifdef XIAOMIAO_FULL_GAME_V4

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <esp_heap_caps.h>

#include "Button2.h"
#include "VPetLCD/DisplayAdapter/TFT_eSPI_Displayadapter.h"
#include "VPetLCD/ESP32SpriteManager.h"
#include "VPetLCD/VPetLCD.h"
#include "features/PetRules.h"
#include "storage/FullSaveRepository.h"
#include "Time/FullTimeService.h"
#include "ui/FullGameUI.h"

namespace {

using namespace FullGame;

constexpr uint16_t DISPLAY_WIDTH = 160;
constexpr uint16_t DISPLAY_HEIGHT = 128;
constexpr uint8_t LCD_SCALE = 4;
constexpr uint8_t LCD_Y = 32;

constexpr uint8_t KEY_UP = 2;
constexpr uint8_t KEY_DOWN = 13;
constexpr uint8_t KEY_LEFT = 27;
constexpr uint8_t KEY_RIGHT = 35;
constexpr uint8_t KEY_A = 34;
constexpr uint8_t KEY_B = 12;
constexpr uint8_t BUZZER_PIN = 14;
constexpr uint8_t LIGHT_SENSOR_PIN = 36;
constexpr uint8_t BUZZER_CHANNEL = 0;

constexpr uint32_t SAVE_INTERVAL_MS = 10UL * 60UL * 1000UL;
constexpr uint32_t SAVE_DEBOUNCE_MS = 1000;
constexpr uint32_t FRAME_INTERVAL_MS = 67;

GameState game = {};
uint32_t saveSequence = 0;
FullSaveRepository saveRepository;
FullTimeService timeService;

TFT_eSPI tft;
TFT_eSprite frameBuffer(&tft);
TFT_eSPI_DisplayAdapter displayAdapter(
    &frameBuffer, DISPLAY_WIDTH, DISPLAY_HEIGHT);
ESP32SpriteManager spriteManager;
VPetLCD screen(&displayAdapter, &spriteManager, 40, 24);
VPetLCDMenuBar32p menuBar(7, 5, DISPLAY_WIDTH);
FullGameUI fullUi(&game, &timeService, &menuBar);

Button2 buttonUp(KEY_UP);
Button2 buttonDown(KEY_DOWN);
Button2 buttonLeft(KEY_LEFT);
Button2 buttonRight(KEY_RIGHT);
Button2 buttonA(KEY_A);
Button2 buttonB(KEY_B);

uint32_t buzzerStopAt = 0;
uint32_t lastSaveAt = 0;
uint32_t lastLogicAt = 0;
uint32_t lastScheduleAt = 0;
uint32_t lastFrameAt = 0;
uint32_t lastLoopAt = 0;
bool savePending = false;
bool urgentSavePending = false;
bool firstUsePending = false;

void playTone(uint16_t frequency, uint16_t durationMs) {
  if (game.volume == 0) {
    return;
  }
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

void markSavePending(bool urgent = false) {
  savePending = true;
  urgentSavePending = urgentSavePending || urgent;
}

void serviceSave(bool force = false) {
  const uint32_t now = millis();
  const bool pendingReady =
      savePending &&
      (urgentSavePending ||
       now - lastSaveAt >= SAVE_DEBOUNCE_MS);
  const bool periodic = now - lastSaveAt >= SAVE_INTERVAL_MS;
  if (!force && !pendingReady && !periodic) {
    return;
  }
  timeService.prepareForSave();
  if (saveRepository.save(game, saveSequence) ==
      SaveRepositoryResult::Ok) {
    savePending = false;
    urgentSavePending = false;
    lastSaveAt = now;
    Serial.print("[SAVE4] committed sequence=");
    Serial.println(saveSequence);
  } else {
    savePending = true;
    Serial.print("[SAVE4][ERROR] ");
    Serial.println(saveRepository.lastError());
  }
}

void handleKey(UiKey key, const char *name) {
  Serial.print("[KEY4] ");
  Serial.println(name);
  fullUi.handleKey(key);
  playTone(2200, 22);
}

void configureButtons() {
  buttonUp.setPressedHandler(
      [](Button2 &) { handleKey(UiKey::Up, "UP"); });
  buttonDown.setPressedHandler(
      [](Button2 &) { handleKey(UiKey::Down, "DOWN"); });
  buttonLeft.setPressedHandler(
      [](Button2 &) { handleKey(UiKey::Left, "LEFT"); });
  buttonRight.setPressedHandler(
      [](Button2 &) { handleKey(UiKey::Right, "RIGHT"); });
  buttonA.setPressedHandler(
      [](Button2 &) { handleKey(UiKey::Confirm, "A"); });
  buttonB.setPressedHandler(
      [](Button2 &) { handleKey(UiKey::Back, "B"); });
}

void pollButtons() {
  buttonUp.loop();
  buttonDown.loop();
  buttonLeft.loop();
  buttonRight.loop();
  buttonA.loop();
  buttonB.loop();
}

void configureDisplay() {
  for (uint8_t index = 0; index < 7; ++index) {
    menuBar.setIconOnIndex(index, index);
  }
  menuBar.setSelection(0);
  screen.setMenuBar(&menuBar);
  screen.setLCDPos(0, LCD_Y);
  screen.setLcdScale(LCD_SCALE);
}

void initializeGameState() {
  if (!saveRepository.begin()) {
    Serial.print("[SAVE4][ERROR] ");
    Serial.println(saveRepository.lastError());
    initializeGame(game, 0);
    firstUsePending = true;
    return;
  }
  if (saveRepository.load(game, saveSequence) ==
      SaveRepositoryResult::Ok) {
    normalizeGameState(game);
    const bool contentMigrated = migrateGameContent(game);
    Serial.print("[SAVE4] loaded sequence=");
    Serial.println(saveSequence);
    if (contentMigrated) {
      Serial.println("[SAVE4] public content version updated");
      markSavePending(true);
      serviceSave(true);
    }
    return;
  }

  initializeGame(game, 0);
  firstUsePending = true;
  Serial.println("[SAVE4] waiting for starter selection");
}

void serviceLogic() {
  const uint32_t now = millis();
  const uint32_t elapsedMs = now - lastLogicAt;
  if (elapsedMs < 60000UL) {
    return;
  }
  const uint32_t minutes = elapsedMs / 60000UL;
  lastLogicAt += minutes * 60000UL;
  advanceActivePet(game, minutes, true);
  markSavePending();
}

void serviceSchedule() {
  const uint32_t now = millis();
  if (now - lastScheduleAt < 1000UL) {
    return;
  }
  lastScheduleAt = now;
  if (!game.autoSleepEnabled) {
    return;
  }
  struct tm local = {};
  if (!timeService.getLocalTime(local)) {
    return;
  }
  PetState *pet = activePet(game);
  if (pet == nullptr) {
    return;
  }
  const bool scheduledSleep =
      local.tm_hour >= 22 || local.tm_hour < 8;
  if (scheduledSleep && pet->activity == Activity::Awake) {
    if (startRest(game, true) == RuleResult::Ok) {
      markSavePending();
    }
  } else if (!scheduledSleep &&
             pet->activity == Activity::AutoSleep) {
    wake(game);
    markSavePending();
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println();
  Serial.println("XiaoMiao Full VPet V4 starting");

  ledcSetup(BUZZER_CHANNEL, 2000, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);
  randomSeed(analogRead(LIGHT_SENSOR_PIN));
  initializeGameState();

  tft.init();
  tft.setRotation(3);
  tft.invertDisplay(false);
  tft.fillScreen(0x86CE);
  configureDisplay();
  configureButtons();
  timeService.begin(&game);
  if (firstUsePending) {
    fullUi.beginFirstUse();
  }

  const uint32_t now = millis();
  lastLogicAt = now;
  lastFrameAt = now;
  lastLoopAt = now;
  playTone(1800, 100);
  Serial.print("[DISPLAY4] ");
  Serial.print(tft.width());
  Serial.print('x');
  Serial.println(tft.height());
  Serial.print("[HEAP4] free=");
  Serial.println(
      heap_caps_get_free_size(MALLOC_CAP_8BIT));
  Serial.println("[READY4] V4 full game controller active");
}

void loop() {
  const uint32_t now = millis();
  const uint32_t delta = now - lastLoopAt;
  lastLoopAt = now;

  pollButtons();
  serviceBuzzer();
  timeService.loop();
  fullUi.update(delta);

  bool urgent = false;
  if (fullUi.consumeSaveRequest(urgent)) {
    markSavePending(urgent);
  }
  if (timeService.consumeStateChanged()) {
    const OfflineProgressReport &report =
        timeService.offlineReport();
    if (report.appliedMinutes > 0) {
      char value[24] = {};
      snprintf(value, sizeof(value), "离线%u分钟",
               report.appliedMinutes);
      fullUi.showExternalMessage("进度已恢复", value);
    }
    markSavePending(true);
  }
  bool syncSucceeded = false;
  if (timeService.consumeUserSyncResult(syncSucceeded)) {
    fullUi.showExternalMessage(
        "时间同步", syncSucceeded ? "成功" : "失败");
  }

  serviceLogic();
  serviceSchedule();
  serviceSave();

  if (now - lastFrameAt >= FRAME_INTERVAL_MS) {
    lastFrameAt = now;
    screen.renderScreen(&fullUi);
  }
  delay(2);
}

#endif  // XIAOMIAO_FULL_GAME_V4
