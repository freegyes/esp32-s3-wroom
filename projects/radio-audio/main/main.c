/*
 * Radio Audio - WiFi Internet Radio with OLED Display and I2S Audio Output
 * 
 * Connects to WiFi, streams MP3 from any internet radio station,
 * displays ICY metadata on OLED, and plays audio via MAX98357A I2S amplifier.
 */

#include <string.h>
#include <stdarg.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "driver/i2c_master.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_http_client.h"
#include "nvs_flash.h"
#include "ssd1306.h"
#include "audio.h"

static const char *TAG = "radio-audio";

#define I2C_SDA_PIN          8
#define I2C_SCL_PIN          9
#define SSD1306_ADDR         0x3C

#define CHARS_PER_LINE       21
#define LINE_COUNT           8
#define LINE_HEIGHT_PX       8

static ssd1306_t oled;
static char lines[LINE_COUNT][CHARS_PER_LINE + 1];
static int line_cursor = 0;

static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

static bool s_wifi_connected = false;
static char s_station_name[128] = "";
static char s_current_title[256] = "";

static void render(void) {
    ssd1306_clear(&oled);
    for (int i = 0; i < LINE_COUNT; i++) {
        ssd1306_draw_string(&oled, 0, i * LINE_HEIGHT_PX, lines[i]);
    }
    ssd1306_update(&oled);
}

static void clear_display(void) {
    memset(lines, 0, sizeof(lines));
    line_cursor = 0;
    render();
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

static void display_nowplaying(void) {
    clear_display();
    
    if (s_wifi_connected) {
        ssd1306_draw_char(&oled, 122, 0, '*');
    }
    
    int y = 0;
    
    if (s_station_name[0]) {
        for (int i = 0; i < (int)strlen(s_station_name) && y < 16; i += CHARS_PER_LINE) {
            char line[CHARS_PER_LINE + 1];
            strncpy(line, s_station_name + i, CHARS_PER_LINE);
            line[CHARS_PER_LINE] = '\0';
            ssd1306_draw_string(&oled, 0, y, line);
            y += LINE_HEIGHT_PX;
        }
        y = 24;
    }
    
    if (s_current_title[0]) {
        for (int i = 0; i < (int)strlen(s_current_title) && y < 64; i += CHARS_PER_LINE) {
            char line[CHARS_PER_LINE + 1];
            strncpy(line, s_current_title + i, CHARS_PER_LINE);
            line[CHARS_PER_LINE] = '\0';
            ssd1306_draw_string(&oled, 0, y, line);
            y += LINE_HEIGHT_PX;
        }
    } else if (!s_station_name[0]) {
        ssd1306_draw_string(&oled, 0, 24, "Waiting for stream...");
    }
    
    ssd1306_update(&oled);
}

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    static int s_retry_num = 0;
    
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        s_wifi_connected = false;
        if (s_retry_num < 10) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "Retrying WiFi (%d/10)...", s_retry_num);
            oled_printf("Retry %d/10...", s_retry_num);
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Connected! IP: " IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        s_wifi_connected = true;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

static esp_err_t wifi_init(void)
{
    s_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                                        &wifi_event_handler, NULL, NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = CONFIG_WIFI_SSID,
            .password = CONFIG_WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    oled_printf("Connecting to");
    oled_printf("%s...", CONFIG_WIFI_SSID);

    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
                                           WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
                                           pdFALSE, pdFALSE, portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        oled_printf("Connected!");
        vTaskDelay(pdMS_TO_TICKS(500));
        return ESP_OK;
    } else {
        oled_printf("WiFi FAILED!");
        return ESP_FAIL;
    }
}

static void parse_stream_title(const char *data, int len) {
    char buf[512];
    int copy_len = len < 511 ? len : 511;
    memcpy(buf, data, copy_len);
    buf[copy_len] = '\0';
    
    char *title_start = strstr(buf, "StreamTitle='");
    if (title_start) {
        title_start += 13;
        char *title_end = strstr(title_start, "';");
        if (title_end) {
            *title_end = '\0';
            
            if (strcmp(s_current_title, title_start) != 0) {
                strncpy(s_current_title, title_start, sizeof(s_current_title) - 1);
                s_current_title[sizeof(s_current_title) - 1] = '\0';
                ESP_LOGI(TAG, "Now playing: %s", s_current_title);
                display_nowplaying();
            }
        }
    }
}

static int s_icy_metaint = 0;
static int s_bytes_until_metadata = 0;
static bool s_in_metadata = false;
static int s_metadata_len = 0;
static char s_metadata_buf[4096];
static int s_metadata_pos = 0;

