#include <cassert>
#include <iostream>

#include "../../src/ui/CompactDateLayout.h"

int main() {
  using namespace FullGame;

  static_assert(COMPACT_DATE_WIDTH <= 40,
                "complete date must fit the logical LCD");
  static_assert(COMPACT_DATE_DIGIT_X[7] + 3 <=
                    COMPACT_DATE_WIDTH,
                "last date digit must remain visible");

  uint8_t digits[8] = {};
  compactDateDigits(2026, 7, 26, digits);
  const uint8_t expected[8] = {2, 0, 2, 6, 0, 7, 2, 6};
  for (uint8_t index = 0; index < 8; ++index) {
    assert(digits[index] == expected[index]);
  }
  assert(COMPACT_DATE_HYPHEN_X[0] >
         COMPACT_DATE_DIGIT_X[3] + 2);
  assert(COMPACT_DATE_HYPHEN_X[1] >
         COMPACT_DATE_DIGIT_X[5] + 2);

  std::cout << "Compact date layout tests passed\n";
  return 0;
}
