/*
 * Hardware layer for the panel, ported from Waveshare's ESP32 demo DEV_Config.h / DEV_Config.cpp
 * (waveshare-1in54e/repo/example/ESP32/, commit c47e06c, Apache-2.0 / MIT-style notice).
 * Changes from the demo: ESP-IDF GPIO and hardware SPI (G6, C24) instead of Arduino bit-banging;
 * PWR stays low at init and is switched per refresh (C9).
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>

void DEV_Module_Init(void);             /* GPIO + SPI bus; module left unpowered */
void DEV_Power_On(void);                /* PWR high (demo GPIO_Config) */
void DEV_Module_Exit(void);             /* PWR low, RST low (demo DEV_Module_Exit) */
void DEV_Digital_Write(int pin, int value);
int  DEV_Digital_Read(int pin);
void DEV_SPI_WriteByte(uint8_t data);
void DEV_Delay_ms(uint32_t ms);         /* at least ms milliseconds, never less */
