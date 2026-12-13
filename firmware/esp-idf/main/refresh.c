/*
 * Panel refresh service. See refresh.h.
 */
#include "refresh.h"
#include "config.h"
#include "dev_config.h"
#include "epd_1in54e.h"

#include <stdio.h>
#include <string.h>

#include "esp_attr.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

static const char *TAG = "refresh";

/* Below httpd and DNS (priority 5) so they keep answering during the frame write (C8, AC-9). */
#define REFRESH_TASK_PRIO   2
#define REFRESH_TASK_STACK  4096

static QueueHandle_t s_queue;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_busy;
static int64_t s_last_end_us = -1;      /* C15: no record after a cold boot */
static uint32_t s_count;
static esp_timer_handle_t s_watchdog;
static int64_t s_watchdog_base_us;

/* G4 watchdog reason, kept across the software restart so the next boot can log it too. */
#define RESTART_MAGIC 0x4B435744u   /* "KCWD" */
static RTC_NOINIT_ATTR uint32_t s_restart_magic;
static RTC_NOINIT_ATTR char s_restart_reason[96];

/* ------------------------------------------------------------------ G4 watchdog */

static void watchdog_fire(void *arg)
{
    (void)arg;
    int64_t since = (esp_timer_get_time() - s_watchdog_base_us) / 1000000;
    snprintf(s_restart_reason, sizeof(s_restart_reason),
             "G4 watchdog: upload/refresh #%lu not completed %lld s after it started",
             (unsigned long)s_count, (long long)since);
    s_restart_magic = RESTART_MAGIC;
    ESP_LOGE(TAG, "%s; restarting now", s_restart_reason);
    esp_restart();
}

void refresh_log_previous_restart(void)
{
    esp_reset_reason_t r = esp_reset_reason();
    if (r == ESP_RST_SW && s_restart_magic == RESTART_MAGIC) {
        s_restart_reason[sizeof(s_restart_reason) - 1] = '\0';
        ESP_LOGW(TAG, "previous restart: %s", s_restart_reason);
    } else {
        ESP_LOGI(TAG, "reset reason: %d (no watchdog restart recorded)", (int)r);
    }
    s_restart_magic = 0;
}

static void watchdog_arm(int64_t started_us)
{
    s_watchdog_base_us = started_us;
    int64_t left_us = (int64_t)WATCHDOG_S * 1000000 - (esp_timer_get_time() - started_us);
    if (left_us < 1000) {
        left_us = 1000;
    }
    esp_timer_stop(s_watchdog);     /* not running: harmless error */
    ESP_ERROR_CHECK(esp_timer_start_once(s_watchdog, (uint64_t)left_us));
    ESP_LOGI(TAG, "G4 watchdog armed: restart in %lld s unless the refresh completes",
             (long long)(left_us / 1000000));
}

static void watchdog_disarm(void)
{
    esp_timer_stop(s_watchdog);
}

/* ------------------------------------------------------------------ C9 power cycle */

static void panel_cycle(const uint8_t *frame, uint8_t fill, const char *what)
{
    int64_t t0 = esp_timer_get_time();
    ESP_LOGI(TAG, "[%s] C9 1/6 PWR high (GPIO%d)", what, EPD_PWR_PIN);
    DEV_Power_On();

#if KC_DEBUG_HANG
    ESP_LOGW(TAG, "[%s] DEBUG_REFRESH_NEVER_ENDS: this refresh will never finish (AC-11)", what);
    for (uint32_t s = 0;; s += 10) {
        vTaskDelay(pdMS_TO_TICKS(10000));
        ESP_LOGW(TAG, "[%s] debug hang: still stuck after %lu s", what, (unsigned long)(s + 10));
    }
#endif

    ESP_LOGI(TAG, "[%s] C9 2/6 Init", what);
    EPD_1IN54E_Init();

    int64_t tw = esp_timer_get_time();
    if (frame) {
        ESP_LOGI(TAG, "[%s] C9 3/6 frame write: cmd 0x10 + %d bytes", what, FRAME_BYTES);
        EPD_1IN54E_WriteFrame(frame);
    } else {
        ESP_LOGI(TAG, "[%s] C9 3/6 frame write: cmd 0x10 + %d x 0x%02X (fill)", what, FRAME_BYTES,
                 (unsigned)((fill << 4) | fill));
        EPD_1IN54E_WriteFill(fill);
    }
    ESP_LOGI(TAG, "[%s] frame write took %lld ms", what, (long long)((esp_timer_get_time() - tw) / 1000));

    ESP_LOGI(TAG, "[%s] C9 4/6 TurnOn", what);
    uint32_t busy_ms = EPD_1IN54E_TurnOnDisplay();
    const uint32_t lo = REFRESH_NOMINAL_MS * (100 - REFRESH_TOLERANCE_PCT) / 100;
    const uint32_t hi = REFRESH_NOMINAL_MS * (100 + REFRESH_TOLERANCE_PCT) / 100;
    ESP_LOGI(TAG, "[%s] TurnOn BUSY total %lu ms (G2 %d ms +/-%d%% = %lu..%lu ms: %s)", what,
             (unsigned long)busy_ms, REFRESH_NOMINAL_MS, REFRESH_TOLERANCE_PCT, (unsigned long)lo,
             (unsigned long)hi, (busy_ms >= lo && busy_ms <= hi) ? "in range" : "OUT OF RANGE");

    ESP_LOGI(TAG, "[%s] C9 5/6 Sleep issued (cmd 0x07, data 0xA5)", what);
    EPD_1IN54E_Sleep();
    DEV_Delay_ms(DEMO_SLEEP_TO_POWEROFF_MS);

    DEV_Module_Exit();
    ESP_LOGI(TAG, "[%s] C9 6/6 PWR low issued (GPIO%d reads %d), RST low", what, EPD_PWR_PIN,
             DEV_Digital_Read(EPD_PWR_PIN));
    ESP_LOGI(TAG, "[%s] cycle done in %lld ms", what, (long long)((esp_timer_get_time() - t0) / 1000));
}

