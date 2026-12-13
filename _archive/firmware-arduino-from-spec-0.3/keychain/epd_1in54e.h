// epd_1in54e.h: driver for the Waveshare 1.54" e-Paper Module (E), Spectra 6.
//
// Ported from Waveshare's demo for this exact panel (firmware spec C7, C17):
//   waveshare-1in54e/repo/example/ESP32/EPD_1in54e.cpp, EPD_1in54e.h, DEV_Config.cpp
//   (waveshareteam/1.54inch_e-Paper_E, commit c47e06c, Apache-2.0; the source files also carry an
//   MIT-style notice from the Waveshare team).
// Changes from the demo: hardware SPI instead of bit-banging (C24), pins from config.h (C5), every
// BUSY wait is logged (C10), and PWR is switched per refresh (C9). The command bytes, data bytes and
// delays are the demo's, one for one (G13, AC-14).
#pragma once
#include <Arduino.h>

namespace epd {

// GPIO and SPI setup. The demo's GPIO_Config + DEV_Module_Init, except that PWR starts low: the
// module stays unpowered until a refresh (C9).
void begin();

void powerOn();   // PWR high (demo GPIO_Config: digitalWrite(EPD_PWR_PIN, HIGH))
void powerOff();  // PWR low, RST low (demo DEV_Module_Exit)

void init();                              // EPD_1IN54E_Init
void writeFrame(const uint8_t *frame);    // cmd 0x10 + G1 data bytes (from EPD_1IN54E_Display)
void writeFill(uint8_t code);             // cmd 0x10 + G1 bytes of (code<<4)|code (from EPD_1IN54E_Clear)
void turnOnDisplay();                     // EPD_1IN54E_TurnOnDisplay
void sleep();                             // EPD_1IN54E_Sleep

// Total ms spent in BUSY waits during the last turnOnDisplay() (AC-5, AC-13).
uint32_t lastTurnOnBusyMs();

// AC-11 debug only: when set, the refresh BUSY wait never returns, so the watchdog must restart.
void setDebugHang(bool hang);

}  // namespace epd
