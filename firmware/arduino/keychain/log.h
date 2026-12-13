// log.h: one-line log records on USB Serial/JTAG at 115200 baud (spec C10).
// Format: [seconds.millis] tag     message
#pragma once
#include <stdarg.h>

static SemaphoreHandle_t s_log_lock = nullptr;

static void log_begin() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // never block when no USB host is listening (keychain on a phone charger)
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 1000) {
    delay(10);  // give a connected PC a moment to attach, so the boot log is not lost
  }
  s_log_lock = xSemaphoreCreateMutex();
}

static void klog(const char *tag, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void klog(const char *tag, const char *fmt, ...) {
  char msg[256];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(msg, sizeof msg, fmt, ap);
  va_end(ap);
  uint32_t ms = millis();
  if (s_log_lock) xSemaphoreTake(s_log_lock, portMAX_DELAY);
  Serial.printf("[%6lu.%03lu] %-7s %s\n", (unsigned long)(ms / 1000), (unsigned long)(ms % 1000), tag, msg);
  if (s_log_lock) xSemaphoreGive(s_log_lock);
}
