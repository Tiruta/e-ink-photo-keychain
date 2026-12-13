// E-Ink Photo Keychain firmware, Arduino build (specs/firmware-SPEC.md v0.3).
// Board: Seeed XIAO ESP32-C6 (esp32:esp32:XIAO_ESP32C6) + Waveshare 1.54" e-Paper Module (E).
//
// Build with firmware/arduino/build.py: it embeds web/index.html and the test frames first (C14).
// Compiling from the Arduino IDE also works, but uses whatever page the script embedded last.

// ============================================================== BUILD-TIME SWITCHES (C11, C16, C23)
// Edit these, or let build.py pass them with -D. Each #ifndef lets the -D value win.
#ifndef KEYCHAIN_MODE
#define KEYCHAIN_MODE SYSTEM          // DISPLAY_TEST or SYSTEM
#endif
#ifndef CAPTIVE_PLAN
#define CAPTIVE_PLAN A                // A (sign-in popup) or B (no popup)
#endif
#ifndef CLEAR_BEFORE_IMAGE
#define CLEAR_BEFORE_IMAGE OFF        // OFF or WHITE (system mode only)
#endif
#ifndef DEBUG_HANG_REFRESH
#define DEBUG_HANG_REFRESH 0          // 1 = the refresh never finishes, to test the watchdog (AC-11). Never ship.
#endif
// ==============================================================

#define KC_CAT_(a, b) a##b
#define KC_CAT(a, b) KC_CAT_(a, b)
#define KC_MODE_DISPLAY_TEST 1
#define KC_MODE_SYSTEM 2
#define KC_PLAN_A 1
#define KC_PLAN_B 2
#define KC_CLEAR_OFF 0
#define KC_CLEAR_WHITE 1
#define KC_MODE KC_CAT(KC_MODE_, KEYCHAIN_MODE)
#define KC_PLAN KC_CAT(KC_PLAN_, CAPTIVE_PLAN)
#define KC_CLEAR KC_CAT(KC_CLEAR_, CLEAR_BEFORE_IMAGE)
#define KC_STR_(x) #x
#define KC_STR(x) KC_STR_(x)

#if KC_MODE != KC_MODE_DISPLAY_TEST && KC_MODE != KC_MODE_SYSTEM
#error "KEYCHAIN_MODE must be DISPLAY_TEST or SYSTEM"
#endif
#if KC_PLAN != KC_PLAN_A && KC_PLAN != KC_PLAN_B
#error "CAPTIVE_PLAN must be A or B"
#endif
#if KC_CLEAR != KC_CLEAR_OFF && KC_CLEAR != KC_CLEAR_WHITE
#error "CLEAR_BEFORE_IMAGE must be OFF or WHITE"
#endif
#if DEBUG_HANG_REFRESH != 0 && DEBUG_HANG_REFRESH != 1
#error "DEBUG_HANG_REFRESH must be 0 or 1"
#endif

#include <esp_idf_version.h>
#include <esp_arduino_version.h>
#include <AsyncWebServerVersion.h>
#include <AsyncTCPVersion.h>
#include "config.h"
#include "display_test.h"
#include "gen_page.h"
#include "log.h"
#include "panel.h"
#include "system_mode.h"
#include "watchdog.h"

static void selectBuiltInAntenna() {
  // C6, G8: GPIO3 low enables RF switch control, GPIO14 low selects the built-in ceramic antenna.
  pinMode(cfg::PIN_RF_SWITCH_EN, OUTPUT);
  digitalWrite(cfg::PIN_RF_SWITCH_EN, LOW);
  pinMode(cfg::PIN_RF_ANT_SEL, OUTPUT);
  digitalWrite(cfg::PIN_RF_ANT_SEL, LOW);
  logf("antenna: GPIO%u (RF switch enable) = LOW, GPIO%u (antenna select) = LOW -> built-in ceramic antenna",
       cfg::PIN_RF_SWITCH_EN, cfg::PIN_RF_ANT_SEL);
}

static void bootLog() {
  logf("==== E-Ink Photo Keychain firmware (Arduino build) ====");
  logf("framework: Arduino, arduino-esp32 %d.%d.%d on ESP-IDF %s; ESPAsyncWebServer %s, AsyncTCP %s",
       ESP_ARDUINO_VERSION_MAJOR, ESP_ARDUINO_VERSION_MINOR, ESP_ARDUINO_VERSION_PATCH, esp_get_idf_version(),
       ASYNCWEBSERVER_VERSION, ASYNCTCP_VERSION);
  logf("built %s %s, spec firmware-SPEC.md v0.3", __DATE__, __TIME__);
  logf("mode: %s", KC_STR(KEYCHAIN_MODE));
  logf("captive plan: %s%s", KC_STR(CAPTIVE_PLAN), KC_MODE == KC_MODE_SYSTEM ? "" : " (unused in DISPLAY_TEST)");
  logf("clear before image: %s%s", KC_STR(CLEAR_BEFORE_IMAGE),
       KC_MODE == KC_MODE_SYSTEM ? "" : " (unused in DISPLAY_TEST)");
  if (DEBUG_HANG_REFRESH) logf("DEBUG_HANG_REFRESH = 1: every refresh hangs; the watchdog must restart (AC-11)");
  logf("pins: DIN=GPIO%u CLK=GPIO%u CS=GPIO%u DC=GPIO%u RST=GPIO%u BUSY=GPIO%u PWR=GPIO%u BOOT=GPIO%u",
       cfg::PIN_EPD_DIN, cfg::PIN_EPD_CLK, cfg::PIN_EPD_CS, cfg::PIN_EPD_DC, cfg::PIN_EPD_RST, cfg::PIN_EPD_BUSY,
       cfg::PIN_EPD_PWR, cfg::PIN_BOOT_BUTTON);
  logf("SPI: hardware, mode 0, MSB first, %lu Hz; frame %u bytes; G3 %lu s; watchdog %lu s",
       (unsigned long)cfg::SPI_HZ, (unsigned)cfg::FRAME_BYTES, (unsigned long)cfg::MIN_INTERVAL_S,
       (unsigned long)cfg::WATCHDOG_S);
  logf("embedded page: %u B gzip of %u B web/index.html, sha256 %.16s...", (unsigned)gen::PAGE_GZ_LEN,
       (unsigned)gen::PAGE_LEN, gen::PAGE_SHA256);
}

void setup() {
  logBegin();
  bootLog();
  selectBuiltInAntenna();
  watchdog::begin();
  panel::begin(DEBUG_HANG_REFRESH == 1);
#if KC_MODE == KC_MODE_DISPLAY_TEST
  display_test::setup();  // no WiFi in this mode (C11)
#else
  system_mode::Options o;
  o.plan = (KC_PLAN == KC_PLAN_A) ? system_mode::CaptivePlan::A_POPUP : system_mode::CaptivePlan::B_NO_POPUP;
  o.clearWhiteFirst = (KC_CLEAR == KC_CLEAR_WHITE);
  system_mode::setup(o);
#endif
}

void loop() {
#if KC_MODE == KC_MODE_DISPLAY_TEST
  display_test::loop();
#else
  system_mode::loop();
#endif
}
