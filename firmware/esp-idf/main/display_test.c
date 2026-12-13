/*
 * Display-test mode. See display_test.h.
 *
 * Frames, in order, one per refresh: six bands (generated), Waveshare's factory frame (G19,
 * Image6color from the demo's ImageData.cpp), out/face.bin. After face.bin the next press starts
 * again from the bands.
 */
#include "display_test.h"
#include "config.h"
#include "refresh.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "display_test";

/* Embedded at build time by tools/embed_assets.py, both checked to be FRAME_BYTES long. */
extern const uint8_t factory_start[] asm("_binary_factory_bin_start");
extern const uint8_t face_start[] asm("_binary_face_bin_start");

static uint8_t s_bands[FRAME_BYTES];

typedef struct {
    const uint8_t *frame;
    const char *name;
} test_frame_t;

static const struct {
    uint8_t code;
    const char *name;
} BANDS[6] = {      /* G11 order */
    { EPD_BLACK, "black" }, { EPD_WHITE, "white" }, { EPD_YELLOW, "yellow" },
    { EPD_RED, "red" },     { EPD_BLUE, "blue" },   { EPD_GREEN, "green" },
};

static void make_bands(void)
{
    const int rows_per_band = EPD_HEIGHT / 6;           /* 40 */
    const int bytes_per_row = EPD_WIDTH / 2;            /* 120, G12 */
    for (int b = 0; b < 6; b++) {
        uint8_t c = BANDS[b].code;
        uint8_t v = (uint8_t)((c << 4) | c);
        for (int row = b * rows_per_band; row < (b + 1) * rows_per_band; row++) {
            for (int i = 0; i < bytes_per_row; i++) {
                s_bands[row * bytes_per_row + i] = v;
            }
        }
        ESP_LOGI(TAG, "band %d of 6, rows %3d-%3d (top to bottom): %-6s code 0x%X, bytes 0x%02X",
                 b + 1, b * rows_per_band, (b + 1) * rows_per_band - 1, BANDS[b].name, c, v);
    }
}

static void submit(const test_frame_t *f, int64_t started_us)
{
    if (!refresh_claim()) {
        ESP_LOGW(TAG, "refresh already running; %s not started", f->name);
        return;
    }
    refresh_job_t job = {
        .frame = f->frame,
        .name = f->name,
        .clear_first = false,       /* C23 applies to system-mode uploads */
        .started_us = started_us,
    };
    refresh_start(&job);
}

void display_test_run(void)
{
    make_bands();
    const test_frame_t frames[3] = {
        { s_bands, "six bands (US-1)" },
        { factory_start, "factory frame G19 (US-2 step 2)" },
        { face_start, "out/face.bin (US-2 step 3)" },
    };

    gpio_config_t btn = {
        .pin_bit_mask = 1ULL << BOARD_BOOT_BUTTON_PIN,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&btn));

    int idx = 0;
    ESP_LOGI(TAG, "step 1: %s", frames[idx].name);
    submit(&frames[idx], esp_timer_get_time());
    ESP_LOGI(TAG, "press BOOT for the next frame (%s); presses within %d s of the last refresh are refused",
             frames[1].name, MIN_INTERVAL_S);

    int last = 1;                   /* pulled up: 1 = released */
    int64_t low_since = -1;
    bool handled = false;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(BOOT_BUTTON_POLL_MS));
        int lv = gpio_get_level(BOARD_BOOT_BUTTON_PIN);
        int64_t now = esp_timer_get_time();
        if (lv == 0 && last == 1) {
            low_since = now;
            handled = false;
        }
        last = lv;
        if (lv != 0 || handled || (now - low_since) < (int64_t)BOOT_BUTTON_DEBOUNCE_MS * 1000) {
            continue;
        }
        handled = true;             /* one action per press */

        int next = (idx + 1) % 3;
        if (refresh_busy()) {
            ESP_LOGW(TAG, "BOOT: refused, a refresh is running");
            continue;
        }
        int64_t ago_ms = refresh_ms_since_last_end();
        if (ago_ms >= 0 && ago_ms < (int64_t)MIN_INTERVAL_S * 1000) {
            int64_t left_s = ((int64_t)MIN_INTERVAL_S * 1000 - ago_ms + 999) / 1000;
            ESP_LOGW(TAG, "BOOT: refused, %lld s remaining (last refresh ended %lld s ago, G3 = %d s); next would be %s",
                     (long long)left_s, (long long)(ago_ms / 1000), MIN_INTERVAL_S, frames[next].name);
            continue;
        }
        idx = next;
        ESP_LOGI(TAG, "BOOT: step %d: %s", idx + 1, frames[idx].name);
        submit(&frames[idx], low_since);
    }
}
