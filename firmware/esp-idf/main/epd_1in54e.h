/*
 * Waveshare 1.54" e-Paper (E), Spectra 6: driver ported from the demo EPD_1in54e.cpp / .h
 * (waveshare-1in54e/repo/example/ESP32/, commit c47e06c). The command sequence is G13, unchanged.
 *
 * Changes from the demo, none of which touch the bytes or delays:
 *  - the demo's Display() and Clear() = frame write + TurnOnDisplay(); here the two halves are
 *    separate calls so the refresh can log each C9 step;
 *  - each BUSY wait is logged with its duration and the level seen (C10, AC-13);
 *  - TurnOn returns its total BUSY time for the AC-5 check.
 */
#pragma once

#include <stdint.h>

void     EPD_1IN54E_Init(void);
void     EPD_1IN54E_WriteFrame(const uint8_t *image);   /* cmd 0x10 + G1 bytes (demo Display, first half) */
void     EPD_1IN54E_WriteFill(uint8_t color);           /* cmd 0x10 + G1 x (c<<4|c) (demo Clear, first half) */
uint32_t EPD_1IN54E_TurnOnDisplay(void);                /* returns total BUSY-low time, ms */
void     EPD_1IN54E_Sleep(void);
