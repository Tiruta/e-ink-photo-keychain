/*
 * Panel refresh service: one refresh at a time, on its own task (C8), each following the C9 power
 * cycle. Keeps the G3 bookkeeping for one power session (C15) and the G4 watchdog (US-7).
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef void (*refresh_done_fn)(void *arg);

typedef struct {
    const uint8_t *frame;       /* FRAME_BYTES, packed per G11/G12; must stay valid until done */
    const char *name;           /* for the log */
    bool clear_first;           /* C23: full white refresh before the image */
    int64_t started_us;         /* esp_timer time the upload / press started: the G4 watchdog base */
    refresh_done_fn done;       /* called on the refresh task once the refresh has completed */
    void *done_arg;
} refresh_job_t;

void refresh_init(void);

/* Log what the previous boot's watchdog recorded, if anything. Call once at boot. */
void refresh_log_previous_restart(void);

/* Atomically mark the panel busy. False if a refresh is already claimed or running. */
bool refresh_claim(void);

/* Give back a claim that will not become a refresh (e.g. the upload body never arrived). */
void refresh_unclaim(void);

/* Start the claimed refresh. Arms the G4 watchdog from job->started_us. */
void refresh_start(const refresh_job_t *job);

bool refresh_busy(void);

/* Milliseconds since the last completed refresh ended, or -1 if none in this power session. */
int64_t refresh_ms_since_last_end(void);
