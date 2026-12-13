// epd_1in54e.h: driver for the Waveshare 1.54" e-Paper (E), Spectra 6, 240 x 240.
//
// Ported from Waveshare's ESP32 demo for this exact panel (spec C7, C17):
//   waveshare-1in54e/repo/example/ESP32/EPD_1in54e.cpp, EPD_1in54e.h, DEV_Config.cpp, DEV_Config.h
//   (waveshareteam/1.54inch_e-Paper_E at commit c47e06c; Apache-2.0, with the MIT-style notice of
//   the original files: "The above copyright notice and this permission notice shall be included
//   in all copies or substantial portions of the Software.")
// Changes from the demo, none of them to the panel commands, data or delays (G13, AC-14):
//   - hardware SPI per G6 / C24 instead of the demo's bit-banged DEV_SPI_WriteByte
//   - each BUSY wait is logged with its duration and the BUSY level seen at its start (C10, AC-13)
//   - power on / off split out of DEV_Module_Init / DEV_Module_Exit, so it runs per refresh (C9)
#pragma once
#include <SPI.h>

// Colour index codes, G11 (EPD_1in54e.h)
constexpr uint8_t EPD_BLACK  = 0x0;
constexpr uint8_t EPD_WHITE  = 0x1;
constexpr uint8_t EPD_YELLOW = 0x2;
constexpr uint8_t EPD_RED    = 0x3;
constexpr uint8_t EPD_BLUE   = 0x5;
constexpr uint8_t EPD_GREEN  = 0x6;
constexpr int EPD_WIDTH  = 240;
constexpr int EPD_HEIGHT = 240;
constexpr int EPD_ROW_BYTES = EPD_WIDTH / 2;  // 120: two pixels per byte, even x in the high nibble (G12)
static_assert(EPD_ROW_BYTES * EPD_HEIGHT == (int)FRAME_BYTES, "G1 frame size");

// ---- DEV_Config: GPIO and SPI ---------------------------------------------------------------------

// Boot: pins set up with the module unpowered (C9). Logic lines are held low while it is off, so
// nothing back-powers the module through its level shifter.
static void epd_gpio_setup() {
  pinMode(PIN_EPD_BUSY, INPUT);
  pinMode(PIN_EPD_RST, OUTPUT);
  pinMode(PIN_EPD_DC, OUTPUT);
  pinMode(PIN_EPD_PWR, OUTPUT);
  pinMode(PIN_EPD_CS, OUTPUT);
  pinMode(PIN_EPD_CLK, OUTPUT);
  pinMode(PIN_EPD_DIN, OUTPUT);
  digitalWrite(PIN_EPD_PWR, LOW);
  digitalWrite(PIN_EPD_RST, LOW);
  digitalWrite(PIN_EPD_CS, LOW);
  digitalWrite(PIN_EPD_DC, LOW);
  digitalWrite(PIN_EPD_CLK, LOW);
  digitalWrite(PIN_EPD_DIN, LOW);
}

// C9 step 1. Demo GPIO_Config: CS high, DC high, SCK low, PWR high.
static void epd_power_on() {
  digitalWrite(PIN_EPD_PWR, HIGH);
  digitalWrite(PIN_EPD_CS, HIGH);
  digitalWrite(PIN_EPD_DC, HIGH);
  SPI.begin(PIN_EPD_CLK, -1, PIN_EPD_DIN, -1);  // no MISO, no hardware CS (the board's default SS is our RST)
  SPI.beginTransaction(SPISettings(EPD_SPI_HZ, MSBFIRST, SPI_MODE0));  // G6: mode 0, MSB first
  klog("epd", "PWR high (module on), SPI %lu Hz", (unsigned long)EPD_SPI_HZ);
}

// C9 step 6. Demo DEV_Module_Exit: PWR low, RST low ("Module enters 0 power consumption").
static void epd_power_off() {
  SPI.endTransaction();
  SPI.end();
  pinMode(PIN_EPD_CLK, OUTPUT);
  pinMode(PIN_EPD_DIN, OUTPUT);
  digitalWrite(PIN_EPD_CLK, LOW);
  digitalWrite(PIN_EPD_DIN, LOW);
  digitalWrite(PIN_EPD_CS, LOW);
  digitalWrite(PIN_EPD_DC, LOW);
  digitalWrite(PIN_EPD_PWR, LOW);
  digitalWrite(PIN_EPD_RST, LOW);
  klog("epd", "PWR low (module off)");
}

// ---- EPD_1in54e.cpp --------------------------------------------------------------------------------

static void epd_send_command(uint8_t reg) {
  digitalWrite(PIN_EPD_DC, LOW);
  digitalWrite(PIN_EPD_CS, LOW);
  SPI.transfer(reg);
  digitalWrite(PIN_EPD_CS, HIGH);
}

