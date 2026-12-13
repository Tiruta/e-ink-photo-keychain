// E-Ink Photo Keychain firmware, Arduino build (Seeed XIAO ESP32-C6 + Waveshare 1.54" (E) Spectra 6).
// Built from specs/firmware-SPEC.md v0.5. Build, check and flash with:  python firmware/arduino/build.py
// (build.py regenerates gen_page.h and gen_frames.h first, spec C14; do not edit those two by hand).
//
// Files:  keychain.ino   this config block, setup() and loop()
//         log.h          USB Serial/JTAG log (C10)
//         watchdog.h     G4 restart, with its reason kept across the restart (US-7, AC-11)
//         epd_1in54e.h   panel driver, ported from Waveshare's ESP32 demo (C7, G13, G14)
//         refresh.h      refresh task: power cycle (C9), clear option (C23), G3 bookkeeping (C15)
//         display_test.h DISPLAY_TEST mode (US-1, US-2)
//         system_mode.h  SYSTEM mode: open WiFi, DNS, page, upload contract, captive plans (US-3..US-8)

// ============================== CONFIG BLOCK (spec C5, C11, C16, C23) ==============================
// The four switches can also be set by build.py with -D flags (for the AC-1 matrix);
// without flags the values written here are used.

#ifndef KEYCHAIN_MODE
#define KEYCHAIN_MODE SYSTEM             // DISPLAY_TEST or SYSTEM (C11). No WiFi starts in DISPLAY_TEST.
#endif
#ifndef CAPTIVE_PLAN
#define CAPTIVE_PLAN PLAN_A              // PLAN_A = sign-in popup, PLAN_B = no popup (C16; default A3)
#endif
#ifndef CLEAR_BEFORE_IMAGE
#define CLEAR_BEFORE_IMAGE OFF           // OFF or WHITE: full white refresh before each upload's image (C23)
#endif
#ifndef DEBUG_REFRESH_NEVER_FINISHES
#define DEBUG_REFRESH_NEVER_FINISHES 0   // 1 = every BUSY wait never ends, to test the G4 watchdog (AC-11)
#endif

// Panel wiring: module pin -> XIAO pin (ESP32-C6 GPIO), G5. Module VCC on the XIAO's 3V3 only (G16).
constexpr int PIN_EPD_DIN  = 18;  // D10, SPI MOSI
constexpr int PIN_EPD_CLK  = 19;  // D8,  SPI SCK
constexpr int PIN_EPD_CS   = 1;   // D1
constexpr int PIN_EPD_DC   = 2;   // D2
constexpr int PIN_EPD_RST  = 21;  // D3
constexpr int PIN_EPD_BUSY = 22;  // D4, LOW = busy (G14)
constexpr int PIN_EPD_PWR  = 23;  // D5, high = module powered (G15; pin choice A6, unconfirmed)

// Board pins (G8, G10)
constexpr int PIN_RF_SWITCH_ENABLE  = 3;   // low = RF switch control enabled
constexpr int PIN_RF_ANTENNA_SELECT = 14;  // low = built-in ceramic antenna, high = U.FL
constexpr int PIN_BOOT_BUTTON       = 9;   // BOOT button, reads LOW while pressed (display test)

constexpr uint32_t EPD_SPI_HZ = 10000000;  // C24, G17. If frames show corruption, use 1000000 first.

// Network (C13, A2)
#define WIFI_SSID_PREFIX "Keychain-"       // + last 4 hex digits of the chip MAC, e.g. Keychain-3F2A
#define AP_IP_ADDRESS 192, 168, 4, 1
constexpr int AP_MAX_CLIENTS = 4;
constexpr int AP_CHANNEL     = 1;          // not set by the spec; 1 is the core's default

// Givens
constexpr uint32_t FRAME_BYTES    = 28800;  // G1: 240 x 240 pixels, 4 bits each
constexpr uint32_t REFRESH_S      = 27;     // G2: full refresh, used only for the AC-5 log line
constexpr uint32_t MIN_INTERVAL_S = 180;    // G3: per power session (C15)
constexpr uint32_t WATCHDOG_S     = 300;    // G4

#define FIRMWARE_VERSION "1.0.0"
#define SPEC_VERSION     "0.5"
// ============================ END OF CONFIG BLOCK ===================================================

