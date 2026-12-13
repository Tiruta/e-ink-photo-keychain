#include "display_test.h"
#include <Arduino.h>
#include <esp_timer.h>
#include "config.h"
#include "gen_frames.h"
#include "log.h"
#include "panel.h"
#include "watchdog.h"

namespace display_test {

static uint8_t s_bands[cfg::FRAME_BYTES];

struct Band {
  const char *name;
  uint8_t code;
};
// G11 order.
static const Band BANDS[6] = {
    {"black", cfg::CODE_BLACK}, {"white", cfg::CODE_WHITE}, {"yellow", cfg::CODE_YELLOW},
    {"red", cfg::CODE_RED},     {"blue", cfg::CODE_BLUE},   {"green", cfg::CODE_GREEN},
};

// Six vertical bands, 40 px (20 bytes) each, left to right in G11 order, packed per G12.
static void buildBands() {
  const uint16_t widthBytes = cfg::PANEL_W / 2;
  const uint16_t bandBytes = widthBytes / 6;  // 20
  for (uint16_t y = 0; y < cfg::PANEL_H; y++) {
    for (uint16_t i = 0; i < widthBytes; i++) {
      uint8_t c = BANDS[i / bandBytes].code;
      s_bands[(uint32_t)y * widthBytes + i] = (uint8_t)((c << 4) | c);
    }
  }
}

struct Frame {
  const char *label;
  const uint8_t *data;
};
static const Frame FRAMES[3] = {
    {"six colour bands", s_bands},
    {"Waveshare factory frame Image6color (G19)", gen::FACTORY_FRAME},
    {"out/face.bin (page packing end to end)", gen::FACE_FRAME},
};
static int s_index = 0;
static uint32_t s_shownCompleted = 0;

static void show(int i) {
  if (i == 0) {
    logf("display test step 1: six vertical bands, 40 px each, left to right:");
    for (int b = 0; b < 6; b++) {
      logf("  band %d, x %3d..%3d: %-6s code 0x%X (byte 0x%02X)", b + 1, b * 40, b * 40 + 39, BANDS[b].name,
           BANDS[b].code, (unsigned)((BANDS[b].code << 4) | BANDS[b].code));
    }
  } else {
    logf("display test step %d: %s", i + 1, FRAMES[i].label);
  }
  watchdog::arm(FRAMES[i].label);
  panel::start(FRAMES[i].data, FRAMES[i].label, false);  // C23 applies to system mode only
}

void setup() {
  pinMode(cfg::PIN_BOOT_BUTTON, INPUT_PULLUP);
  buildBands();
  logf("display test: BOOT (GPIO%u) shows the next frame; presses within %lu s of the last refresh are refused",
       cfg::PIN_BOOT_BUTTON, (unsigned long)cfg::MIN_INTERVAL_S);
  show(s_index);
}

void loop() {
  static int stable = HIGH, lastRead = HIGH;
  static uint32_t changedAt = 0;

  if (panel::completedCount() != s_shownCompleted) {
    s_shownCompleted = panel::completedCount();
    logf("display test: step %d is on the panel. Next BOOT press: %s", s_index + 1,
         FRAMES[(s_index + 1) % 3].label);
  }

  int r = digitalRead(cfg::PIN_BOOT_BUTTON);
  if (r != lastRead) {
    lastRead = r;
    changedAt = millis();
  }
  if (millis() - changedAt < cfg::BUTTON_DEBOUNCE_MS || r == stable) {
    delay(5);
    return;
  }
  stable = r;
  if (stable != LOW) return;  // act on press, not release

  if (panel::busy()) {
    logf("BOOT pressed: refused, a refresh is running");
    return;
  }
  int64_t end = panel::lastEndUs();
  if (end >= 0) {
    int64_t agoS = (esp_timer_get_time() - end) / 1000000;
    if (agoS < (int64_t)cfg::MIN_INTERVAL_S) {
      logf("BOOT pressed: refused, last refresh ended %lld s ago; %lld s remaining of the %lu s minimum (G3)",
           (long long)agoS, (long long)(cfg::MIN_INTERVAL_S - agoS), (unsigned long)cfg::MIN_INTERVAL_S);
      return;
    }
  }
  s_index = (s_index + 1) % 3;
  show(s_index);
}

}  // namespace display_test