static esp_err_t stream_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
        case HTTP_EVENT_ON_CONNECTED:
            ESP_LOGI(TAG, "Stream connected");
            audio_reset();
            break;
            
        case HTTP_EVENT_ON_HEADER:
            if (strcasecmp(evt->header_key, "icy-metaint") == 0) {
                s_icy_metaint = atoi(evt->header_value);
                s_bytes_until_metadata = s_icy_metaint;
                ESP_LOGI(TAG, "ICY metadata interval: %d bytes", s_icy_metaint);
            } else if (strcasecmp(evt->header_key, "icy-name") == 0) {
                strncpy(s_station_name, evt->header_value, sizeof(s_station_name) - 1);
                ESP_LOGI(TAG, "Station: %s", s_station_name);
                display_nowplaying();
            } else if (strcasecmp(evt->header_key, "icy-description") == 0) {
                ESP_LOGI(TAG, "Description: %s", evt->header_value);
            } else if (strcasecmp(evt->header_key, "icy-genre") == 0) {
                ESP_LOGI(TAG, "Genre: %s", evt->header_value);
            }
            break;
            
        case HTTP_EVENT_ON_DATA:
            if (evt->data_len > 0) {
                uint8_t *data = (uint8_t *)evt->data;
                int pos = 0;
                
                if (s_icy_metaint > 0) {
                    while (pos < evt->data_len) {
                        if (s_in_metadata) {
                            if (s_metadata_len == 0) {
                                s_metadata_len = data[pos] * 16;
                                pos++;
                                if (s_metadata_len == 0) {
                                    s_in_metadata = false;
                                    s_bytes_until_metadata = s_icy_metaint;
                                }
                            } else {
                                int to_copy = evt->data_len - pos;
                                if (to_copy > s_metadata_len) {
                                    to_copy = s_metadata_len;
                                }
                                if (s_metadata_pos + to_copy < (int)sizeof(s_metadata_buf) - 1) {
                                    memcpy(s_metadata_buf + s_metadata_pos, data + pos, to_copy);
                                    s_metadata_pos += to_copy;
                                }
                                s_metadata_len -= to_copy;
                                pos += to_copy;
                                
                                if (s_metadata_len == 0) {
                                    s_metadata_buf[s_metadata_pos] = '\0';
                                    if (s_metadata_pos > 0) {
                                        parse_stream_title(s_metadata_buf, s_metadata_pos);
                                    }
                                    s_metadata_pos = 0;
                                    s_in_metadata = false;
                                    s_bytes_until_metadata = s_icy_metaint;
                                }
                            }
                        } else {
                            int audio_bytes = evt->data_len - pos;
                            if (audio_bytes > s_bytes_until_metadata) {
                                audio_bytes = s_bytes_until_metadata;
                            }
                            
                            audio_feed_mp3(data + pos, audio_bytes);
                            
                            s_bytes_until_metadata -= audio_bytes;
                            pos += audio_bytes;
                            
                            if (s_bytes_until_metadata == 0) {
                                s_in_metadata = true;
                                s_metadata_len = 0;
                            }
                        }
                    }
                } else {
                    audio_feed_mp3(data, evt->data_len);
                }
            }
            break;
            
        default:
            break;
    }
    return ESP_OK;
}

static void radio_stream_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Starting stream: %s", CONFIG_RADIO_STREAM_URL);
    clear_display();
    oled_printf("Connecting to");
    oled_printf("radio stream...");

    esp_http_client_config_t config = {
        .url = CONFIG_RADIO_STREAM_URL,
        .event_handler = stream_event_handler,
        .timeout_ms = 30000,
        .buffer_size = 4096,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_http_client_set_header(client, "Icy-MetaData", "1");
    esp_http_client_set_header(client, "User-Agent", "ESP32-Radio/1.0");

    while (1) {
        s_icy_metaint = 0;
        s_bytes_until_metadata = 0;
        s_in_metadata = false;
        s_metadata_len = 0;
        s_metadata_pos = 0;
        s_station_name[0] = '\0';
        s_current_title[0] = '\0';
        
        esp_err_t err = esp_http_client_perform(client);
        
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "Stream ended, reconnecting...");
        } else {
            ESP_LOGE(TAG, "Stream error: %s", esp_err_to_name(err));
            clear_display();
            oled_printf("Stream error");
            oled_printf("Retrying...");
        }
        vTaskDelay(pdMS_TO_TICKS(5000));
    }

    esp_http_client_cleanup(client);
    vTaskDelete(NULL);
}

static esp_err_t oled_init(void)
{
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
    
    return ESP_OK;
}

void app_main(void)
{
    memset(lines, 0, sizeof(lines));
    
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(oled_init());
    
    oled_printf("Radio Audio");
    oled_printf("Starting...");
    vTaskDelay(pdMS_TO_TICKS(500));

    ESP_ERROR_CHECK(audio_init());
    oled_printf("Audio ready");

    if (wifi_init() != ESP_OK) {
        oled_printf("WiFi failed!");
        oled_printf("Check config");
        return;
    }

    xTaskCreate(radio_stream_task, "radio_stream", 8192, NULL, 5, NULL);

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