/* ------------------------------------------------------------------ task */

static void refresh_task(void *arg)
{
    (void)arg;
    refresh_job_t job;
    for (;;) {
        if (xQueueReceive(s_queue, &job, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        int64_t t0 = esp_timer_get_time();
        ESP_LOGI(TAG, "refresh #%lu start: %s%s", (unsigned long)s_count, job.name,
                 job.clear_first ? " (CLEAR_BEFORE_IMAGE=WHITE: white refresh first)" : "");
        if (job.clear_first) {
            panel_cycle(NULL, EPD_WHITE, "clear white");
            DEV_Delay_ms(DEMO_CLEAR_TO_IMAGE_MS);
        }
        panel_cycle(job.frame, 0, job.name);

        /* Same order as the mock: record the end, clear busy, then answer. */
        int64_t end = esp_timer_get_time();
        watchdog_disarm();
        taskENTER_CRITICAL(&s_lock);
        s_last_end_us = end;
        s_busy = false;
        taskEXIT_CRITICAL(&s_lock);
        ESP_LOGI(TAG, "refresh #%lu complete in %lld ms (%lld ms since the request started)",
                 (unsigned long)s_count, (long long)((end - t0) / 1000), (long long)((end - job.started_us) / 1000));
        if (job.done) {
            job.done(job.done_arg);
        }
    }
}

void refresh_init(void)
{
    const esp_timer_create_args_t wd = { .callback = watchdog_fire, .name = "g4_watchdog" };
    ESP_ERROR_CHECK(esp_timer_create(&wd, &s_watchdog));
    s_queue = xQueueCreate(1, sizeof(refresh_job_t));
    configASSERT(s_queue);
    BaseType_t ok = xTaskCreate(refresh_task, "refresh", REFRESH_TASK_STACK, NULL, REFRESH_TASK_PRIO, NULL);
    configASSERT(ok == pdPASS);
}

bool refresh_claim(void)
{
    bool got = false;
    taskENTER_CRITICAL(&s_lock);
    if (!s_busy) {
        s_busy = true;
        got = true;
    }
    taskEXIT_CRITICAL(&s_lock);
    return got;
}

void refresh_unclaim(void)
{
    taskENTER_CRITICAL(&s_lock);
    s_busy = false;
    taskEXIT_CRITICAL(&s_lock);
}

void refresh_start(const refresh_job_t *job)
{
    s_count++;
    watchdog_arm(job->started_us);
    BaseType_t ok = xQueueSend(s_queue, job, 0);
    configASSERT(ok == pdTRUE);     /* the claim guarantees the queue is empty */
}

bool refresh_busy(void)
{
    taskENTER_CRITICAL(&s_lock);
    bool b = s_busy;
    taskEXIT_CRITICAL(&s_lock);
    return b;
}

int64_t refresh_ms_since_last_end(void)
{
    taskENTER_CRITICAL(&s_lock);
    int64_t end = s_last_end_us;
    taskEXIT_CRITICAL(&s_lock);
    return end < 0 ? -1 : (esp_timer_get_time() - end) / 1000;
}
