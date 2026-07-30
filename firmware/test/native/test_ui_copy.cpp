#include <cassert>
#include <cstring>
#include <iostream>

#include "../../src/ui/UiCopy.h"

int main() {
  using namespace FullGame;

  assert(std::strcmp(UiCopy::TRAIN_ACTION, "训练") == 0);
  assert(std::strcmp(UiCopy::BATTLE_ACTION, "战斗") == 0);
  assert(std::strstr(UiCopy::TRAIN_ACTION, "开始") == nullptr);
  assert(std::strstr(UiCopy::BATTLE_ACTION, "开始") == nullptr);

  std::cout << "UI copy tests passed\n";
  return 0;
}
