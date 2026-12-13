// log.h: serial log on USB Serial/JTAG at 115200 baud (firmware spec C10).
#pragma once
#include <Arduino.h>

void logBegin();
// printf-style line with a "[  12.345]" uptime prefix. Safe to call from any task.
void logf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void logFlush();
