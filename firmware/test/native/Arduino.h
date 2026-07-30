#pragma once

#include <algorithm>
#include <cstdint>

using boolean = bool;
using byte = uint8_t;

#define PROGMEM

template <typename T>
T min(T left, T right) {
  return std::min(left, right);
}
