/*
 * Keychain firmware, ESP-IDF build (firmware spec 0.5).
 * Seeed XIAO ESP32-C6 + Waveshare 1.54" e-Paper Module (E), Spectra 6.
 */
#include "config.h"
#include "dev_config.h"
#include "refresh.h"
#if CONFIG_KEYCHAIN_MODE_SYSTEM
#include "portal.h"
#else
#include "display_test.h"
#endif

#include "driver/gpio.h"
#include "esp_app_desc.h"
#include "esp_idf_version.h"
#include "esp_log.h"

static const char *TAG = "keychain";

#if CONFIG_KEYCHAIN_MODE_SYSTEM
#define MODE_NAME "SYSTEM"
#else
#define MODE_NAME "DISPLAY_TEST"
#endif
#if CONFIG_KEYCHAIN_CAPTIVE_PLAN_A
#define PLAN_NAME "A (popup)"
#else
#define PLAN_NAME "B (no popup)"
#endif
#if CONFIG_KEYCHAIN_CLEAR_WHITE
#define CLEAR_NAME "WHITE"
#else
#define CLEAR_NAME "OFF"
#endif

/* C6 / G8: built-in ceramic antenna, selected explicitly at boot in both modes. */
static void select_antenna(void)
{
    gpio_config_t out = {
        .pin_bit_mask = (1ULL << BOARD_RF_SWITCH_EN_PIN) | (1ULL << BOARD_RF_ANT_SEL_PIN),
        .mode = GPIO_MODE_INPUT_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&out));
    gpio_set_level(BOARD_RF_SWITCH_EN_PIN, 0);
    gpio_set_level(BOARD_RF_ANT_SEL_PIN, 0);
    ESP_LOGI(TAG, "antenna: GPIO%d=%d (RF switch control on), GPIO%d=%d (built-in ceramic antenna)",
             BOARD_RF_SWITCH_EN_PIN, gpio_get_level(BOARD_RF_SWITCH_EN_PIN),
             BOARD_RF_ANT_SEL_PIN, gpio_get_level(BOARD_RF_ANT_SEL_PIN));
}

static void boot_log(void)
{
    const esp_app_desc_t *app = esp_app_get_description();
    ESP_LOGI(TAG, "==== E-Ink Photo Keychain ====");
    ESP_LOGI(TAG, "framework: %s %s, app %s (%s), built %s %s", KC_FRAMEWORK, esp_get_idf_version(),
             app->version, KC_SPEC_VERSION, app->date, app->time);
    ESP_LOGI(TAG, "mode: %s | captive plan: %s | CLEAR_BEFORE_IMAGE: %s%s", MODE_NAME, PLAN_NAME, CLEAR_NAME,
             KC_DEBUG_HANG ? " | DEBUG: REFRESH NEVER ENDS (AC-11)" : "");
    ESP_LOGI(TAG, "pins (G5): DIN GPIO%d, CLK GPIO%d, CS GPIO%d, DC GPIO%d, RST GPIO%d, BUSY GPIO%d, PWR GPIO%d",
             EPD_MOSI_PIN, EPD_SCK_PIN, EPD_CS_PIN, EPD_DC_PIN, EPD_RST_PIN, EPD_BUSY_PIN, EPD_PWR_PIN);
    ESP_LOGI(TAG, "SPI %d Hz mode %d | BUSY LOW = busy (G14) | frame %d B | G2 %d ms | G3 %d s | G4 %d s",
             EPD_SPI_CLOCK_HZ, EPD_SPI_MODE, FRAME_BYTES, REFRESH_NOMINAL_MS, MIN_INTERVAL_S, WATCHDOG_S);
}

void app_main(void)
{
    boot_log();
    refresh_log_previous_restart();
    select_antenna();
    DEV_Module_Init();
    ESP_LOGI(TAG, "panel module unpowered: PWR GPIO%d reads %d", EPD_PWR_PIN, DEV_Digital_Read(EPD_PWR_PIN));
    refresh_init();

#if CONFIG_KEYCHAIN_MODE_SYSTEM
    portal_start();
#else
    ESP_LOGI(TAG, "display test: no WiFi");
    display_test_run();
#endif
}
