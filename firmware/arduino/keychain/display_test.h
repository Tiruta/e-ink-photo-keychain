// display_test.h: DISPLAY_TEST mode (spec US-1, US-2, C11). No WiFi.
//   boot         six colour bands, one per Spectra 6 colour in G11 order, each named in the log
//   BOOT press   the next frame: Waveshare's factory frame (G19), then out/face.bin, then the bands again
//   A press within G3 of the end of the last refresh is refused, and the log shows the seconds left.
#pragma once
#include "gen_frames.h"  // FACTORY_FRAME (G19) and FACE_FRAME (out/face.bin), written by build.py

struct DtBand {
  const char *name;
  uint8_t code;
};
static const DtBand DT_BANDS[6] = {
    {"black", EPD_BLACK}, {"white", EPD_WHITE}, {"yellow", EPD_YELLOW},
    {"red", EPD_RED},     {"blue", EPD_BLUE},   {"green", EPD_GREEN},
};
constexpr int DT_BAND_ROWS = EPD_HEIGHT / 6;  // 40

struct DtFrame {
  const char *name;
  const uint8_t *data;  // nullptr = the bands, built at boot
};
static const DtFrame DT_FRAMES[3] = {
    {"six colour bands (US-1)", nullptr},
    {"Waveshare factory frame Image6color (G19)", FACTORY_FRAME},
    {"out/face.bin, judge against out/face.png (US-2)", FACE_FRAME},
};

static uint8_t *s_dt_bands = nullptr;
static int s_dt_next = 0;
static uint32_t s_dt_job_id = 0;

static void dt_build_bands() {
  s_dt_bands = (uint8_t *)malloc(FRAME_BYTES);
  if (!s_dt_bands) {
    klog("test", "no memory for the band frame");
    return;
  }
  for (int row = 0; row < EPD_HEIGHT; row++) {
    uint8_t c = DT_BANDS[row / DT_BAND_ROWS].code;
    memset(s_dt_bands + row * EPD_ROW_BYTES, (c << 4) | c, EPD_ROW_BYTES);
  }
}

static void dt_log_bands() {
  for (int b = 0; b < 6; b++) {
    klog("test", "band %d of 6, rows %3d-%3d%s: %-6s code 0x%X", b + 1, b * DT_BAND_ROWS,
         (b + 1) * DT_BAND_ROWS - 1, b == 0 ? " (top)" : b == 5 ? " (bottom)" : "", DT_BANDS[b].name,
         DT_BANDS[b].code);
  }
}

// Show frame `idx` if the G3 interval allows it. started_ms: when the press (or boot) happened.
static void dt_show(int idx, uint32_t started_ms) {
  uint32_t ago_s = 0;
  switch (refresh_try_claim(false, &ago_s)) {
    case CLAIM_BUSY:
      klog("test", "BOOT press ignored: a refresh is running");
      return;
    case CLAIM_TOO_SOON:
      klog("test", "BOOT press refused: %lu s remaining of the %lu s minimum interval (G3)",
           (unsigned long)(MIN_INTERVAL_S - ago_s), (unsigned long)MIN_INTERVAL_S);
      return;
    case CLAIM_OK:
      break;
  }
  const uint8_t *frame = DT_FRAMES[idx].data ? DT_FRAMES[idx].data : s_dt_bands;
  if (!frame) {
    klog("test", "frame %d has no data; skipped", idx);
    portENTER_CRITICAL(&s_state_mux);
    s_busy = false;
    portEXIT_CRITICAL(&s_state_mux);
    return;
  }
  klog("test", "showing frame %d of 3: %s", idx + 1, DT_FRAMES[idx].name);
  if (idx == 0) dt_log_bands();
  s_dt_next = (idx + 1) % 3;
  RefreshJob job = {++s_dt_job_id, frame, nullptr, false, started_ms, "display-test refresh"};
  refresh_start(job);
}

static void display_test_begin() {
  klog("test", "DISPLAY_TEST mode: no WiFi. Press BOOT (GPIO%d) for the next frame.", PIN_BOOT_BUTTON);
  pinMode(PIN_BOOT_BUTTON, INPUT_PULLUP);
  dt_build_bands();
  dt_show(0, millis());
}

// Debounced BOOT button: act on a press that stays low for 30 ms.
static void display_test_loop() {
  static int stable = HIGH, last_read = HIGH;
  static uint32_t changed_ms = 0;
  int v = digitalRead(PIN_BOOT_BUTTON);
  if (v != last_read) {
    last_read = v;
    changed_ms = millis();
  }
  if (v != stable && millis() - changed_ms >= 30) {
    stable = v;
    if (stable == LOW) {
      klog("test", "BOOT pressed; next is frame %d of 3", s_dt_next + 1);
      dt_show(s_dt_next, millis());
    }
  }
}
