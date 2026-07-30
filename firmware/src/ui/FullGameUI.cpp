#include "FullGameUI.h"

#include <cstdio>
#include <cstring>

#include "../features/BattleSystem.h"
#include "../features/EvolutionRules.h"
#include "../features/PetRules.h"
#include "../visual/HomePropLayout.h"
#include "CompactDateLayout.h"
#include "UiCopy.h"

namespace FullGame {
namespace {

constexpr SpeciesId FAMILY_STARTERS[FAMILY_COUNT] = {
    0, 7, 14, 21, 28, 35};

// Keep the seven original top-level functions visible.  The top bar is the
// fast navigation layer; every entry opens a compact second-level action list.
constexpr uint8_t CATEGORY_COUNT = 7;
constexpr const char *CATEGORY_NAMES[CATEGORY_COUNT] = {
    "信息", "喂养", "训练", "战斗",
    "清洁", "休息", "系统"};
constexpr uint8_t CATEGORY_ITEM_COUNTS[CATEGORY_COUNT] = {
    2, 2, 1, 1, 2, 2, 5};
constexpr const char *CATEGORY_ITEMS[CATEGORY_COUNT][5] = {
    {"属性", "进化路线", "", "", ""},
    {"主食", "零食", "", "", ""},
    {UiCopy::TRAIN_ACTION, "", "", "", ""},
    {UiCopy::BATTLE_ACTION, "", "", "", ""},
    {"清理", "治疗", "", "", ""},
    {"睡眠", "作息22-08", "", "", ""},
    {"时间", "同步", "音量", "时区", "重新开始"},
};
constexpr const char *FAMILY_NAMES[FAMILY_COUNT] = {
    "龙光系", "大地系", "海洋系",
    "暗影系", "风木系", "机械系"};

void copyText(char *destination, size_t size,
              const char *source) {
  if (destination == nullptr || size == 0) {
    return;
  }
  snprintf(destination, size, "%s",
           source == nullptr ? "" : source);
}

const char *ruleMessage(RuleResult result) {
  switch (result) {
    case RuleResult::Ok:
      return "成功";
    case RuleResult::Sleeping:
      return "正在睡眠";
    case RuleResult::Injured:
      return "需要治疗";
    case RuleResult::AlreadyFull:
      return "已经满足";
    case RuleResult::PowerFull:
      return "力量已满";
    case RuleResult::InsufficientEnergy:
      return "体力不足";
    case RuleResult::InsufficientSatiety:
      return "饱腹不足";
    case RuleResult::NothingToClean:
      return "无需清理";
    case RuleResult::TreatmentNotNeeded:
      return "无需治疗";
    case RuleResult::SlotLocked:
      return "槽位锁定";
    case RuleResult::SlotEmpty:
      return "槽位为空";
    case RuleResult::CooldownActive:
      return "路线冷却";
    case RuleResult::NoPreviousForm:
      return "没有退化";
    default:
      return "条件不足";
  }
}

CheatKey toCheatKey(UiKey key) {
  switch (key) {
    case UiKey::Up:
      return CheatKey::Up;
    case UiKey::Down:
      return CheatKey::Down;
    case UiKey::Left:
      return CheatKey::Left;
    case UiKey::Right:
      return CheatKey::Right;
    case UiKey::Confirm:
      return CheatKey::A;
    case UiKey::Back:
      return CheatKey::B;
  }
  return CheatKey::A;
}

uint8_t utf8SequenceLength(uint8_t first) {
  if (first < 0x80) {
    return 1;
  }
  if ((first & 0xE0) == 0xC0) {
    return 2;
  }
  if ((first & 0xF0) == 0xE0) {
    return 3;
  }
  return 4;
}

uint8_t utf8CharacterCount(const char *text) {
  uint8_t count = 0;
  const uint8_t *cursor =
      reinterpret_cast<const uint8_t *>(text);
  while (cursor != nullptr && *cursor != 0) {
    cursor += utf8SequenceLength(*cursor);
    ++count;
  }
  return count;
}

void utf8Window(const char *text, uint8_t skip,
                uint8_t maximumCharacters,
                char *output, size_t outputSize) {
  if (outputSize == 0) {
    return;
  }
  output[0] = '\0';
  const uint8_t *cursor =
      reinterpret_cast<const uint8_t *>(text);
  while (cursor != nullptr && *cursor != 0 && skip > 0) {
    cursor += utf8SequenceLength(*cursor);
    --skip;
  }
  size_t written = 0;
  while (cursor != nullptr && *cursor != 0 &&
         maximumCharacters > 0) {
    const uint8_t length = utf8SequenceLength(*cursor);
    if (written + length + 1 > outputSize) {
      break;
    }
    memcpy(output + written, cursor, length);
    written += length;
    cursor += length;
    --maximumCharacters;
  }
  output[written] = '\0';
}

// Small, fixed UI props used by the 40x24 logical animation canvas.  Keeping
// them here avoids heap use and makes every effect deterministic on ESP32.
void drawTinyBitmap(VPetLCD *lcd, const uint8_t *rows,
                    uint8_t width, uint8_t height,
                    int8_t x, int8_t y, bool mirror,
                    uint16_t color) {
  for (uint8_t row = 0; row < height; ++row) {
    for (uint8_t column = 0; column < width; ++column) {
      const uint8_t sourceColumn =
          mirror ? width - 1U - column : column;
      if ((rows[row] & (1U << (width - 1U - sourceColumn))) == 0) {
        continue;
      }
      const int8_t pixelX = x + column;
      const int8_t pixelY = y + row;
      if (pixelX >= 0 && pixelX < 40 &&
          pixelY >= 8 && pixelY < 24) {
        lcd->drawPixelOnLCD(pixelX, pixelY, color);
      }
    }
  }
}

void drawMeal(VPetLCD *lcd, int8_t x, int8_t y,
              uint16_t color, MealStage stage) {
  TinySprite8 meal = {};
  if (!generateOriginalMeatSprite(stage, meal)) {
    return;
  }
  drawTinyBitmap(lcd, meal.rows, meal.width, meal.height,
                 x, y, false, color);
}

void drawCompactDate(VPetLCD *lcd, const struct tm &local,
                     int8_t x, int8_t y, uint16_t color) {
  uint8_t digits[8] = {};
  compactDateDigits(static_cast<uint16_t>(local.tm_year + 1900),
                    static_cast<uint8_t>(local.tm_mon + 1),
                    static_cast<uint8_t>(local.tm_mday), digits);
  for (uint8_t index = 0; index < 8; ++index) {
    lcd->drawSmallDigitOnLCD(digits[index],
                             x + COMPACT_DATE_DIGIT_X[index],
                             y, color);
  }
  for (uint8_t index = 0; index < 2; ++index) {
    const int8_t separatorX =
        static_cast<int8_t>(x + COMPACT_DATE_HYPHEN_X[index]);
    lcd->drawPixelOnLCD(separatorX, y + 2, color);
    lcd->drawPixelOnLCD(separatorX + 1, y + 2, color);
  }
}

void drawClassicPoop(VPetLCD *lcd, int8_t x, int8_t y,
                     uint8_t frame, uint16_t color) {
  TinySprite8 poop = {};
  if (!generateClassicPoopSprite(frame, poop)) {
    return;
  }
  drawTinyBitmap(lcd, poop.rows, poop.width, poop.height,
                 x, y, false, color);
}

void drawTrainingSlime(VPetLCD *lcd, int8_t x, int8_t y,
                       uint8_t frame, bool hit,
                       uint16_t color) {
  static constexpr uint8_t SLIME_HIGH[7] = {
      0b00111000, 0b01111100, 0b11111110, 0b11010110,
      0b11111110, 0b10111010, 0b01000100};
  static constexpr uint8_t SLIME_LOW[7] = {
      0b00000000, 0b00000000, 0b01111100, 0b11111110,
      0b11010110, 0b11111110, 0b01000100};
  static constexpr uint8_t SLIME_HIT[7] = {
      0b00000000, 0b00000000, 0b10000010, 0b01111100,
      0b11111110, 0b10111010, 0b01000100};
  drawTinyBitmap(lcd,
                 hit ? SLIME_HIT
                     : (frame == 0 ? SLIME_HIGH : SLIME_LOW),
                 8, 7, x, y, false, color);
}

void drawImpact(VPetLCD *lcd, int8_t x, int8_t y,
                uint16_t color) {
  // One stable contact mark, not a particle effect.
  lcd->drawPixelOnLCD(x, y - 2, color);
  lcd->drawPixelOnLCD(x, y + 2, color);
  lcd->drawPixelOnLCD(x - 2, y, color);
  lcd->drawPixelOnLCD(x + 2, y, color);
  lcd->drawPixelOnLCD(x - 1, y - 1, color);
  lcd->drawPixelOnLCD(x + 1, y + 1, color);
}

void drawMedicine(VPetLCD *lcd, int8_t x, int8_t y,
                  uint16_t color) {
  for (int8_t offset = -2; offset <= 2; ++offset) {
    lcd->drawPixelOnLCD(x + offset, y, color);
    lcd->drawPixelOnLCD(x, y + offset, color);
  }
}

void drawSleepMark(VPetLCD *lcd, uint8_t frame,
                   uint16_t color) {
  const int8_t y = static_cast<int8_t>(9 + (frame & 1U));
  for (int8_t x = 31; x <= 34; ++x) {
    lcd->drawPixelOnLCD(x, y, color);
    lcd->drawPixelOnLCD(x, y + 4, color);
  }
  lcd->drawPixelOnLCD(34, y + 1, color);
  lcd->drawPixelOnLCD(33, y + 2, color);
  lcd->drawPixelOnLCD(32, y + 3, color);
}

void drawWaterBand(VPetLCD *lcd, int8_t leadingX,
                   uint8_t phase, uint16_t color) {
  // A narrow band advances left-to-right. Alternating horizontal streaks and
  // the wavy leading edge make this read as rinsing water on a 1-bit screen.
  for (int8_t x = leadingX - 7; x <= leadingX; ++x) {
    if (x < 0 || x >= 40) {
      continue;
    }
    for (int8_t y = 9; y < 24; ++y) {
      const bool leadingEdge =
          x == leadingX - ((y + phase) & 1U);
      const bool streak = ((y + phase) % 4U) == 0U &&
                          ((x + phase) & 1U) == 0U;
      if (leadingEdge || streak) {
        lcd->drawPixelOnLCD(x, y, color);
      }
    }
  }
}

void drawEgg(VPetLCD *lcd, int8_t x, int8_t y,
             bool cracked, uint16_t color) {
  static constexpr uint8_t EGG[14] = {
      0b00011000, 0b00100100, 0b01000010, 0b01010010,
      0b10000001, 0b10000101, 0b10000001, 0b10000001,
      0b10001001, 0b10000001, 0b01000010, 0b01000010,
      0b00100100, 0b00011000};
  drawTinyBitmap(lcd, EGG, 8, 14, x, y, false, color);
  if (cracked) {
    lcd->drawPixelOnLCD(x + 4, y + 4, color);
    lcd->drawPixelOnLCD(x + 3, y + 5, color);
    lcd->drawPixelOnLCD(x + 4, y + 6, color);
    lcd->drawPixelOnLCD(x + 3, y + 7, color);
  }
}

}  // namespace

FullGameUI::FullGameUI(GameState *game,
                       FullTimeService *timeService,
                       VPetLCDMenuBar32p *menuBar)
    : game_(game),
      timeService_(timeService),
      menuBar_(menuBar) {
  setUpdateIntervallTime(80);
}

void FullGameUI::beginFirstUse() {
  starterCursor_ = 0;
  selection_ = 0;
  page_ = Page::StarterSelect;
}

void FullGameUI::enterPage(Page page) {
  page_ = page;
  selection_ = 0;
  if (page != Page::Home) {
    cheatCode_.reset();
  }
}

void FullGameUI::requestSave(bool urgent) {
  saveRequested_ = true;
  urgentSaveRequested_ = urgentSaveRequested_ || urgent;
}

bool FullGameUI::consumeSaveRequest(bool &urgent) {
  if (!saveRequested_) {
    return false;
  }
  urgent = urgentSaveRequested_;
  saveRequested_ = false;
  urgentSaveRequested_ = false;
  return true;
}

void FullGameUI::showMessage(const char *line1,
                             const char *line2,
                             Page returnPage) {
  copyText(messageLine1_, sizeof(messageLine1_), line1);
  copyText(messageLine2_, sizeof(messageLine2_), line2);
  returnPage_ = returnPage;
  page_ = Page::Message;
}

void FullGameUI::showExternalMessage(const char *line1,
                                     const char *line2) {
  showMessage(line1, line2, Page::Home);
}

void FullGameUI::showClock(Page returnPage) {
  returnPage_ = returnPage;
  page_ = Page::Clock;
}

void FullGameUI::startAnimation(AnimationKind kind,
                                uint32_t durationMs,
                                Page returnPage,
                                bool urgent) {
  const bool transformation =
      kind == AnimationKind::Evolve ||
      kind == AnimationKind::Fuse ||
      kind == AnimationKind::Degenerate ||
      kind == AnimationKind::Unfuse;
  if (!transformation) {
    animationFromSpecies_ = INVALID_SPECIES_ID;
  }
  animation_ = kind;
  animationElapsedMs_ = 0;
  animationDurationMs_ = durationMs;
  returnPage_ = returnPage;
  page_ = Page::Animation;
  requestSave(urgent);
}

void FullGameUI::update(uint32_t deltaMs) {
  cheatCode_.advance(deltaMs);
  if (page_ == Page::Animation) {
    animationElapsedMs_ += deltaMs;
    if (animationElapsedMs_ >= animationDurationMs_) {
      animation_ = AnimationKind::None;
      animationFromSpecies_ = INVALID_SPECIES_ID;
      page_ = returnPage_;
    }
  }
}

void FullGameUI::handleKey(UiKey key) {
  if (game_ == nullptr) {
    return;
  }
  if (page_ == Page::Animation) {
    if (key == UiKey::Back || key == UiKey::Confirm) {
      animationElapsedMs_ = animationDurationMs_;
    }
    return;
  }
  if (page_ == Page::Message) {
    if (key == UiKey::Back || key == UiKey::Confirm) {
      page_ = returnPage_;
    }
    return;
  }
  if (page_ == Page::Clock) {
    if (key == UiKey::Back || key == UiKey::Confirm) {
      page_ = returnPage_;
    }
    return;
  }
  switch (page_) {
    case Page::StarterSelect:
      handleStarterSelect(key);
      break;
    case Page::Home:
      {
        const CheatCodeStep cheat =
            cheatCode_.feed(toCheatKey(key));
        if (cheat.activated) {
          PetState *pet = activePet(*game_);
          if (pet != nullptr) {
            pet->energy = Balance::STAT_MAX;
            requestSave(true);
            showMessage("作弊码生效", "体力已补满",
                        Page::Home);
          }
          return;
        }
        if (!cheat.suppressKey) {
          handleHome(key);
        }
      }
      break;
    case Page::Category:
      handleCategory(key);
      break;
    case Page::Status:
      handleStatus(key);
      break;
    case Page::Food:
      handleFood(key);
      break;
    case Page::Routes:
      handleRoutes(key);
      break;
    case Page::Slots:
      handleSlots(key);
      break;
    case Page::Dex:
      handleDex(key);
      break;
    case Page::Rest:
      handleRest(key);
      break;
    case Page::Settings:
      handleSettings(key);
      break;
    case Page::Clock:
      break;
    case Page::ResetConfirm:
      handleResetConfirm(key);
      break;
    default:
      break;
  }
}

void FullGameUI::handleHome(UiKey key) {
  if (key == UiKey::Back) {
    showClock(Page::Home);
    return;
  }
  if (key == UiKey::Left || key == UiKey::Up) {
    mainSelection_ =
        mainSelection_ == 0 ? CATEGORY_COUNT - 1
                            : mainSelection_ - 1;
    menuBar_->setSelection(mainSelection_);
    return;
  }
  if (key == UiKey::Right || key == UiKey::Down) {
    mainSelection_ =
        (mainSelection_ + 1) % CATEGORY_COUNT;
    menuBar_->setSelection(mainSelection_);
    return;
  }
  if (key == UiKey::Confirm) {
    enterPage(Page::Category);
  }
}

void FullGameUI::handleStarterSelect(UiKey key) {
  if (key == UiKey::Left || key == UiKey::Up) {
    starterCursor_ =
        starterCursor_ == 0 ? FAMILY_COUNT - 1
                            : starterCursor_ - 1;
  } else if (key == UiKey::Right || key == UiKey::Down) {
    starterCursor_ = (starterCursor_ + 1) % FAMILY_COUNT;
  } else if (key == UiKey::Confirm) {
    selectStarter(FAMILY_STARTERS[starterCursor_]);
  }
}

void FullGameUI::handleCategory(UiKey key) {
  const uint8_t count = CATEGORY_ITEM_COUNTS[mainSelection_];
  if (key == UiKey::Back) {
    enterPage(Page::Home);
  } else if (key == UiKey::Up) {
    selection_ = selection_ == 0 ? count - 1 : selection_ - 1;
  } else if (key == UiKey::Down) {
    selection_ = (selection_ + 1) % count;
  } else if (mainSelection_ == 6 &&
             (key == UiKey::Left || key == UiKey::Right)) {
    const int8_t direction =
        key == UiKey::Right ? 1 : -1;
    if (selection_ == 2) {
      const int16_t volume =
          static_cast<int16_t>(game_->volume) + direction;
      game_->volume = volume < 0 ? 0
                      : volume > 10 ? 10
                                    : volume;
      requestSave();
    } else if (selection_ == 3) {
      const int16_t timezone =
          game_->timezoneMinutes + direction * 30;
      if (timezone >= -12 * 60 && timezone <= 14 * 60) {
        game_->timezoneMinutes = timezone;
        requestSave();
      }
    }
  } else if (key == UiKey::Confirm) {
    activateCategoryItem();
  }
}

void FullGameUI::handleResetConfirm(UiKey key) {
  if (key == UiKey::Back) {
    enterPage(Page::Category);
  } else if (key == UiKey::Left || key == UiKey::Right ||
             key == UiKey::Up || key == UiKey::Down) {
    selection_ = 1 - selection_;
  } else if (key == UiKey::Confirm) {
    if (selection_ == 0) {
      enterPage(Page::Category);
    } else {
      beginFirstUse();
    }
  }
}

void FullGameUI::handleStatus(UiKey key) {
  if (key == UiKey::Back) {
    enterPage(Page::Category);
  } else if (key == UiKey::Left) {
    statusPage_ = statusPage_ == 0 ? 2 : statusPage_ - 1;
  } else if (key == UiKey::Right) {
    statusPage_ = (statusPage_ + 1) % 3;
  }
}

void FullGameUI::handleFood(UiKey key) {
  if (key == UiKey::Back) {
    enterPage(Page::Category);
    return;
  }
  if (key == UiKey::Up || key == UiKey::Left) {
    selection_ = selection_ == 0 ? 2 : selection_ - 1;
    return;
  }
  if (key == UiKey::Down || key == UiKey::Right) {
    selection_ = (selection_ + 1) % 3;
    return;
  }
  if (key != UiKey::Confirm) {
    return;
  }
  const RuleResult result =
      selection_ == 0 ? feed(*game_, FoodKind::Meal)
      : selection_ == 1 ? feed(*game_, FoodKind::Snack)
                        : treat(*game_);
  if (result != RuleResult::Ok) {
    showMessage(selection_ == 2 ? "治疗" : "喂食",
                ruleMessage(result), Page::Food);
    return;
  }
  startAnimation(selection_ == 2 ? AnimationKind::Treat
                                 : AnimationKind::Feed,
                 selection_ == 2 ? 1000 : 1200,
                 Page::Food);
}

void FullGameUI::finishTraining() {
  const TrainingResult result =
      train(*game_);
  if (result.result != RuleResult::Ok) {
    showMessage("训练", ruleMessage(result.result),
                Page::Category);
    return;
  }
  char value[20] = {};
  snprintf(value, sizeof(value), "力量+%u",
           result.powerGain);
  copyText(messageLine1_, sizeof(messageLine1_), "训练完成");
  copyText(messageLine2_, sizeof(messageLine2_), value);
  startAnimation(AnimationKind::Train, 1100,
                 Page::Category);
}

void FullGameUI::finishBattle() {
  if (!isValidSpeciesId(battleOpponent_)) {
    showMessage("战斗", "没有对手", Page::Category);
    return;
  }
  BattleSession session = {};
  session.opponent = battleOpponent_;
  session.attempt.randomPercent =
      static_cast<uint8_t>(nextGameRandom(*game_) % 100UL);
  const BattleSessionResult result =
      runBattle(*game_, session);
  if (result.result != RuleResult::Ok) {
    showMessage("战斗", ruleMessage(result.result),
                Page::Category);
    return;
  }
  startAnimation(result.settlement.won
                     ? AnimationKind::BattleWin
                     : AnimationKind::BattleLose,
                 1400, Page::Category);
}

const EvolutionEdge *FullGameUI::selectedRoute(
    RouteKind &kind) const {
  kind = RouteKind::Normal;
  const PetState *pet = activePet(*game_);
  if (pet == nullptr) {
    return nullptr;
  }
  const size_t normal =
      countPlayableOutgoingEdges(pet->speciesId,
                                 RouteKind::Normal);
  if (routeIndex_ < normal) {
    return playableOutgoingEdgeAt(
        pet->speciesId, RouteKind::Normal, routeIndex_);
  }
  kind = RouteKind::Fusion;
  return playableOutgoingEdgeAt(
      pet->speciesId, RouteKind::Fusion,
      routeIndex_ - normal);
}

void FullGameUI::handleRoutes(UiKey key) {
  const PetState *pet = activePet(*game_);
  const SpeciesId sourceSpecies =
      pet == nullptr ? INVALID_SPECIES_ID : pet->speciesId;
  const size_t count =
      pet == nullptr
          ? 0
          : countPlayableOutgoingEdges(
                pet->speciesId, RouteKind::Normal) +
                countPlayableOutgoingEdges(
                    pet->speciesId, RouteKind::Fusion);
  if (key == UiKey::Back) {
    enterPage(Page::Category);
    return;
  }
  if (key == UiKey::Left && count > 0) {
    routeIndex_ =
        routeIndex_ == 0
            ? static_cast<uint8_t>(count - 1)
            : routeIndex_ - 1;
    return;
  }
  if (key == UiKey::Right && count > 0) {
    routeIndex_ =
        static_cast<uint8_t>((routeIndex_ + 1) % count);
    return;
  }
  if (key == UiKey::Up) {
    const bool fused =
        pet != nullptr && pet->fusionPartnerSlot >= 0;
    const RuleResult result =
        fused ? unfuseActivePet(*game_)
              : degenerateActivePet(*game_, 30);
    if (result == RuleResult::Ok) {
      animationFromSpecies_ = sourceSpecies;
      routeIndex_ = 0;
      startAnimation(
          fused ? AnimationKind::Unfuse
                : AnimationKind::Degenerate,
          1900, Page::Routes, true);
    } else {
      showMessage(fused ? "解除合体" : "退化",
                  ruleMessage(result), Page::Routes);
    }
    return;
  }
  if (key != UiKey::Confirm || count == 0) {
    return;
  }
  RouteKind kind = RouteKind::Normal;
  const EvolutionEdge *edge = selectedRoute(kind);
  if (edge == nullptr) {
    return;
  }
  const EvolutionCheck check =
      evaluateEvolution(*game_, *edge);
  if (!check.ready()) {
    showMessage("路线", "条件未满足", Page::Routes);
    return;
  }
  const RuleResult result = applyEvolution(*game_, check);
  if (result != RuleResult::Ok) {
    showMessage("路线", ruleMessage(result), Page::Routes);
    return;
  }
  animationFromSpecies_ = sourceSpecies;
  routeIndex_ = 0;
  startAnimation(
      kind == RouteKind::Fusion ? AnimationKind::Fuse
                                : AnimationKind::Evolve,
      kind == RouteKind::Fusion ? 3400 : 2600,
      Page::Routes, true);
}

void FullGameUI::handleSlots(UiKey key) {
  if (key == UiKey::Back) {
    enterPage(Page::Category);
  } else if (key == UiKey::Left) {
    slotCursor_ =
        slotCursor_ == 0 ? Balance::SLOT_COUNT - 1
                         : slotCursor_ - 1;
  } else if (key == UiKey::Right) {
    slotCursor_ =
        (slotCursor_ + 1) % Balance::SLOT_COUNT;
  } else if (key == UiKey::Up) {
    hatchFamily_ =
        hatchFamily_ == 0 ? FAMILY_COUNT - 1
                          : hatchFamily_ - 1;
  } else if (key == UiKey::Down) {
    hatchFamily_ = (hatchFamily_ + 1) % FAMILY_COUNT;
  } else if (key == UiKey::Confirm) {
    SlotState &slot = game_->slots[slotCursor_];
    RuleResult result = RuleResult::Ok;
    if (!slot.occupied) {
      result = hatchPetInSlot(
          *game_, slotCursor_, FAMILY_STARTERS[hatchFamily_]);
      if (result == RuleResult::Ok) {
        startAnimation(AnimationKind::Hatch, 2300,
                       Page::Slots, true);
        return;
      }
    } else {
      result = switchActiveSlot(*game_, slotCursor_);
      if (result == RuleResult::Ok) {
        startAnimation(AnimationKind::Slot, 500,
                       Page::Slots, true);
        return;
      }
    }
    showMessage("槽位", ruleMessage(result), Page::Slots);
  }
}

void FullGameUI::handleDex(UiKey key) {
  size_t current = playableIndexOf(dexCursor_);
  if (current == PLAYABLE_SPECIES_COUNT) {
    const SpeciesId fallback = playableFallbackFor(dexCursor_);
    current = playableIndexOf(fallback);
    dexCursor_ = current < PLAYABLE_SPECIES_COUNT
                     ? fallback
                     : playableSpeciesAt(0);
  }
  if (key == UiKey::Back) {
    enterPage(Page::Category);
  } else if (key == UiKey::Left) {
    current = current == 0 ? PLAYABLE_SPECIES_COUNT - 1
                           : current - 1;
    dexCursor_ = playableSpeciesAt(current);
  } else if (key == UiKey::Right) {
    dexCursor_ = playableSpeciesAt(
        (current + 1) % PLAYABLE_SPECIES_COUNT);
  } else if (key == UiKey::Up || key == UiKey::Down) {
    const int8_t direction =
        key == UiKey::Up ? -1 : 1;
    for (size_t attempts = 0;
         attempts < PLAYABLE_SPECIES_COUNT;
         ++attempts) {
      current = static_cast<size_t>(
          (static_cast<int32_t>(current) +
           static_cast<int32_t>(PLAYABLE_SPECIES_COUNT) +
           direction) %
          static_cast<int32_t>(PLAYABLE_SPECIES_COUNT));
      const SpeciesId candidate = playableSpeciesAt(current);
      if (dexSeen(*game_, candidate)) {
        dexCursor_ = candidate;
        break;
      }
    }
  }
}

void FullGameUI::handleRest(UiKey key) {
  if (key == UiKey::Back) {
    enterPage(Page::Category);
  } else if (key == UiKey::Up || key == UiKey::Down ||
             key == UiKey::Left || key == UiKey::Right) {
    selection_ = 1 - selection_;
  } else if (key == UiKey::Confirm) {
    if (selection_ == 1) {
      game_->autoSleepEnabled = !game_->autoSleepEnabled;
      PetState *pet = activePet(*game_);
      if (!game_->autoSleepEnabled && pet != nullptr &&
          pet->activity == Activity::AutoSleep) {
        wake(*game_);
      }
      requestSave();
      showMessage("夜间作息",
                  game_->autoSleepEnabled ? "22-08 开" : "已关闭",
                  Page::Rest);
      return;
    }
    PetState *pet = activePet(*game_);
    const bool sleeping =
        pet != nullptr && pet->activity != Activity::Awake;
    const RuleResult result =
        sleeping ? wake(*game_) : startRest(*game_, false);
    if (result == RuleResult::Ok) {
      startAnimation(sleeping ? AnimationKind::Wake
                              : AnimationKind::Sleep,
                     800, Page::Rest);
    } else {
      showMessage("休息", ruleMessage(result), Page::Rest);
    }
  }
}

void FullGameUI::handleSettings(UiKey key) {
  if (key == UiKey::Back) {
    enterPage(Page::Home);
    return;
  }
  if (key == UiKey::Up) {
    selection_ = selection_ == 0 ? 3 : selection_ - 1;
    return;
  }
  if (key == UiKey::Down) {
    selection_ = (selection_ + 1) % 4;
    return;
  }
  if (key == UiKey::Left || key == UiKey::Right) {
    const int8_t direction =
        key == UiKey::Right ? 1 : -1;
    if (selection_ == 2) {
      int16_t volume =
          static_cast<int16_t>(game_->volume) + direction;
      game_->volume =
          volume < 0 ? 0 : (volume > 10 ? 10 : volume);
      requestSave();
    } else if (selection_ == 3) {
      int16_t timezone =
          game_->timezoneMinutes + direction * 30;
      if (timezone >= -12 * 60 && timezone <= 14 * 60) {
        game_->timezoneMinutes = timezone;
        requestSave();
      }
    }
    return;
  }
  if (key == UiKey::Confirm && selection_ == 1) {
    if (timeService_ != nullptr &&
        timeService_->requestProvisioning()) {
      showMessage(timeService_->accessPointName(),
                  timeService_->accessPointPassword(),
                  Page::Settings);
    } else {
      showMessage("同步", "正在连接", Page::Settings);
    }
  }
}

void FullGameUI::activateCategoryItem() {
  if (mainSelection_ == 0) {
    if (selection_ == 0) {
      enterPage(Page::Status);
    } else {
      routeIndex_ = 0;
      enterPage(Page::Routes);
    }
    return;
  }

  if (mainSelection_ == 1) {
    const RuleResult result =
        feed(*game_, selection_ == 0 ? FoodKind::Meal
                                     : FoodKind::Snack);
    if (result == RuleResult::Ok) {
      // The original GitHub animation is five frames at the library's
      // 500 ms screen interval.
      startAnimation(AnimationKind::Feed, 2500,
                     Page::Category);
    } else {
      showMessage(CATEGORY_ITEMS[mainSelection_][selection_],
                  ruleMessage(result), Page::Category);
    }
    return;
  }

  if (mainSelection_ == 2) {
    finishTraining();
    return;
  }

  if (mainSelection_ == 3) {
    battleOpponent_ = chooseBattleOpponent();
    finishBattle();
    return;
  }

  if (mainSelection_ == 4) {
    const RuleResult result =
        selection_ == 0 ? clean(*game_) : treat(*game_);
    if (result == RuleResult::Ok) {
      startAnimation(selection_ == 0 ? AnimationKind::Clean
                                     : AnimationKind::Treat,
                     1100, Page::Category);
    } else {
      showMessage(CATEGORY_ITEMS[mainSelection_][selection_],
                  ruleMessage(result), Page::Category);
    }
    return;
  }

  if (mainSelection_ == 5) {
    if (selection_ == 1) {
      game_->autoSleepEnabled = !game_->autoSleepEnabled;
      PetState *pet = activePet(*game_);
      if (!game_->autoSleepEnabled && pet != nullptr &&
          pet->activity == Activity::AutoSleep) {
        wake(*game_);
      }
      requestSave();
      showMessage("夜间作息",
                  game_->autoSleepEnabled ? "22-08 开" : "已关闭",
                  Page::Category);
      return;
    }
    PetState *pet = activePet(*game_);
    const bool sleeping =
        pet != nullptr && pet->activity != Activity::Awake;
    const RuleResult result =
        sleeping ? wake(*game_) : startRest(*game_, false);
    if (result == RuleResult::Ok) {
      startAnimation(sleeping ? AnimationKind::Wake
                              : AnimationKind::Sleep,
                     800, Page::Category);
    } else {
      showMessage("休息", ruleMessage(result), Page::Category);
    }
    return;
  }

  // System: time, Wi-Fi/NTP sync, volume, timezone and reset.
  if (selection_ == 0) {
    showClock(Page::Category);
  } else if (selection_ == 1) {
    if (timeService_ != nullptr &&
        timeService_->requestProvisioning()) {
      showMessage(timeService_->accessPointName(),
                  timeService_->accessPointPassword(),
                  Page::Category);
    } else {
      showMessage("时间同步", "正在连接",
                  Page::Category);
    }
  } else if (selection_ == 4) {
    selection_ = 0;
    page_ = Page::ResetConfirm;
  }
}

void FullGameUI::selectStarter(SpeciesId starter) {
  startNewGamePreservingSettings(*game_, starter);
  mainSelection_ = 0;
  menuBar_->setSelection(0);
  startAnimation(AnimationKind::Hatch, 2200,
                 Page::Home, true);
}

void FullGameUI::draw(VPetLCD *lcd) {
  switch (page_) {
    case Page::StarterSelect:
      drawStarterSelect(lcd);
      break;
    case Page::Home:
      drawHome(lcd);
      break;
    case Page::Category:
      drawCategory(lcd);
      break;
    case Page::Status:
      drawStatus(lcd);
      break;
    case Page::Food:
      drawFood(lcd);
      break;
    case Page::Routes:
      drawRoutes(lcd);
      break;
    case Page::Slots:
      drawSlots(lcd);
      break;
    case Page::Dex:
      drawDex(lcd);
      break;
    case Page::Rest:
      drawRest(lcd);
      break;
    case Page::Settings:
      drawSettings(lcd);
      break;
    case Page::Clock:
      drawClock(lcd);
      break;
    case Page::ResetConfirm:
      drawResetConfirm(lcd);
      break;
    case Page::Message:
      drawMessage(lcd);
      break;
    case Page::Animation:
      drawAnimation(lcd);
      break;
  }
}

void FullGameUI::drawPet(VPetLCD *lcd, SpeciesId species,
                         PetPose pose, uint8_t frame,
                         int8_t x, int8_t y,
                         HorizontalFacing facing) {
  PetSprite16 sprite = {};
  if (generatePetSprite(species, pose, frame, sprite)) {
    lcd->draw16BitArray(
        sprite.rows, x, y,
        petSpriteMirrorForFacing(facing), pixelColor);
  }
}

void FullGameUI::drawBattleEnemy(VPetLCD *lcd, PetPose pose,
                                 uint8_t frame, int8_t x,
                                 int8_t y) {
  PetSprite16 sprite = {};
  if (generateBattleEnemySprite(pose, frame, sprite)) {
    // The dedicated source is authored facing left toward the player.
    lcd->draw16BitArray(sprite.rows, x, y, false, pixelColor);
  }
}

void FullGameUI::drawName(VPetLCD *lcd, const char *name,
                          int8_t y) {
  const uint8_t count = utf8CharacterCount(name);
  const uint8_t pages =
      count <= 4 ? 1 : static_cast<uint8_t>((count + 3) / 4);
  const uint8_t page =
      pages == 1 ? 0
                 : static_cast<uint8_t>(
                       (millis() / 1200UL) % pages);
  char window[24] = {};
  utf8Window(name, page * 4, 4, window, sizeof(window));
  lcd->drawUtf8TextOnLCD(window, 2, y, pixelColor);
}

void FullGameUI::drawStarterSelect(VPetLCD *lcd) {
  lcd->drawUtf8TextOnLCD("选择伙伴", 0, 0, pixelColor);
  const SpeciesId starter = FAMILY_STARTERS[starterCursor_];
  const uint8_t frame =
      static_cast<uint8_t>((millis() / 320UL) & 1U);
  drawPet(lcd, starter, PetPose::Happy, frame,
          0, 8);
  const SpeciesDefinition *species = speciesById(starter);
  if (species != nullptr) {
    lcd->drawUtf8TextOnLCD(species->nameZh,
                           14, 8, pixelColor);
  }
  lcd->drawUtf8TextOnLCD(FAMILY_NAMES[starterCursor_],
                         14, 16, pixelColor);
}

void FullGameUI::drawCategory(VPetLCD *lcd) {
  // Original V-pet hierarchy: a small title and a two-row arrow selector.
  // The selected top icon already identifies the category, so no phone-like
  // 16-pixel headline or framed card is needed here.
  lcd->drawUtf8TextOnLCD(
      CATEGORY_NAMES[mainSelection_], 0, 0, pixelColor);
  const uint8_t count = CATEGORY_ITEM_COUNTS[mainSelection_];
  const uint8_t first = static_cast<uint8_t>((selection_ / 2U) * 2U);
  for (uint8_t row = 0; row < 2; ++row) {
    const uint8_t index = first + row;
    if (index >= count) {
      continue;
    }
    char item[40] = {};
    copyText(item, sizeof(item),
             CATEGORY_ITEMS[mainSelection_][index]);
    if (mainSelection_ == 5 && index == 0) {
      const PetState *pet = activePet(*game_);
      if (pet != nullptr && pet->activity != Activity::Awake) {
        copyText(item, sizeof(item), "唤醒");
      }
    } else if (mainSelection_ == 5 && index == 1) {
      copyText(item, sizeof(item),
               game_->autoSleepEnabled ? "作息开启" : "作息关闭");
    } else if (mainSelection_ == 6 && index == 2) {
      snprintf(item, sizeof(item), "音量%u", game_->volume);
    } else if (mainSelection_ == 6 && index == 3) {
      const int16_t minutes = game_->timezoneMinutes;
      snprintf(item, sizeof(item), "时区%c%u",
               minutes >= 0 ? '+' : '-',
               static_cast<unsigned>(
                   (minutes >= 0 ? minutes : -minutes) / 60));
    } else if (mainSelection_ == 6 && index == 4) {
      copyText(item, sizeof(item), "重置");
    }
    if (index == selection_) {
      lcd->drawSymbol(SYMBOL_ARROW, 0, 8 + row * 8,
                      false, pixelColor);
    }
    lcd->drawUtf8TextOnLCD(item, 8, 8 + row * 8,
                           pixelColor);
  }
}

void FullGameUI::drawResetConfirm(VPetLCD *lcd) {
  lcd->drawLargeUtf8TextOnLCD("重置", 4, 0, pixelColor);
  lcd->drawUtf8TextOnLCD(
      selection_ == 0 ? "取消" : "确定",
      12, 16, pixelColor);
}

void FullGameUI::drawHome(VPetLCD *lcd) {
  const PetState *pet = activePet(*game_);
  if (pet == nullptr) {
    lcd->drawUtf8TextOnLCD("槽位为空", 2, 0, pixelColor);
    return;
  }
  if (pet->activity == Activity::Awake) {
    // Classic handheld-pet behaviour: cross the whole playfield, pause at
    // each edge to wriggle/breathe, then turn around. Feet stay on one floor;
    // the authored frames provide the motion instead of vertical bobbing.
    constexpr uint32_t PAUSE_MS = 1800UL;
    constexpr uint32_t TRAVEL_MS = 5200UL;
    constexpr uint32_t HALF_CYCLE_MS = PAUSE_MS + TRAVEL_MS;
    constexpr uint32_t CYCLE_MS = HALF_CYCLE_MS * 2UL;
    const uint32_t phase = millis() % CYCLE_MS;
    const bool returning = phase >= HALF_CYCLE_MS;
    const uint32_t halfPhase = phase % HALF_CYCLE_MS;
    const bool paused = halfPhase < PAUSE_MS;
    const uint32_t travelPhase =
        paused ? 0 : halfPhase - PAUSE_MS;
    const int8_t travelLimit =
        homeTravelMaxXForPoops(pet->poopCount);
    const int8_t distance = paused
        ? 0
        : static_cast<int8_t>(
              (travelPhase * travelLimit) / TRAVEL_MS);
    const int8_t x =
        returning ? travelLimit - distance : distance;
    const PetPose pose = paused ? PetPose::Idle : PetPose::Walk;
    const uint8_t frame = static_cast<uint8_t>(
        (millis() / (paused ? 460UL : 260UL)) & 1U);
    const HorizontalFacing facing =
        homeTravelFacing(returning);
    // Direction is semantic and hardware-calibrated in SpriteFacing.h. This
    // keeps home movement and combat from acquiring opposite mirror rules.
    drawPet(lcd, pet->speciesId, pose, frame,
            x, 7, facing);
  } else {
    const uint8_t sleepFrame =
        static_cast<uint8_t>((millis() / 700UL) & 1U);
    const int8_t sleepX =
        homeTravelMaxXForPoops(pet->poopCount) < 12
            ? homeTravelMaxXForPoops(pet->poopCount)
            : 12;
    drawPet(lcd, pet->speciesId, PetPose::Sleep,
            sleepFrame, sleepX, 6);
    drawSleepMark(lcd, sleepFrame, pixelColor);
  }
  const uint8_t poopCount =
      boundedHomePoopCount(pet->poopCount);
  const bool poopFrame = ((millis() / 600UL) & 1U) != 0U;
  for (uint8_t poop = 0; poop < poopCount; ++poop) {
    drawClassicPoop(lcd, homePoopX(poop), homePoopY(poop),
                    static_cast<uint8_t>(poopFrame), pixelColor);
  }
}

void FullGameUI::drawStatus(VPetLCD *lcd) {
  const PetState *pet = activePet(*game_);
  if (pet == nullptr) {
    return;
  }
  char value[24] = {};
  if (statusPage_ == 0) {
    snprintf(value, sizeof(value), "饱腹 %u", pet->satiety);
    lcd->drawUtf8TextOnLCD(value, 0, 0, pixelColor);
    snprintf(value, sizeof(value), "力量 %u", pet->power);
    lcd->drawUtf8TextOnLCD(value, 0, 8, pixelColor);
    snprintf(value, sizeof(value), "心情 %u", pet->mood);
  } else if (statusPage_ == 1) {
    snprintf(value, sizeof(value), "体力 %u", pet->energy);
    lcd->drawUtf8TextOnLCD(value, 0, 0, pixelColor);
    snprintf(value, sizeof(value), "清洁 %u", pet->cleanliness);
    lcd->drawUtf8TextOnLCD(value, 0, 8, pixelColor);
    snprintf(value, sizeof(value), "经验 %u", pet->experience);
  } else if (statusPage_ == 2) {
    const uint16_t rate =
        pet->battleCount == 0
            ? 0
            : static_cast<uint32_t>(pet->winCount) * 100U /
                  pet->battleCount;
    snprintf(value, sizeof(value), "战斗 %u", pet->battleCount);
    lcd->drawUtf8TextOnLCD(value, 0, 0, pixelColor);
    snprintf(value, sizeof(value), "胜率 %u", rate);
    lcd->drawUtf8TextOnLCD(value, 0, 8, pixelColor);
    snprintf(value, sizeof(value), "失误 %u", pet->careMistakes);
  }
  lcd->drawUtf8TextOnLCD(value, 0, 16, pixelColor);
}

void FullGameUI::drawFood(VPetLCD *lcd) {
  const char *labels[] = {"主食", "零食", "治疗"};
  lcd->drawUtf8TextOnLCD("喂食", 0, 0, pixelColor);
  lcd->drawUtf8TextOnLCD(labels[selection_], 0, 8, pixelColor);
  const PetState *pet = activePet(*game_);
  if (pet != nullptr) {
    drawPet(lcd, pet->speciesId,
            selection_ == 2 ? PetPose::Idle : PetPose::Eat,
            static_cast<uint8_t>((millis() / 350UL) & 1U),
            22, 8);
  }
}

void FullGameUI::drawRoutes(VPetLCD *lcd) {
  const PetState *pet = activePet(*game_);
  if (pet == nullptr) {
    return;
  }
  const size_t normal =
      countPlayableOutgoingEdges(pet->speciesId,
                                 RouteKind::Normal);
  const size_t fusion =
      countPlayableOutgoingEdges(pet->speciesId,
                                 RouteKind::Fusion);
  const size_t count = normal + fusion;
  if (count == 0) {
    lcd->drawUtf8TextOnLCD("没有路线", 0, 0, pixelColor);
    lcd->drawUtf8TextOnLCD("上退化", 0, 16, pixelColor);
    return;
  }
  RouteKind kind = RouteKind::Normal;
  const EvolutionEdge *edge = selectedRoute(kind);
  if (edge == nullptr) {
    return;
  }
  const EvolutionCheck check =
      evaluateEvolution(*game_, *edge);
  const SpeciesDefinition *target = speciesById(edge->to);
  char routeNumber[16] = {};
  snprintf(routeNumber, sizeof(routeNumber), "%u-%u",
           routeIndex_ + 1, static_cast<unsigned>(count));
  lcd->drawUtf8TextOnLCD(
      kind == RouteKind::Fusion ? "合体" : "进化",
      0, 0, pixelColor);
  lcd->drawUtf8TextOnLCD(routeNumber, 20, 0, pixelColor);
  drawName(lcd, target->nameZh, 8);
  lcd->drawUtf8TextOnLCD(
      check.ready() ? "条件满足" : "条件未满足",
      0, 16, pixelColor);
}

void FullGameUI::drawSlots(VPetLCD *lcd) {
  char title[16] = {};
  snprintf(title, sizeof(title), "槽位 %u-5", slotCursor_ + 1);
  lcd->drawUtf8TextOnLCD(title, 0, 0, pixelColor);
  const SlotState &slot = game_->slots[slotCursor_];
  if (!slot.unlocked) {
    lcd->drawUtf8TextOnLCD("尚未开启", 0, 8, pixelColor);
    return;
  }
  if (!slot.occupied) {
    lcd->drawUtf8TextOnLCD("空槽位", 0, 8, pixelColor);
    const SpeciesDefinition *starter =
        speciesById(FAMILY_STARTERS[hatchFamily_]);
    drawName(lcd, starter->nameZh, 16);
    return;
  }
  const SpeciesDefinition *species =
      speciesById(slot.pet.speciesId);
  drawName(lcd, species->nameZh, 8);
  lcd->drawUtf8TextOnLCD(
      slot.lockedByFusion
          ? "合体锁定"
          : (slotCursor_ == game_->activeSlot
                 ? "当前槽位"
                 : "可切换"),
      0, 16, pixelColor);
}

void FullGameUI::drawDex(VPetLCD *lcd) {
  size_t seen = 0;
  for (size_t index = 0; index < PLAYABLE_SPECIES_COUNT;
       ++index) {
    if (dexSeen(*game_, playableSpeciesAt(index))) {
      ++seen;
    }
  }
  char title[24] = {};
  snprintf(title, sizeof(title), "图鉴 %u-%u",
           static_cast<unsigned>(seen),
           static_cast<unsigned>(PLAYABLE_SPECIES_COUNT));
  lcd->drawUtf8TextOnLCD(title, 0, 0, pixelColor);
  if (!dexSeen(*game_, dexCursor_)) {
    lcd->drawUtf8TextOnLCD("尚未获得", 0, 8, pixelColor);
  } else {
    const SpeciesDefinition *species = speciesById(dexCursor_);
    drawName(lcd, species->nameZh, 8);
    lcd->drawUtf8TextOnLCD(
        stageNameZh(species->stage), 0, 16, pixelColor);
  }
  char idText[12] = {};
  const size_t playableIndex = playableIndexOf(dexCursor_);
  snprintf(idText, sizeof(idText), "%03u",
           static_cast<unsigned>(
               playableIndex < PLAYABLE_SPECIES_COUNT
                   ? playableIndex + 1
                   : 0));
  lcd->drawUtf8TextOnLCD(idText, 30, 16, pixelColor);
}

void FullGameUI::drawRest(VPetLCD *lcd) {
  const PetState *pet = activePet(*game_);
  const bool sleeping =
      pet != nullptr && pet->activity != Activity::Awake;
  lcd->drawUtf8TextOnLCD("休息", 0, 0, pixelColor);
  lcd->drawUtf8TextOnLCD(
      selection_ == 0
          ? (sleeping ? "唤醒" : "睡眠")
          : "作息22-08",
      0, 8, pixelColor);
  lcd->drawUtf8TextOnLCD(
      game_->autoSleepEnabled ? "开启" : "关闭",
      0, 16, pixelColor);
}

void FullGameUI::drawSettings(VPetLCD *lcd) {
  const char *labels[] = {"时间", "同步", "音量", "时区"};
  lcd->drawUtf8TextOnLCD("设置", 0, 0, pixelColor);
  lcd->drawUtf8TextOnLCD(labels[selection_], 0, 8, pixelColor);
  char value[32] = {};
  if (selection_ == 0) {
    struct tm local = {};
    if (timeService_ != nullptr &&
        timeService_->getLocalTime(local)) {
      snprintf(value, sizeof(value), "%02d:%02d %02d-%02d",
               local.tm_hour, local.tm_min,
               local.tm_mon + 1, local.tm_mday);
    } else {
      copyText(value, sizeof(value), "时间未同步");
    }
  } else if (selection_ == 1) {
    copyText(value, sizeof(value),
             timeService_ != nullptr &&
                     timeService_->isBusy()
                 ? "正在连接"
                 : "开始同步");
  } else if (selection_ == 2) {
    snprintf(value, sizeof(value), "%u-10", game_->volume);
  } else {
    const int16_t minutes = game_->timezoneMinutes;
    snprintf(value, sizeof(value), "UTC%c%u:%02u",
             minutes >= 0 ? '+' : '-',
             static_cast<unsigned>(
                 (minutes >= 0 ? minutes : -minutes) / 60),
             static_cast<unsigned>(
                 (minutes >= 0 ? minutes : -minutes) % 60));
  }
  lcd->drawUtf8TextOnLCD(value, 0, 16, pixelColor);
}

void FullGameUI::drawClock(VPetLCD *lcd) {
  lcd->drawUtf8TextOnLCD("当前时间", 0, 0, pixelColor);
  struct tm local = {};
  if (timeService_ == nullptr ||
      !timeService_->getLocalTime(local)) {
    lcd->drawUtf8TextOnLCD("尚未同步", 0, 8, pixelColor);
    return;
  }
  char timeText[8] = {};
  snprintf(timeText, sizeof(timeText), "%02d:%02d",
           local.tm_hour, local.tm_min);
  lcd->drawUtf8TextOnLCD(timeText, 8, 8, pixelColor);
  drawCompactDate(lcd, local, 1, 16, pixelColor);
}

void FullGameUI::drawMessage(VPetLCD *lcd) {
  lcd->drawUtf8TextOnLCD(messageLine1_, 0, 0, pixelColor);
  lcd->drawUtf8TextOnLCD(messageLine2_, 0, 8, pixelColor);
}

void FullGameUI::drawAnimation(VPetLCD *lcd) {
  const PetState *pet = activePet(*game_);
  if (pet == nullptr) {
    return;
  }
  const char *title = "";
  PetPose pose = PetPose::Idle;
  switch (animation_) {
    case AnimationKind::Feed:
      title = "喂食";
      pose = PetPose::Eat;
      break;
    case AnimationKind::Clean:
      title = "清理";
      pose = PetPose::Happy;
      break;
    case AnimationKind::Treat:
      title = "治疗";
      pose = PetPose::Tired;
      break;
    case AnimationKind::Sleep:
      title = "睡眠";
      pose = PetPose::Sleep;
      break;
    case AnimationKind::Wake:
      title = "唤醒";
      pose = PetPose::Happy;
      break;
    case AnimationKind::Train:
      title = animationDurationMs_ != 0 &&
                      animationElapsedMs_ * 255UL /
                              animationDurationMs_ >=
                          190UL
                  ? "训练完成"
                  : "训练";
      pose = PetPose::Happy;
      break;
    case AnimationKind::BattleWin:
      title = animationDurationMs_ != 0 &&
                      animationElapsedMs_ * 255UL /
                              animationDurationMs_ >=
                          196UL
                  ? "战斗胜利"
                  : "战斗";
      pose = PetPose::Happy;
      break;
    case AnimationKind::BattleLose:
      title = animationDurationMs_ != 0 &&
                      animationElapsedMs_ * 255UL /
                              animationDurationMs_ >=
                          196UL
                  ? "战斗失败"
                  : "战斗";
      pose = PetPose::Hit;
      break;
    case AnimationKind::Evolve:
      title = "进化";
      pose = PetPose::Attack;
      break;
    case AnimationKind::Fuse:
      title = "合体进化";
      pose = PetPose::Attack;
      break;
    case AnimationKind::Degenerate:
      title = "退化";
      pose = PetPose::Idle;
      break;
    case AnimationKind::Unfuse:
      title = "解除合体";
      pose = PetPose::Idle;
      break;
    case AnimationKind::Hatch:
      title = "孵化";
      pose = PetPose::Happy;
      break;
    case AnimationKind::Slot:
      title = "槽位切换";
      pose = PetPose::Idle;
      break;
    default:
      break;
  }
  lcd->drawUtf8TextOnLCD(title, 0, 0, pixelColor);
  const uint8_t frame =
      static_cast<uint8_t>((animationElapsedMs_ / 180UL) & 1U);

  if (animation_ == AnimationKind::Feed) {
    // Exact five-frame choreography of EatingAnimationScreen.cpp:
    // eating1/full high, eating2/full low, eating1/half low,
    // eating2/half low, eating1/empty low.  The current pet art supplies the
    // two mouth frames, while the food bytes and positions match upstream.
    static constexpr MealStage FOOD_FRAMES[5] = {
        MealStage::Full, MealStage::Full, MealStage::Half,
        MealStage::Half, MealStage::Empty};
    static constexpr uint8_t PET_FRAMES[5] = {0, 1, 0, 1, 0};
    static constexpr int8_t FOOD_Y[5] = {8, 16, 16, 16, 16};
    uint8_t index = static_cast<uint8_t>(animationElapsedMs_ / 500UL);
    if (index > 4) {
      index = 4;
    }
    drawPet(lcd, pet->speciesId, PetPose::Eat,
            PET_FRAMES[index], 8, 8, HorizontalFacing::Right);
    drawMeal(lcd, 24, FOOD_Y[index], pixelColor,
             FOOD_FRAMES[index]);
    return;
  }

  if (animation_ == AnimationKind::Clean) {
    const uint32_t phase =
        animationDurationMs_ == 0
            ? 255UL
            : animationElapsedMs_ * 255UL /
                  animationDurationMs_;
    drawPet(lcd, pet->speciesId,
            phase < 205 ? PetPose::Idle : PetPose::Happy,
            frame, 12, 8);
    if (phase < 205) {
      const int8_t leadingX = static_cast<int8_t>(
          -1 + (phase * 48UL) / 205UL);
      drawWaterBand(lcd, leadingX,
                    static_cast<uint8_t>(phase / 12U),
                    pixelColor);
    }
    return;
  }

  if (animation_ == AnimationKind::Treat) {
    const uint32_t phase =
        animationDurationMs_ == 0
            ? 255UL
            : animationElapsedMs_ * 255UL /
                  animationDurationMs_;
    if (phase < 150) {
      const int8_t medicineX = static_cast<int8_t>(
          3 + (phase * 10UL) / 150UL);
      drawMedicine(lcd, medicineX, 16, pixelColor);
      drawPet(lcd, pet->speciesId, PetPose::Tired,
              frame, 20, 8, HorizontalFacing::Left);
    } else {
      drawPet(lcd, pet->speciesId, PetPose::Happy,
              frame, 12, 8);
    }
    return;
  }

  if (animation_ == AnimationKind::Sleep ||
      animation_ == AnimationKind::Wake) {
    const uint32_t phase =
        animationDurationMs_ == 0
            ? 255UL
            : animationElapsedMs_ * 255UL /
                  animationDurationMs_;
    const bool sleeping =
        animation_ == AnimationKind::Sleep
            ? phase >= 80
            : phase < 130;
    drawPet(lcd, pet->speciesId,
            sleeping ? PetPose::Sleep : PetPose::Happy,
            frame, 12, 8);
    if (sleeping) {
      drawSleepMark(lcd, frame, pixelColor);
    }
    return;
  }

  if (animation_ == AnimationKind::Train) {
    const uint32_t phase =
        animationDurationMs_ == 0
            ? 255UL
            : animationElapsedMs_ * 255UL /
                  animationDurationMs_;
    if (phase < 64) {
      drawPet(lcd, pet->speciesId, PetPose::Idle,
              frame, 2, 8, HorizontalFacing::Right);
      drawTrainingSlime(lcd, 31, 16, frame, false,
                        pixelColor);
    } else if (phase < 132) {
      drawPet(lcd, pet->speciesId, PetPose::Attack,
              frame, phase < 100 ? 3 : 7, 8,
              HorizontalFacing::Right);
      drawTrainingSlime(lcd, 31, 16, frame, false,
                        pixelColor);
    } else if (phase < 190) {
      drawPet(lcd, pet->speciesId, PetPose::Attack,
              frame, 8, 8, HorizontalFacing::Right);
      drawTrainingSlime(lcd, 32, 16, 0, true,
                        pixelColor);
      drawImpact(lcd, 30, 16, pixelColor);
    } else {
      drawPet(lcd, pet->speciesId, PetPose::Happy,
              frame, 3, 8, HorizontalFacing::Right);
      drawTrainingSlime(lcd, 32, 17, 1, true,
                        pixelColor);
    }
    return;
  }

  if (animation_ == AnimationKind::BattleWin ||
      animation_ == AnimationKind::BattleLose) {
    const uint32_t phase =
        animationDurationMs_ == 0
            ? 255UL
            : animationElapsedMs_ * 255UL /
                  animationDurationMs_;
    const bool won = animation_ == AnimationKind::BattleWin;
    if (phase < 64) {
      const int8_t travel = static_cast<int8_t>(
          (phase * 7UL) / 64UL);
      drawPet(lcd, pet->speciesId, PetPose::Walk,
              frame, -5 + travel, 8,
              HorizontalFacing::Right);
      drawBattleEnemy(lcd, PetPose::Walk,
                      frame, 29 - travel, 8);
    } else if (phase < 132) {
      drawPet(lcd, pet->speciesId,
              won ? PetPose::Attack : PetPose::Idle,
              frame, won ? 6 : 2, 8,
              HorizontalFacing::Right);
      drawBattleEnemy(lcd,
                      won ? PetPose::Idle : PetPose::Attack,
                      frame, won ? 22 : 18, 8);
    } else if (phase < 196) {
      drawPet(lcd, pet->speciesId,
              won ? PetPose::Attack : PetPose::Hit,
              frame, won ? 7 : 0, 8,
              HorizontalFacing::Right);
      drawBattleEnemy(lcd,
                      won ? PetPose::Hit : PetPose::Attack,
                      frame, won ? 24 : 17, 8);
      drawImpact(lcd, won ? 23 : 16, 16, pixelColor);
    } else {
      drawPet(lcd, pet->speciesId,
              won ? PetPose::Happy : PetPose::Tired,
              frame, 2, 8, HorizontalFacing::Right);
      drawBattleEnemy(lcd,
                      won ? PetPose::Tired : PetPose::Happy,
                      frame, 22, 8);
    }
    return;
  }

  if (animation_ == AnimationKind::Hatch) {
    const uint32_t phase =
        animationDurationMs_ == 0
            ? 255UL
            : animationElapsedMs_ * 255UL /
                  animationDurationMs_;
    if (phase < 126) {
      const int8_t eggX = static_cast<int8_t>(
          16 + ((animationElapsedMs_ / 180UL) & 1U));
      drawEgg(lcd, eggX, 9, phase >= 72, pixelColor);
    } else if (phase < 194) {
      // Controlled reveal: alternate the new form with two fixed scan bars.
      const bool visible =
          ((animationElapsedMs_ / 140UL) & 1U) != 0U;
      if (visible) {
        drawPet(lcd, pet->speciesId, PetPose::Idle,
                0, 12, 8);
      }
      for (int8_t y = 9; y < 23; ++y) {
        lcd->drawPixelOnLCD(9, y, pixelColor);
        lcd->drawPixelOnLCD(30, y, pixelColor);
      }
    } else {
      drawPet(lcd, pet->speciesId, PetPose::Happy,
              frame, 12, 8);
    }
    return;
  }

  const bool transformation =
      animation_ == AnimationKind::Evolve ||
      animation_ == AnimationKind::Fuse ||
      animation_ == AnimationKind::Degenerate ||
      animation_ == AnimationKind::Unfuse;
  if (transformation) {
    const uint32_t phase =
        animationDurationMs_ == 0
            ? 255UL
            : animationElapsedMs_ * 255UL /
                  animationDurationMs_;
    if (phase < 180) {
      const bool visible =
          ((animationElapsedMs_ / 150UL) & 1U) != 0U;
      if (visible) {
        const SpeciesId shownSpecies =
            phase < 100 &&
                    isValidSpeciesId(animationFromSpecies_)
                ? animationFromSpecies_
                : pet->speciesId;
        drawPet(lcd, shownSpecies,
                phase < 100 ? PetPose::Idle : PetPose::Attack,
                frame, 12, 8);
      }
      // Two symmetrical, inward-moving scan bars replace random sparkles.
      const int8_t inset = static_cast<int8_t>(
          (phase * 9UL) / 180UL);
      const int8_t left = 3 + inset;
      const int8_t right = 36 - inset;
      for (int8_t y = 9; y < 23; ++y) {
        if (((y + frame) & 1U) == 0U) {
          lcd->drawPixelOnLCD(left, y, pixelColor);
          lcd->drawPixelOnLCD(right, y, pixelColor);
        }
      }
    } else {
      drawPet(lcd, pet->speciesId, PetPose::Happy,
              frame, 12, 8);
    }
    return;
  }

  drawPet(lcd, pet->speciesId, pose, frame, 12, 8);
}

SpeciesId FullGameUI::chooseBattleOpponent() const {
  const PetState *pet = activePet(*game_);
  if (pet == nullptr ||
      pet->stage < static_cast<uint8_t>(PetStage::Rookie)) {
    return INVALID_SPECIES_ID;
  }
  SpeciesId best = INVALID_SPECIES_ID;
  uint16_t bestDifference = UINT16_MAX;
  const uint16_t playerBase = speciesBasePower(pet->speciesId);
  for (SpeciesId id = 0; id < SPECIES_COUNT; ++id) {
    const SpeciesDefinition *candidate = speciesById(id);
    if (!isPlayableSpecies(id) || id == pet->speciesId ||
        static_cast<uint8_t>(candidate->stage) != pet->stage) {
      continue;
    }
    const uint16_t candidateBase = speciesBasePower(id);
    const uint16_t difference =
        candidateBase > playerBase
            ? candidateBase - playerBase
            : playerBase - candidateBase;
    if (difference < bestDifference) {
      bestDifference = difference;
      best = id;
    }
  }
  return best;
}

}  // namespace FullGame
