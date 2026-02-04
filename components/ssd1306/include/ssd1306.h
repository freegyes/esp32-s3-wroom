#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "driver/i2c_master.h"

#define SSD1306_WIDTH  128
#define SSD1306_HEIGHT 64
#define SSD1306_PAGES  (SSD1306_HEIGHT / 8)

typedef struct {
    i2c_master_dev_handle_t dev_handle;
    uint8_t buffer[SSD1306_WIDTH * SSD1306_PAGES];
} ssd1306_t;

esp_err_t ssd1306_init(ssd1306_t *dev, i2c_master_bus_handle_t bus, uint8_t addr);
void ssd1306_clear(ssd1306_t *dev);
void ssd1306_update(ssd1306_t *dev);
void ssd1306_draw_pixel(ssd1306_t *dev, int x, int y, bool on);
void ssd1306_draw_char(ssd1306_t *dev, int x, int y, char c);
void ssd1306_draw_string(ssd1306_t *dev, int x, int y, const char *str);
