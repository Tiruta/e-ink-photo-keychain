/*
 * Keychain firmware, ESP-IDF build: the one config block (firmware spec C5).
 *
 * Every pin and every fixed number the firmware uses is here. Build-time switches
 * (mode, captive plan, clear option, debug hang) are Kconfig options: see main/Kconfig.projbuild.
 */
#pragma once

#include "sdkconfig.h"

/* ---------------------------------------------------------------- Kconfig switches as 0/1 */
#ifdef CONFIG_KEYCHAIN_CAPTIVE_PLAN_A
#define KC_PLAN_A 1
#else
#define KC_PLAN_A 0
#endif
#ifdef CONFIG_KEYCHAIN_CLEAR_WHITE
#define KC_CLEAR_WHITE 1
#else
#define KC_CLEAR_WHITE 0
#endif
#ifdef CONFIG_KEYCHAIN_DEBUG_REFRESH_NEVER_ENDS
#define KC_DEBUG_HANG 1
#else
#define KC_DEBUG_HANG 0
#endif

/* ---------------------------------------------------------------- firmware identity (C10) */
#define KC_FRAMEWORK            "ESP-IDF"
#define KC_SPEC_VERSION         "firmware-SPEC 0.5"

/* ---------------------------------------------------------------- panel wiring, G5 (module pin -> XIAO pin -> C6 GPIO) */
#define EPD_MOSI_PIN            18      /* DIN  -> D10 */
#define EPD_SCK_PIN             19      /* CLK  -> D8  */
#define EPD_CS_PIN              1       /* CS   -> D1  */
#define EPD_DC_PIN              2       /* DC   -> D2  */
#define EPD_RST_PIN             21      /* RST  -> D3  */
#define EPD_BUSY_PIN            22      /* BUSY -> D4  */
#define EPD_PWR_PIN             23      /* PWR  -> D5 (A6: proposed, confirm on the bench) */

/* ---------------------------------------------------------------- SPI, G6 / G17 / C24 */
#define EPD_SPI_HOST            SPI2_HOST
#define EPD_SPI_CLOCK_HZ        (10 * 1000 * 1000)  /* C24: drop to 1 MHz first if frames show corruption */
#define EPD_SPI_MODE            0                   /* CPOL 0, CPHA 0, MSB first */

/* ---------------------------------------------------------------- board-reserved pins, G8 / G10 */
#define BOARD_RF_SWITCH_EN_PIN  3       /* G8: low = RF switch control enabled */
#define BOARD_RF_ANT_SEL_PIN    14      /* G8: low = built-in ceramic antenna, high = U.FL */
#define BOARD_BOOT_BUTTON_PIN   9       /* G10: BOOT button, active low (display-test frame step, US-2) */

/* ---------------------------------------------------------------- panel and timing givens */
#define EPD_WIDTH               240
#define EPD_HEIGHT              240
#define FRAME_BYTES             28800   /* G1 = 240 * 240 / 2 */
#define REFRESH_NOMINAL_MS      27000   /* G2, for the AC-5 TurnOn check in the log */
#define REFRESH_TOLERANCE_PCT   30      /* AC-5 / Q7 */
#define MIN_INTERVAL_S          180     /* G3, per power session (C15) */
#define WATCHDOG_S              300     /* G4 */

/* Colour codes, G11 */
#define EPD_BLACK               0x0
#define EPD_WHITE               0x1
#define EPD_YELLOW              0x2
#define EPD_RED                 0x3
#define EPD_BLUE                0x5
#define EPD_GREEN               0x6

/* Pauses taken from the demo sketch ESP32.ino (not part of G13) */
#define DEMO_SLEEP_TO_POWEROFF_MS   2000    /* ESP32.ino: Sleep(); delay(2000); DEV_Module_Exit() */
#define DEMO_CLEAR_TO_IMAGE_MS      1000    /* ESP32.ino: Clear(WHITE); delay(1000); next Init */

/* ---------------------------------------------------------------- network, A2 / C13 */
#define AP_SSID_PREFIX          "Keychain-"     /* + last 4 hex digits of the base MAC */
#define AP_MAX_CONNECTIONS      4
/* AP address: esp-netif's default soft-AP address, 192.168.4.1 (A2); read back and logged at boot */
#define DNS_ANSWER_TTL_S        300             /* from the ESP-IDF captive_portal example */
#define HTTPD_MAX_SOCKETS       10              /* LWIP_MAX_SOCKETS 16 - 3 httpd internal - 1 DNS - spare */

/* ---------------------------------------------------------------- display test (US-2) */
#define BOOT_BUTTON_POLL_MS     10
#define BOOT_BUTTON_DEBOUNCE_MS 50
