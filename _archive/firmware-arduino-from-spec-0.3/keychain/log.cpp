#include "log.h"
#include <stdarg.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

static SemaphoreHandle_t s_logMutex = nullptr;

void logBegin() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  // On a charger or power bank there is no USB host. Never let logging stall the firmware.
  Serial.setTxTimeoutMs(0);
#endif
  s_logMutex = xSemaphoreCreateMutex();
  // Give a host that is already connected a moment to open the port, so the boot log is not lost.
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 1500) delay(10);
}

void logf(const char *fmt, ...) {
  char line[256];
  uint32_t ms = millis();
  int n = snprintf(line, sizeof(line), "[%5lu.%03lu] ", (unsigned long)(ms / 1000), (unsigned long)(ms % 1000));
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(line + n, sizeof(line) - n, fmt, ap);
  va_end(ap);
  if (s_logMutex) xSemaphoreTake(s_logMutex, portMAX_DELAY);
  Serial.println(line);
  if (s_logMutex) xSemaphoreGive(s_logMutex);
}

void logFlush() {
  Serial.flush();
}
