#include "panel.h"
#include <atomic>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include "config.h"
#include "epd_1in54e.h"
#include "log.h"
#include "watchdog.h"

namespace panel {

struct Job {
  const uint8_t *frame;
  char label[48];
  bool clearWhiteFirst;
};

static TaskHandle_t s_task = nullptr;
static SemaphoreHandle_t s_mutex = nullptr;
static Job s_job;
static bool s_busy = false;  // guarded by s_mutex
static std::atomic<uint32_t> s_completed{0};
static std::atomic<int64_t> s_lastEndUs{-1};

static void logTurnOn(const char *what) {
  uint32_t ms = epd::lastTurnOnBusyMs();
  uint32_t lo = cfg::REFRESH_EXPECTED_MS * (100 - cfg::REFRESH_TOLERANCE_PCT) / 100;
  uint32_t hi = cfg::REFRESH_EXPECTED_MS * (100 + cfg::REFRESH_TOLERANCE_PCT) / 100;
  logf("TurnOn (%s) BUSY total %lu ms; G2 = %lu ms, +-%lu %% window %lu..%lu ms: %s", what, (unsigned long)ms,
       (unsigned long)cfg::REFRESH_EXPECTED_MS, (unsigned long)cfg::REFRESH_TOLERANCE_PCT, (unsigned long)lo,
       (unsigned long)hi, (ms >= lo && ms <= hi) ? "inside" : "OUTSIDE");
}

static void runJob(const Job &job) {
  int64_t t0 = esp_timer_get_time();
  logf("refresh start: %s, clear before image: %s", job.label, job.clearWhiteFirst ? "WHITE" : "OFF");

  epd::powerOn();
  logf("PWR high (GPIO%u)", cfg::PIN_EPD_PWR);

  if (job.clearWhiteFirst) {
    epd::init();
    epd::writeFill(cfg::CODE_WHITE);
    logf("frame write: %u bytes of white (0x%02X) for the clear", (unsigned)cfg::FRAME_BYTES,
         (unsigned)((cfg::CODE_WHITE << 4) | cfg::CODE_WHITE));
    epd::turnOnDisplay();
    logTurnOn("clear to white");
  }

  epd::init();
  epd::writeFrame(job.frame);
  logf("frame write: %u bytes (%s)", (unsigned)cfg::FRAME_BYTES, job.label);
  epd::turnOnDisplay();
  logTurnOn("image");

  epd::sleep();
  logf("sleep issued (cmd 0x07, data 0xA5)");
  epd::powerOff();
  logf("PWR low (GPIO%u), RST low: module unpowered", cfg::PIN_EPD_PWR);

  int64_t end = esp_timer_get_time();
  logf("refresh done: %s in %.1f s", job.label, (end - t0) / 1e6f);
  watchdog::disarm("refresh completed");

  xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_lastEndUs = end;
  s_busy = false;
  s_completed++;
  xSemaphoreGive(s_mutex);
}

static void taskMain(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    runJob(s_job);
  }
}

void begin(bool debugHang) {
  s_mutex = xSemaphoreCreateMutex();
  epd::begin();
  epd::setDebugHang(debugHang);
  xTaskCreate(taskMain, "panel", 6144, nullptr, 2, &s_task);
}

bool start(const uint8_t *frame, const char *label, bool clearWhiteFirst) {
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  if (s_busy) {
    xSemaphoreGive(s_mutex);
    return false;
  }
  s_busy = true;
  s_job.frame = frame;
  snprintf(s_job.label, sizeof(s_job.label), "%s", label);
  s_job.clearWhiteFirst = clearWhiteFirst;
  xSemaphoreGive(s_mutex);
  xTaskNotifyGive(s_task);
  return true;
}

bool busy() {
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  bool b = s_busy;
  xSemaphoreGive(s_mutex);
  return b;
}

uint32_t completedCount() { return s_completed.load(); }
int64_t lastEndUs() { return s_lastEndUs.load(); }

}  // namespace panel
