// watchdog.h: full restart if an upload or refresh has not completed within G4 of its start (US-7).
// The reason is logged at the moment of the restart and again after it, from memory that survives
// a software reset (C10: "each watchdog restart, with its reason").
#pragma once
#include <esp_timer.h>
#include <esp_system.h>
#include <esp_attr.h>

constexpr uint32_t WD_MAGIC = 0x4B435744;  // "KCWD"
static RTC_NOINIT_ATTR uint32_t s_wd_magic;
static RTC_NOINIT_ATTR char s_wd_reason[160];

static esp_timer_handle_t s_wd_timer = nullptr;
static const char *s_wd_what = "";
static uint32_t s_wd_started_ms = 0;

static void wd_fire(void *) {
  uint32_t elapsed_s = (millis() - s_wd_started_ms) / 1000;
  snprintf(s_wd_reason, sizeof s_wd_reason, "%s not completed %lu s after it started (G4 = %lu s)", s_wd_what,
           (unsigned long)elapsed_s, (unsigned long)WATCHDOG_S);
  s_wd_magic = WD_MAGIC;
  klog("wdog", "RESTART: %s", s_wd_reason);
  delay(200);  // let the log line reach the PC
  esp_restart();
}

static const char *wd_reset_reason_text(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "power-on";
    case ESP_RST_EXT: return "external pin";
    case ESP_RST_SW: return "software restart";
    case ESP_RST_PANIC: return "panic";
    case ESP_RST_INT_WDT: return "interrupt watchdog";
    case ESP_RST_TASK_WDT: return "task watchdog";
    case ESP_RST_WDT: return "other watchdog";
    case ESP_RST_DEEPSLEEP: return "deep sleep";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_SDIO: return "SDIO";
    case ESP_RST_USB: return "USB";
    case ESP_RST_JTAG: return "JTAG";
    default: return "unknown";
  }
}

static void wd_begin() {
  esp_reset_reason_t r = esp_reset_reason();
  klog("boot", "reset reason: %s (%d)", wd_reset_reason_text(r), (int)r);
  if (r == ESP_RST_SW && s_wd_magic == WD_MAGIC) {
    s_wd_reason[sizeof s_wd_reason - 1] = 0;
    klog("wdog", "the previous run was restarted by the G4 watchdog: %s", s_wd_reason);
  }
  s_wd_magic = 0;
  const esp_timer_create_args_t args = {
      .callback = wd_fire,
      .arg = nullptr,
      .dispatch_method = ESP_TIMER_TASK,
      .name = "g4_watchdog",
      .skip_unhandled_events = true,
  };
  esp_timer_create(&args, &s_wd_timer);
}

// Arm for something that started at started_ms (millis). `what` must be a string literal.
static void wd_arm(const char *what, uint32_t started_ms) {
  s_wd_what = what;
  s_wd_started_ms = started_ms;
  uint32_t elapsed = millis() - started_ms;
  uint32_t limit = WATCHDOG_S * 1000UL;
  uint32_t left_ms = elapsed < limit ? limit - elapsed : 1;
  esp_timer_stop(s_wd_timer);  // harmless if not running
  esp_timer_start_once(s_wd_timer, (uint64_t)left_ms * 1000ULL);
  klog("wdog", "armed: %s must complete within %lu s of its start (%lu s left)", what, (unsigned long)WATCHDOG_S,
       (unsigned long)(left_ms / 1000));
}

static void wd_disarm() {
  esp_timer_stop(s_wd_timer);
}
