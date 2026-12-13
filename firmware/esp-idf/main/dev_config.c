/*
 * Hardware layer for the panel, ported from Waveshare's ESP32 demo DEV_Config.cpp
 * (commit c47e06c). See dev_config.h for what changed.
 */
#include "dev_config.h"
#include "config.h"

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "dev";
static spi_device_handle_t s_spi;

void DEV_Module_Init(void)
{
    /* demo GPIO_Config(): BUSY input, RST/DC/PWR/CS output, CS high, DC high */
    gpio_config_t in = {
        .pin_bit_mask = 1ULL << EPD_BUSY_PIN,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&in));

    gpio_config_t out = {
        .pin_bit_mask = (1ULL << EPD_RST_PIN) | (1ULL << EPD_DC_PIN) | (1ULL << EPD_PWR_PIN) | (1ULL << EPD_CS_PIN),
        .mode = GPIO_MODE_INPUT_OUTPUT,     /* output, with read-back for the logs */
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&out));
    gpio_set_level(EPD_CS_PIN, 1);
    gpio_set_level(EPD_DC_PIN, 1);
    /* C9: the module is unpowered between refreshes, so PWR starts low (the demo starts it high
     * because it refreshes straight away). RST low matches the demo's power-off state. */
    gpio_set_level(EPD_PWR_PIN, 0);
    gpio_set_level(EPD_RST_PIN, 0);

    /* G6: 4-wire SPI, mode 0, MSB first. The demo bit-bangs; G17/C24 hardware SPI at 10 MHz.
     * CS is driven by hand below, per byte, exactly like the demo. */
    spi_bus_config_t bus = {
        .mosi_io_num = EPD_MOSI_PIN,
        .miso_io_num = -1,
        .sclk_io_num = EPD_SCK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(EPD_SPI_HOST, &bus, SPI_DMA_DISABLED));
    spi_device_interface_config_t dev = {
        .mode = EPD_SPI_MODE,
        .clock_speed_hz = EPD_SPI_CLOCK_HZ,
        .spics_io_num = -1,
        .queue_size = 1,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(EPD_SPI_HOST, &dev, &s_spi));
    int khz = 0;
    spi_device_get_actual_freq(s_spi, &khz);
    ESP_LOGI(TAG, "SPI%d: MOSI GPIO%d, SCLK GPIO%d, mode %d, requested %d Hz, actual %d kHz",
             EPD_SPI_HOST + 1, EPD_MOSI_PIN, EPD_SCK_PIN, EPD_SPI_MODE, EPD_SPI_CLOCK_HZ, khz);
}

void DEV_Power_On(void)
{
    gpio_set_level(EPD_PWR_PIN, 1);
    /* One bus user only: hold the bus for the whole refresh, so per-byte writes skip the lock. */
    ESP_ERROR_CHECK(spi_device_acquire_bus(s_spi, portMAX_DELAY));
}

void DEV_Module_Exit(void)
{
    spi_device_release_bus(s_spi);
    gpio_set_level(EPD_PWR_PIN, 0);
    gpio_set_level(EPD_RST_PIN, 0);
}

void DEV_Digital_Write(int pin, int value)
{
    gpio_set_level(pin, value ? 1 : 0);
}

int DEV_Digital_Read(int pin)
{
    return gpio_get_level(pin);
}

void DEV_SPI_WriteByte(uint8_t data)
{
    spi_transaction_t t = {
        .flags = SPI_TRANS_USE_TXDATA,
        .length = 8,
        .tx_data = { data },
    };
    ESP_ERROR_CHECK(spi_device_polling_transmit(s_spi, &t));
}

void DEV_Delay_ms(uint32_t ms)
{
    /* +1 tick: vTaskDelay(n) can return up to one tick early; the demo's delay() never does. */
    vTaskDelay(pdMS_TO_TICKS(ms) + 1);
}