// Turn the switch words above into numbers the preprocessor can compare.
#define KC_PASTE_(a, b) a##b
#define KC_PASTE(a, b) KC_PASTE_(a, b)
#define KC_STR_(x) #x
#define KC_STR(x) KC_STR_(x)
#define KC_MODE_DISPLAY_TEST 1
#define KC_MODE_SYSTEM 2
#define KC_PLAN_PLAN_A 1
#define KC_PLAN_PLAN_B 2
#define KC_CLEAR_OFF 1
#define KC_CLEAR_WHITE 2
#define KC_MODE KC_PASTE(KC_MODE_, KEYCHAIN_MODE)
#define KC_PLAN KC_PASTE(KC_PLAN_, CAPTIVE_PLAN)
#define KC_CLEAR KC_PASTE(KC_CLEAR_, CLEAR_BEFORE_IMAGE)
#if KC_MODE != KC_MODE_DISPLAY_TEST && KC_MODE != KC_MODE_SYSTEM
#error "KEYCHAIN_MODE must be DISPLAY_TEST or SYSTEM"
#endif
#if KC_PLAN != KC_PLAN_PLAN_A && KC_PLAN != KC_PLAN_PLAN_B
#error "CAPTIVE_PLAN must be PLAN_A or PLAN_B"
#endif
#if KC_CLEAR != KC_CLEAR_OFF && KC_CLEAR != KC_CLEAR_WHITE
#error "CLEAR_BEFORE_IMAGE must be OFF or WHITE"
#endif
#if !ARDUINO_USB_CDC_ON_BOOT
#error "Logs go to USB Serial/JTAG (C10): build with CDCOnBoot=cdc (build.py does)"
#endif

// No panel pin may use a board-reserved GPIO (G10).
constexpr bool kc_pin_reserved(int p) {
  return p == 9 || p == 15 || p == 12 || p == 13 || p == 3 || p == 14;
}
static_assert(!kc_pin_reserved(PIN_EPD_DIN) && !kc_pin_reserved(PIN_EPD_CLK) && !kc_pin_reserved(PIN_EPD_CS) &&
                  !kc_pin_reserved(PIN_EPD_DC) && !kc_pin_reserved(PIN_EPD_RST) &&
                  !kc_pin_reserved(PIN_EPD_BUSY) && !kc_pin_reserved(PIN_EPD_PWR),
              "a panel pin uses a board-reserved GPIO (G10)");

#include "log.h"
#include "watchdog.h"
#include "epd_1in54e.h"
#include "refresh.h"
#if KC_MODE == KC_MODE_DISPLAY_TEST
#include "display_test.h"
#else
#include "system_mode.h"
#endif

// C6: select the built-in ceramic antenna explicitly, before any radio use.
static void select_antenna() {
  pinMode(PIN_RF_SWITCH_ENABLE, OUTPUT);
  digitalWrite(PIN_RF_SWITCH_ENABLE, LOW);
  pinMode(PIN_RF_ANTENNA_SELECT, OUTPUT);
  digitalWrite(PIN_RF_ANTENNA_SELECT, LOW);
}

// C10, US-10: which image is on the board.
static void log_boot_banner() {
  klog("boot", "E-Ink Photo Keychain firmware %s (spec %s), built %s %s", FIRMWARE_VERSION, SPEC_VERSION,
       __DATE__, __TIME__);
  klog("boot", "framework: Arduino, arduino-esp32 core %s, ESP-IDF %s", ESP_ARDUINO_VERSION_STR,
       esp_get_idf_version());
  klog("boot", "mode: %s | captive plan: %s | clear before image: %s%s", KC_STR(KEYCHAIN_MODE),
       KC_STR(CAPTIVE_PLAN), KC_STR(CLEAR_BEFORE_IMAGE),
       KC_MODE == KC_MODE_DISPLAY_TEST ? " (applies to system-mode uploads only)" : "");
  if (DEBUG_REFRESH_NEVER_FINISHES) {
    klog("boot", "DEBUG BUILD: DEBUG_REFRESH_NEVER_FINISHES=1, refreshes never finish (AC-11)");
  }
  klog("boot", "pins: DIN=GPIO%d CLK=GPIO%d CS=GPIO%d DC=GPIO%d RST=GPIO%d BUSY=GPIO%d PWR=GPIO%d, SPI %lu Hz mode 0",
       PIN_EPD_DIN, PIN_EPD_CLK, PIN_EPD_CS, PIN_EPD_DC, PIN_EPD_RST, PIN_EPD_BUSY, PIN_EPD_PWR,
       (unsigned long)EPD_SPI_HZ);
  klog("boot", "antenna: GPIO%d=%s (RF switch enable), GPIO%d=%s -> built-in ceramic antenna (G8)",
       PIN_RF_SWITCH_ENABLE, digitalRead(PIN_RF_SWITCH_ENABLE) ? "HIGH" : "LOW", PIN_RF_ANTENNA_SELECT,
       digitalRead(PIN_RF_ANTENNA_SELECT) ? "HIGH" : "LOW");
  klog("boot", "timing: frame %lu B, min interval %lu s (this power session only), watchdog %lu s",
       (unsigned long)FRAME_BYTES, (unsigned long)MIN_INTERVAL_S, (unsigned long)WATCHDOG_S);
}

void setup() {
  log_begin();
  select_antenna();
  log_boot_banner();
  wd_begin();  // also logs the reset reason and any watchdog restart before this boot
  epd_gpio_setup();
  refresh_begin();
#if KC_MODE == KC_MODE_DISPLAY_TEST
  display_test_begin();
#else
  system_begin();
#endif
}

void loop() {
#if KC_MODE == KC_MODE_DISPLAY_TEST
  display_test_loop();
#else
  system_loop();
#endif
  delay(5);
}
