#pragma once

#include <stdint.h>

namespace board {
constexpr uint8_t sda = 21;
constexpr uint8_t scl = 22;

constexpr uint8_t up   = 32;  // K1
constexpr uint8_t down = 33;  // K2
constexpr uint8_t open = 25;  // K3
constexpr uint8_t back = 26;  // K4

constexpr bool buttonsActiveLow = true;
constexpr uint32_t debounceMs = 30;
constexpr uint32_t i2cHz = 100000;
}
