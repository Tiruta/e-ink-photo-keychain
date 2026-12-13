#include "watchdog.h"
#include <esp_timer.h>
#include <esp_system.h>
#include <esp_attr.h>
#include "config.h"
#include "log.h"

namespace watchdog {

static esp_timer_handle_t s_timer = nullptr;
static volatile bool s_armed = false;
static char s_what[64] = "";
static int64_t s_armedAtUs = 0;

// Survives esp_restart() (not a power cycle), so the next boot can report why it restarted.
static constexpr uint32_t MAGIC = 0x4B435744;  // "KCWD"
RTC_NOINIT_ATTR static uint32_t s_rtcMagic;
RTC_NOINIT_ATTR static char s_rtcReason[128];

static void onExpire(void *) {
  unsigned long s = (unsigned long)((esp_timer_get_time() - s_armedAtUs) / 1000000);
  snprintf(s_rtcReason, sizeof(s_rtcReason), "%.60s did not complete within %lu s (%lu s since it started)", s_what,
           (unsigned long)cfg::WATCHDOG_S, s);
  s_rtcMagic = MAGIC;
  logf("WATCHDOG restart: %s", s_rtcReason);
  logFlush();
  delay(200);
  esp_restart();
}

void begin() {
  esp_reset_reason_t r = esp_reset_reason();
  if (r == ESP_RST_SW && s_rtcMagic == MAGIC) {
    s_rtcReason[sizeof(s_rtcReason) - 1] = '\0';
    logf("boot: previous run was restarted by the watchdog: %s", s_rtcReason);
  } else {
    logf("boot: reset reason %d (not a watchdog restart)", (int)r);
  }
  s_rtcMagic = 0;
  esp_timer_create_args_t args = {};
  args.callback = &onExpire;
  args.name = "kc_watchdog";
  esp_timer_create(&args, &s_timer);
}

void arm(const char *what) {
  if (!s_timer) return;
  esp_timer_stop(s_timer);
  snprintf(s_what, sizeof(s_what), "%s", what);
  s_armedAtUs = esp_timer_get_time();
  s_armed = true;
  esp_timer_start_once(s_timer, (uint64_t)cfg::WATCHDOG_S * 1000000ULL);
  logf("watchdog armed: %s, restart in %lu s unless it completes", s_what, (unsigned long)cfg::WATCHDOG_S);
}

void disarm(const char *why) {
  if (!s_timer || !s_armed) return;
  esp_timer_stop(s_timer);
  s_armed = false;
  logf("watchdog disarmed after %.1f s: %s", (esp_timer_get_time() - s_armedAtUs) / 1e6f, why);
}

bool armed() { return s_armed; }

}  // namespace watchdog
