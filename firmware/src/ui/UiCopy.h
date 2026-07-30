#pragma once

namespace FullGame {
namespace UiCopy {

// Keep direct-action labels to two Han characters.  The 40-pixel logical
// screen cannot render the old four-character "开始训练/开始战斗" copy without
// clipping its final character.
constexpr char TRAIN_ACTION[] = "训练";
constexpr char BATTLE_ACTION[] = "战斗";

}  // namespace UiCopy
}  // namespace FullGame
