/*
 * Display-test mode (C11, US-1, US-2): no WiFi. Six colour bands at boot, then each BOOT press
 * shows the next embedded frame, refused within G3 of the last refresh.
 */
#pragma once

void display_test_run(void);    /* never returns */
