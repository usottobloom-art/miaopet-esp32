#pragma once

#include <Arduino.h>

#include "../VPetLCD/VPetLCD.h"
#include "../VPetLCD/VPetLCDMenuBar32p.h"
#include "../content/EvolutionCatalog.h"
#include "../content/PlayableRoster.h"
#include "../core/FullPetModel.h"
#include "../Time/FullTimeService.h"
#include "../visual/PetSpriteGenerator.h"
#include "../visual/SpriteFacing.h"
#include "MainScreenCheatCode.h"

namespace FullGame {

enum class UiKey : uint8_t {
  Up,
  Down,
  Left,
  Right,
  Confirm,
  Back,
};

class FullGameUI : public VPetLCD::Screen {
 public:
  FullGameUI(GameState *game, FullTimeService *timeService,
             VPetLCDMenuBar32p *menuBar);

  void draw(VPetLCD *lcd) override;
  void update(uint32_t deltaMs);
  void handleKey(UiKey key);
  bool consumeSaveRequest(bool &urgent);
  void showExternalMessage(const char *line1,
                           const char *line2);
  void beginFirstUse();

 private:
  enum class Page : uint8_t {
    StarterSelect,
    Home,
    Category,
    Status,
    Food,
    Routes,
    Slots,
    Dex,
    Rest,
    Settings,
    Clock,
    ResetConfirm,
    Message,
    Animation,
  };

  enum class AnimationKind : uint8_t {
    None,
    Feed,
    Clean,
    Treat,
    Sleep,
    Wake,
    Train,
    BattleWin,
    BattleLose,
    Evolve,
    Fuse,
    Degenerate,
    Unfuse,
    Hatch,
    Slot,
  };

  GameState *game_;
  FullTimeService *timeService_;
  VPetLCDMenuBar32p *menuBar_;
  Page page_ = Page::Home;
  Page returnPage_ = Page::Home;
  uint8_t mainSelection_ = 0;
  uint8_t selection_ = 0;
  uint8_t starterCursor_ = 0;
  uint8_t statusPage_ = 0;
  uint8_t routeIndex_ = 0;
  uint8_t slotCursor_ = 0;
  uint8_t hatchFamily_ = 0;
  SpeciesId dexCursor_ = 0;

  SpeciesId battleOpponent_ = INVALID_SPECIES_ID;

  AnimationKind animation_ = AnimationKind::None;
  SpeciesId animationFromSpecies_ = INVALID_SPECIES_ID;
  uint32_t animationElapsedMs_ = 0;
  uint32_t animationDurationMs_ = 0;
  bool saveRequested_ = false;
  bool urgentSaveRequested_ = false;
  MainScreenCheatCode cheatCode_ = {};
  char messageLine1_[40] = {};
  char messageLine2_[40] = {};

  void enterPage(Page page);
  void requestSave(bool urgent = false);
  void showMessage(const char *line1, const char *line2,
                   Page returnPage);
  void showClock(Page returnPage);
  void startAnimation(AnimationKind kind, uint32_t durationMs,
                      Page returnPage, bool urgent = false);
  void handleHome(UiKey key);
  void handleStarterSelect(UiKey key);
  void handleCategory(UiKey key);
  void handleResetConfirm(UiKey key);
  void handleStatus(UiKey key);
  void handleFood(UiKey key);
  void handleRoutes(UiKey key);
  void handleSlots(UiKey key);
  void handleDex(UiKey key);
  void handleRest(UiKey key);
  void handleSettings(UiKey key);
  void activateCategoryItem();
  void selectStarter(SpeciesId starter);
  void finishTraining();
  void finishBattle();

  void drawHome(VPetLCD *lcd);
  void drawStarterSelect(VPetLCD *lcd);
  void drawCategory(VPetLCD *lcd);
  void drawResetConfirm(VPetLCD *lcd);
  void drawStatus(VPetLCD *lcd);
  void drawFood(VPetLCD *lcd);
  void drawRoutes(VPetLCD *lcd);
  void drawSlots(VPetLCD *lcd);
  void drawDex(VPetLCD *lcd);
  void drawRest(VPetLCD *lcd);
  void drawSettings(VPetLCD *lcd);
  void drawClock(VPetLCD *lcd);
  void drawMessage(VPetLCD *lcd);
  void drawAnimation(VPetLCD *lcd);
  void drawPet(VPetLCD *lcd, SpeciesId species,
               PetPose pose, uint8_t frame,
               int8_t x, int8_t y,
               HorizontalFacing facing =
                   HorizontalFacing::Right);
  void drawBattleEnemy(VPetLCD *lcd, PetPose pose,
                       uint8_t frame, int8_t x, int8_t y);
  void drawName(VPetLCD *lcd, const char *name,
                int8_t y);
  const EvolutionEdge *selectedRoute(
      RouteKind &kind) const;
  SpeciesId chooseBattleOpponent() const;
};

}  // namespace FullGame
