/*
 * Waveshare 1.54" e-Paper (E) driver, ported line for line from the demo EPD_1in54e.cpp
 * (commit c47e06c). G13 command sequence; G14 BUSY polarity (LOW = busy). See epd_1in54e.h.
 */
#include "epd_1in54e.h"
#include "dev_config.h"
#include "config.h"

#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "epd";

static void EPD_1IN54E_SendCommand(uint8_t reg)
{
    DEV_Digital_Write(EPD_DC_PIN, 0);
    DEV_Digital_Write(EPD_CS_PIN, 0);
    DEV_SPI_WriteByte(reg);
    DEV_Digital_Write(EPD_CS_PIN, 1);
}

static void EPD_1IN54E_SendData(uint8_t data)
{
    DEV_Digital_Write(EPD_DC_PIN, 1);
    DEV_Digital_Write(EPD_CS_PIN, 0);
    DEV_SPI_WriteByte(data);
    DEV_Digital_Write(EPD_CS_PIN, 1);
}

/* demo EPD_1IN54E_ReadBusyH(): poll every 10 ms while BUSY is LOW (busy), then 20 ms settle.
 * Returns the time BUSY stayed low, ms (settle not included). */
static uint32_t EPD_1IN54E_ReadBusyH(const char *step)
{
    int64_t t0 = esp_timer_get_time();
    int level0 = DEV_Digital_Read(EPD_BUSY_PIN);
    uint32_t polls = 0;
    while (!DEV_Digital_Read(EPD_BUSY_PIN)) {      /* LOW: busy, HIGH: idle */
        DEV_Delay_ms(10);
        polls++;
    }
    uint32_t busy_ms = (uint32_t)((esp_timer_get_time() - t0) / 1000);
    DEV_Delay_ms(20);
    ESP_LOGI(TAG, "BUSY wait %-13s level at start %d (%s), high after %lu ms (%lu polls), level now %d, +20 ms settle",
             step, level0, level0 ? "idle" : "busy", (unsigned long)busy_ms, (unsigned long)polls,
             DEV_Digital_Read(EPD_BUSY_PIN));
    return busy_ms;
}

static void EPD_1IN54E_Reset(void)
{
    DEV_Digital_Write(EPD_RST_PIN, 0);
    DEV_Delay_ms(20);
    DEV_Digital_Write(EPD_RST_PIN, 1);
    DEV_Delay_ms(20);
    EPD_1IN54E_ReadBusyH("reset");
    DEV_Delay_ms(10);
}

uint32_t EPD_1IN54E_TurnOnDisplay(void)
{
    uint32_t total = 0;

    EPD_1IN54E_SendCommand(0x04);
    total += EPD_1IN54E_ReadBusyH("turnon 0x04");
    DEV_Delay_ms(10);

    EPD_1IN54E_SendCommand(0x12);
    EPD_1IN54E_SendData(0x00);
    DEV_Delay_ms(10);
    total += EPD_1IN54E_ReadBusyH("turnon 0x12");

    EPD_1IN54E_SendCommand(0x02);
    EPD_1IN54E_SendData(0x00);
    total += EPD_1IN54E_ReadBusyH("turnon 0x02");
    DEV_Delay_ms(20);

    return total;
}

void EPD_1IN54E_Init(void)
{
    EPD_1IN54E_Reset();
    EPD_1IN54E_ReadBusyH("init");

    EPD_1IN54E_SendCommand(0xE9);
    EPD_1IN54E_SendData(0x01);
}

void EPD_1IN54E_WriteFill(uint8_t color)
{
    const uint8_t b = (uint8_t)((color << 4) | color);
    EPD_1IN54E_SendCommand(0x10);
    for (uint32_t i = 0; i < FRAME_BYTES; i++) {
        EPD_1IN54E_SendData(b);
    }
}

void EPD_1IN54E_WriteFrame(const uint8_t *image)
{
    /* demo: for j < Height, for i < Width/2: SendData(Image[i + j * Width/2]), i.e. bytes 0..G1-1 in order */
    EPD_1IN54E_SendCommand(0x10);
    for (uint32_t i = 0; i < FRAME_BYTES; i++) {
        EPD_1IN54E_SendData(image[i]);
    }
}

void EPD_1IN54E_Sleep(void)
{
    EPD_1IN54E_SendCommand(0x07);
    EPD_1IN54E_SendData(0xA5);
}
