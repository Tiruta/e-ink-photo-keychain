// refresh.h: the panel is driven only by the refresh task, so the DNS and HTTP servers keep
// answering while a refresh runs (spec C8). This file also keeps the busy flag and the end time of
// the last refresh, which the upload contract and the BOOT button both check (C12, C15, US-2).
#pragma once

enum ClaimResult { CLAIM_OK, CLAIM_BUSY, CLAIM_TOO_SOON };

struct RefreshJob {
  uint32_t id;
  const uint8_t *frame;    // FRAME_BYTES, packed per G11 / G12
  void *owned;             // freed after the refresh (an upload's buffer), or nullptr
  bool clear_white_first;  // C23
  uint32_t started_ms;     // when the upload or the BOOT press started, for the G4 watchdog
  const char *label;       // string literal
};

static portMUX_TYPE s_state_mux = portMUX_INITIALIZER_UNLOCKED;
static bool s_busy = false;
static bool s_have_last_end = false;  // C15: no record after a cold boot, so the first upload never gets 409
static uint32_t s_last_end_ms = 0;
static QueueHandle_t s_job_queue = nullptr;
static void (*s_on_refresh_done)(uint32_t job_id) = nullptr;

// Contract order after the size check (firmware/CONTRACT.md): busy -> 503, else too soon -> 409,
// else claim the panel. *ago_s is the whole seconds since the last refresh ended (truncated).
static ClaimResult refresh_try_claim(bool force, uint32_t *ago_s) {
  uint32_t now = millis();
  ClaimResult res;
  portENTER_CRITICAL(&s_state_mux);
  uint32_t ago_ms = now - s_last_end_ms;
  if (s_busy) {
    res = CLAIM_BUSY;
  } else if (!force && s_have_last_end && ago_ms < MIN_INTERVAL_S * 1000UL) {
    res = CLAIM_TOO_SOON;
    *ago_s = ago_ms / 1000;
  } else {
    s_busy = true;
    res = CLAIM_OK;
  }
  portEXIT_CRITICAL(&s_state_mux);
  return res;
}

// One full power cycle per refresh (C9): PWR high, Init, frame write, TurnOn, Sleep, PWR low.
// frame == nullptr writes all white (the demo's Clear(WHITE)).
static void panel_cycle(const uint8_t *frame, const char *what) {
  klog("refresh", "-- panel refresh: %s", what);
  epd_power_on();
  epd_init();
  if (frame) {
    epd_write_frame(frame);
  } else {
    epd_write_solid(EPD_WHITE);
  }
  epd_turn_on();
  epd_sleep();
  epd_power_off();
}

static void refresh_task(void *) {
  RefreshJob job;
  for (;;) {
    if (xQueueReceive(s_job_queue, &job, portMAX_DELAY) != pdTRUE) continue;
    uint32_t t0 = millis();
    klog("refresh", "#%lu start: %s%s", (unsigned long)job.id, job.label,
         job.clear_white_first ? ", white refresh first (CLEAR_BEFORE_IMAGE=WHITE)" : "");
    if (job.clear_white_first) panel_cycle(nullptr, "clear to white");
    panel_cycle(job.frame, "image");
    uint32_t end = millis();
    portENTER_CRITICAL(&s_state_mux);
    s_busy = false;
    s_have_last_end = true;
    s_last_end_ms = end;
    portEXIT_CRITICAL(&s_state_mux);
    wd_disarm();
    free(job.owned);
    klog("refresh", "#%lu done in %lu ms; next refresh allowed in %lu s (G3)", (unsigned long)job.id,
         (unsigned long)(end - t0), (unsigned long)MIN_INTERVAL_S);
    if (s_on_refresh_done) s_on_refresh_done(job.id);
  }
}

static void refresh_begin() {
  s_job_queue = xQueueCreate(1, sizeof(RefreshJob));
  xTaskCreate(refresh_task, "refresh", 6144, nullptr, 1, nullptr);
}

// Call only after refresh_try_claim returned CLAIM_OK.
static void refresh_start(const RefreshJob &job) {
  wd_arm(job.label, job.started_ms);
  xQueueSend(s_job_queue, &job, portMAX_DELAY);
}
