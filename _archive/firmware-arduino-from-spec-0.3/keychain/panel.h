// panel.h: runs panel refreshes on their own FreeRTOS task (firmware spec C8), each with the full
// power cycle of C9: PWR high -> Init -> frame write -> TurnOn -> Sleep -> PWR low.
#pragma once
#include <Arduino.h>

namespace panel {

void begin(bool debugHang);

// Queues one refresh of `frame` (G1 bytes, which must stay unchanged until it completes). With
// clearWhiteFirst, a full white refresh runs first, inside the same power cycle (C23).
// Returns false, and does nothing, if a refresh is already running.
bool start(const uint8_t *frame, const char *label, bool clearWhiteFirst);

bool busy();
// Number of refreshes completed since boot. Callers poll it to learn that theirs has finished.
uint32_t completedCount();
// esp_timer time (us) when the last refresh completed, or -1 if none has in this power session (C15).
int64_t lastEndUs();

}  // namespace panel
