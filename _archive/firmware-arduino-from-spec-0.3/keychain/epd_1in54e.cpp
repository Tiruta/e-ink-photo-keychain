// epd_1in54e.cpp: see epd_1in54e.h for provenance. Each block names the demo function it ports.
#include "epd_1in54e.h"
#include <SPI.h>
#include "config.h"
#include "log.h"

namespace epd {

static SPIClass *s_spi = nullptr;
static uint32_t s_turnOnBusyMs = 0;
static bool s_debugHang = false;

void setDebugHang(bool hang) { s_debugHang = hang; }
uint32_t lastTurnOnBusyMs() { return s_turnOnBusyMs; }

// ---------------------------------------------------------------- DEV_Config.cpp: GPIO_Config, DEV_Module_Init
void begin() {
  pinMode(cfg::PIN_EPD_BUSY, INPUT);
  pinMode(cfg::PIN_EPD_RST, OUTPUT);
  pinMode(cfg::PIN_EPD_DC, OUTPUT);
  pinMode(cfg::PIN_EPD_PWR, OUTPUT);
  pinMode(cfg::PIN_EPD_CS, OUTPUT);

  digitalWrite(cfg::PIN_EPD_CS, HIGH);
  digitalWrite(cfg::PIN_EPD_DC, HIGH);
  digitalWrite(cfg::PIN_EPD_PWR, LOW);  // demo drives HIGH here; C9 keeps the module off until a refresh
  digitalWrite(cfg::PIN_EPD_RST, LOW);

  // Hardware SPI on the C6's general-purpose SPI (G6: mode 0, MSB first). MISO is not used.
  s_spi = &SPI;
  s_spi->begin(cfg::PIN_EPD_CLK, -1, cfg::PIN_EPD_DIN, -1);
  // One device on the bus and one task using it, so the settings are set once instead of per transaction.
  s_spi->setFrequency(cfg::SPI_HZ);
  s_spi->setDataMode(SPI_MODE0);
  s_spi->setBitOrder(MSBFIRST);
}

void powerOn() { digitalWrite(cfg::PIN_EPD_PWR, HIGH); }

// DEV_Config.cpp: DEV_Module_Exit
void powerOff() {
  digitalWrite(cfg::PIN_EPD_PWR, LOW);
  digitalWrite(cfg::PIN_EPD_RST, LOW);
}

// ---------------------------------------------------------------- DEV_SPI_WriteByte (hardware SPI)
static inline void spiByte(uint8_t b) { s_spi->transfer(b); }

// ---------------------------------------------------------------- EPD_1IN54E_SendCommand / SendData
// DC low for a command, high for data; CS low around each byte (G13).
static void sendCommand(uint8_t reg) {
  digitalWrite(cfg::PIN_EPD_DC, LOW);
  digitalWrite(cfg::PIN_EPD_CS, LOW);
  spiByte(reg);
  digitalWrite(cfg::PIN_EPD_CS, HIGH);
}

static void sendData(uint8_t data) {
  digitalWrite(cfg::PIN_EPD_DC, HIGH);
  digitalWrite(cfg::PIN_EPD_CS, LOW);
  spiByte(data);
  digitalWrite(cfg::PIN_EPD_CS, HIGH);
}

// ---------------------------------------------------------------- EPD_1IN54E_ReadBusyH
// Demo: LOW = busy, HIGH = idle (G14), polled every 10 ms, then 20 ms settle. Logged for AC-13.
static uint32_t readBusyH(const char *label, bool hangable = false) {
  int levelAtStart = digitalRead(cfg::PIN_EPD_BUSY);
  uint32_t t0 = millis();
  uint32_t polls = 0;
  if (hangable && s_debugHang) {
    logf("BUSY wait %-14s DEBUG_HANG_REFRESH set: this wait never returns (AC-11)", label);
    for (;;) delay(100);
  }
  while (!digitalRead(cfg::PIN_EPD_BUSY)) {  // LOW: busy, HIGH: idle
    delay(10);
    polls++;
  }
  uint32_t waited = millis() - t0;
  delay(20);
  logf("BUSY wait %-14s level at start=%s, waited %lu ms (%lu polls), level at end=%s", label,
       levelAtStart ? "HIGH" : "LOW", (unsigned long)waited, (unsigned long)polls,
       digitalRead(cfg::PIN_EPD_BUSY) ? "HIGH" : "LOW");
  return waited;
}

// ---------------------------------------------------------------- EPD_1IN54E_Reset
static void reset() {
  digitalWrite(cfg::PIN_EPD_RST, LOW);
  delay(20);
  digitalWrite(cfg::PIN_EPD_RST, HIGH);
  delay(20);
  readBusyH("reset");
  delay(10);
}

// ---------------------------------------------------------------- EPD_1IN54E_Init
void init() {
  reset();
  readBusyH("init");
  sendCommand(0xE9);
  sendData(0x01);
}

// ---------------------------------------------------------------- EPD_1IN54E_TurnOnDisplay
void turnOnDisplay() {
  uint32_t total = 0;
  sendCommand(0x04);  // power on
  total += readBusyH("0x04 power-on");
  delay(10);

  sendCommand(0x12);  // refresh
  sendData(0x00);
  delay(10);
  total += readBusyH("0x12 refresh", true);

  sendCommand(0x02);  // power off
  sendData(0x00);
  total += readBusyH("0x02 power-off");
  delay(20);
  s_turnOnBusyMs = total;
}

// ---------------------------------------------------------------- EPD_1IN54E_Display (frame write only)
// Demo loop: for j in rows, for i in 120 bytes: SendData(Image[i + j * Width]).
void writeFrame(const uint8_t *frame) {
  const uint16_t widthBytes = cfg::PANEL_W / 2;  // 120 (demo: Width = EPD_1IN54E_WIDTH / 2)
  sendCommand(0x10);
  for (uint16_t j = 0; j < cfg::PANEL_H; j++) {
    for (uint16_t i = 0; i < widthBytes; i++) {
      sendData(frame[i + (uint32_t)j * widthBytes]);
    }
  }
}

// ---------------------------------------------------------------- EPD_1IN54E_Clear (frame write only)
void writeFill(uint8_t code) {
  const uint16_t widthBytes = cfg::PANEL_W / 2;
  const uint8_t b = (uint8_t)((code << 4) | code);
  sendCommand(0x10);
  for (uint16_t j = 0; j < cfg::PANEL_H; j++) {
    for (uint16_t i = 0; i < widthBytes; i++) {
      sendData(b);
    }
  }
}

// ---------------------------------------------------------------- EPD_1IN54E_Sleep
void sleep() {
  sendCommand(0x07);
  sendData(0xA5);
}

}  // namespace epd
