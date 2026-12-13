// config.h: every pin, panel fact and timing constant for the Arduino build (firmware spec C5).
// The build-time switches (mode, captive plan, clear option, debug hang) are at the top of keychain.ino (C11).
#pragma once
#include <Arduino.h>

namespace cfg {

// ---------------------------------------------------------------- pins (G5, G8, G10). C6 GPIO numbers.
constexpr uint8_t PIN_EPD_DIN  = 18;  // module DIN  -> XIAO D10 (SPI MOSI)
constexpr uint8_t PIN_EPD_CLK  = 19;  // module CLK  -> XIAO D8  (SPI SCK)
constexpr uint8_t PIN_EPD_CS   = 1;   // module CS   -> XIAO D1
constexpr uint8_t PIN_EPD_DC   = 2;   // module DC   -> XIAO D2
constexpr uint8_t PIN_EPD_RST  = 21;  // module RST  -> XIAO D3
constexpr uint8_t PIN_EPD_BUSY = 22;  // module BUSY -> XIAO D4
constexpr uint8_t PIN_EPD_PWR  = 23;  // module PWR  -> XIAO D5 (A6: proposed, confirm when wiring)

constexpr uint8_t PIN_BOOT_BUTTON  = 9;   // G10: BOOT button, low when pressed (display-test mode)
constexpr uint8_t PIN_RF_SWITCH_EN = 3;   // G8: low enables RF switch control
constexpr uint8_t PIN_RF_ANT_SEL   = 14;  // G8: low = built-in ceramic antenna, high = U.FL

// ---------------------------------------------------------------- SPI (G6, G17, C24)
constexpr uint32_t SPI_HZ = 10000000;  // 10 MHz. If frames show corruption, drop to 1000000 first (C24).

// ---------------------------------------------------------------- panel (G1, G11, G12)
constexpr uint16_t PANEL_W = 240;
constexpr uint16_t PANEL_H = 240;
constexpr size_t FRAME_BYTES = (size_t)PANEL_W * PANEL_H / 2;  // G1: 28,800, 2 px per byte (G12)
static_assert(FRAME_BYTES == 28800, "G1");

constexpr uint8_t CODE_BLACK  = 0x0;  // G11
constexpr uint8_t CODE_WHITE  = 0x1;
constexpr uint8_t CODE_YELLOW = 0x2;
constexpr uint8_t CODE_RED    = 0x3;
constexpr uint8_t CODE_BLUE   = 0x5;
constexpr uint8_t CODE_GREEN  = 0x6;

// ---------------------------------------------------------------- timing (G2, G3, G4)
constexpr uint32_t REFRESH_EXPECTED_MS = 27000;   // G2: used only to judge the logged TurnOn total (AC-5)
constexpr uint32_t REFRESH_TOLERANCE_PCT = 30;    // AC-5: +-30 % of G2
constexpr uint32_t MIN_INTERVAL_S = 180;          // G3: per power session only (C15)
constexpr uint32_t WATCHDOG_S = 300;              // G4
constexpr uint32_t BUTTON_DEBOUNCE_MS = 50;       // display-test BOOT button (not a Given; listed in the report)

// ---------------------------------------------------------------- access point (C13, A2)
constexpr const char *AP_SSID_PREFIX = "Keychain-";  // + last 4 hex digits of the chip MAC
constexpr uint8_t AP_IP[4] = {192, 168, 4, 1};
constexpr uint8_t AP_NETMASK[4] = {255, 255, 255, 0};
constexpr uint8_t AP_MAX_CLIENTS = 4;
constexpr uint8_t AP_CHANNEL = 1;  // not a Given; the core's default channel (listed in the report)

// ---------------------------------------------------------------- upload contract (firmware/CONTRACT.md)
constexpr const char *UPLOAD_PATH = "/upload";
constexpr const char *FORCE_PARAM = "force";  // force=1

}  // namespace cfg
