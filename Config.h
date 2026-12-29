#pragma once
// Rainbow Saber, ESP32, hardware revision 3 / MT3608
#include <Arduino.h>
#if !defined(CONFIG_IDF_TARGET_ESP32)
#error Select ESP32 Dev Module (classic ESP32, not C3/S2/S3)
#endif

namespace saber {
constexpr char SSID[] = "Rainbow-Saber";
#if __has_include("Secrets.h")
#include "Secrets.h"
#else
#error "Create Secrets.h with a private PASSWORD before building."
#endif
static_assert(sizeof(PASSWORD) >= 9 && sizeof(PASSWORD) <= 64, "Use 8..63 ASCII characters");
constexpr uint8_t RED_PIN = 25, GREEN_PIN = 26, BLUE_PIN = 27;
constexpr uint8_t DATA_PIN = 18, BAT_PIN = 34;
constexpr uint8_t KEY_BLADE = 32, KEY_MODE = 33, KEY_CHAIN = 23;
constexpr bool LATCHING = true;
constexpr int PIXELS = 200;
static_assert(PIXELS >= 2 && PIXELS <= 200, "Check strip length and current");
constexpr uint8_t BLADE_MAX = 96, CHAIN_MAX = 20; // PWM cap out of 255
constexpr uint16_t CHAIN_MA = 350; // Estimated FastLED limit
constexpr uint16_t CAL_PERMILLE = 1000; // 1000 = no correction
constexpr uint16_t START_MV = 3400, CUT_MV = 3200;
}