static void epd_send_data(uint8_t data) {
  digitalWrite(PIN_EPD_DC, HIGH);
  digitalWrite(PIN_EPD_CS, LOW);
  SPI.transfer(data);
  digitalWrite(PIN_EPD_CS, HIGH);
}

// Demo EPD_1IN54E_ReadBusyH: LOW = busy, HIGH = idle (G14), polled every 10 ms, then 20 ms settle.
// Returns the time BUSY stayed low, in ms.
static uint32_t epd_wait_busy(const char *step) {
  int level_at_start = digitalRead(PIN_EPD_BUSY);
  uint32_t t0 = millis();
  uint32_t next_note_ms = 10000;
  while (DEBUG_REFRESH_NEVER_FINISHES || !digitalRead(PIN_EPD_BUSY)) {  // LOW: busy, HIGH: idle
    delay(10);
    if (millis() - t0 >= next_note_ms) {
      klog("epd", "  BUSY wait %s: still waiting after %lu ms%s", step, (unsigned long)(millis() - t0),
           DEBUG_REFRESH_NEVER_FINISHES ? " (debug build: never finishes)" : "");
      next_note_ms += 10000;
    }
  }
  uint32_t busy_ms = millis() - t0;
  delay(20);
  klog("epd", "  BUSY wait %-15s level at start %s, HIGH after %5lu ms", step, level_at_start ? "HIGH" : "LOW",
       (unsigned long)busy_ms);
  return busy_ms;
}

static void epd_reset() {
  digitalWrite(PIN_EPD_RST, LOW);
  delay(20);
  digitalWrite(PIN_EPD_RST, HIGH);
  delay(20);
  epd_wait_busy("reset");
  delay(10);
}

// C9 step 2 (G13 Init)
static void epd_init() {
  klog("epd", "Init: reset, 0xE9 0x01");
  epd_reset();
  epd_wait_busy("init");

  epd_send_command(0xE9);
  epd_send_data(0x01);
}

// C9 step 4 (G13 TurnOn). Returns the total time BUSY was low (AC-5: within +-30 % of G2).
static uint32_t epd_turn_on() {
  klog("epd", "TurnOn: 0x04, 0x12 0x00, 0x02 0x00");
  uint32_t t0 = millis();
  uint32_t busy_total = 0;
  epd_send_command(0x04);
  busy_total += epd_wait_busy("0x04 power on");
  delay(10);

  epd_send_command(0x12);
  epd_send_data(0x00);
  delay(10);
  busy_total += epd_wait_busy("0x12 refresh");

  epd_send_command(0x02);
  epd_send_data(0x00);
  busy_total += epd_wait_busy("0x02 power off");
  delay(20);

  uint32_t lo = REFRESH_S * 700, hi = REFRESH_S * 1300;  // G2 +-30 % in ms
  klog("epd", "TurnOn BUSY total %lu ms (wall %lu ms); G2 = %lu ms, AC-5 window %lu..%lu ms: %s",
       (unsigned long)busy_total, (unsigned long)(millis() - t0), (unsigned long)(REFRESH_S * 1000),
       (unsigned long)lo, (unsigned long)hi, (busy_total >= lo && busy_total <= hi) ? "inside" : "OUTSIDE");
  return busy_total;
}

// C9 step 3 (G13 frame write), demo EPD_1IN54E_Display without its TurnOn. One data byte per CS
// pulse, rows top to bottom, as the demo's Image[i + j * Width] loop.
static void epd_write_frame(const uint8_t *image) {
  uint32_t t0 = millis();
  epd_send_command(0x10);
  for (int j = 0; j < EPD_HEIGHT; j++) {
    for (int i = 0; i < EPD_ROW_BYTES; i++) {
      epd_send_data(image[i + j * EPD_ROW_BYTES]);
    }
  }
  klog("epd", "frame write: 0x10 + %lu bytes in %lu ms", (unsigned long)FRAME_BYTES, (unsigned long)(millis() - t0));
}

// Demo EPD_1IN54E_Clear without its TurnOn: every pixel one colour (C23 uses WHITE).
static void epd_write_solid(uint8_t color) {
  uint32_t t0 = millis();
  epd_send_command(0x10);
  for (int j = 0; j < EPD_HEIGHT; j++) {
    for (int i = 0; i < EPD_ROW_BYTES; i++) {
      epd_send_data((color << 4) | color);
    }
  }
  klog("epd", "frame write: 0x10 + %lu bytes of colour 0x%X in %lu ms", (unsigned long)FRAME_BYTES, color,
       (unsigned long)(millis() - t0));
}

// C9 step 5 (G13 Sleep). Init is needed before the next refresh.
static void epd_sleep() {
  epd_send_command(0x07);
  epd_send_data(0xA5);
  klog("epd", "Sleep issued: 0x07 0xA5");
}
