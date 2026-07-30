#include <cassert>
#include <iostream>

#include "../../src/Time/BuildTimeSeed.h"

int main() {
  using namespace FullGame;

  constexpr int64_t build = 1785067200LL;
  assert(shouldApplyBuildTimeSeed(0, build));
  assert(shouldApplyBuildTimeSeed(build - 1, build));
  assert(!shouldApplyBuildTimeSeed(build, build));
  assert(!shouldApplyBuildTimeSeed(build + 1, build));
  assert(!shouldApplyBuildTimeSeed(0, 1000));

  assert(validBuildTimezoneMinutes(8 * 60));
  assert(validBuildTimezoneMinutes(-12 * 60));
  assert(validBuildTimezoneMinutes(14 * 60));
  assert(!validBuildTimezoneMinutes(-12 * 60 - 1));
  assert(!validBuildTimezoneMinutes(14 * 60 + 1));

  std::cout << "Build time seed tests passed\n";
  return 0;
}
