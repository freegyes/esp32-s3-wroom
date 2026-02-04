#include <string.h>
#include <stdarg.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "ssd1306.h"

#define I2C_SDA_PIN          8
#define I2C_SCL_PIN          9
#define SSD1306_ADDR         0x3C

#define CHARS_PER_LINE       21
#define LINE_COUNT           8
#define LINE_HEIGHT_PX       8

static const char *TAG = "oled";
static ssd1306_t oled;
static char lines[LINE_COUNT][CHARS_PER_LINE + 1];
static int line_cursor = 0;

static void render(void) {
    ssd1306_clear(&oled);
    for (int i = 0; i < LINE_COUNT; i++) {
        ssd1306_draw_string(&oled, 0, i * LINE_HEIGHT_PX, lines[i]);
    }
    ssd1306_update(&oled);
}

static void println(const char *text) {
    if (line_cursor >= LINE_COUNT) {
        memmove(lines[0], lines[1], (LINE_COUNT - 1) * sizeof(lines[0]));
        line_cursor = LINE_COUNT - 1;
    }
    strncpy(lines[line_cursor], text, CHARS_PER_LINE);
    lines[line_cursor][CHARS_PER_LINE] = '\0';
    line_cursor++;
    render();
}

static void oled_printf(const char *fmt, ...) {
    char buf[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    char *token = strtok(buf, "\n");
    while (token) {
        println(token);
        token = strtok(NULL, "\n");
    }
}

void app_main(void) {
    memset(lines, 0, sizeof(lines));

    ESP_LOGI(TAG, "Initializing I2C");
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = I2C_SDA_PIN,
        .scl_io_num = I2C_SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus));

    ESP_LOGI(TAG, "Initializing SSD1306");
    ESP_ERROR_CHECK(ssd1306_init(&oled, bus, SSD1306_ADDR));

    oled_printf("ESP32-S3 OLED");
    oled_printf("128x64 SSD1306");
    oled_printf("");
    oled_printf("Scrolling demo:");

    int counter = 0;
    while (1) {
        oled_printf("Count: %d", counter++);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
