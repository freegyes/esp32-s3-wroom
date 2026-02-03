/*
 * Internet Radio with USB Audio Output
 * 
 * Streams AAC audio from an internet radio station and outputs
 * to a USB Audio Class device (mixer/speaker) via USB Host.
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "freertos/ringbuf.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_http_client.h"
#include "nvs_flash.h"
#include "usb_stream.h"

static const char *TAG = "radio";

static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

static RingbufHandle_t s_audio_ringbuf = NULL;
static bool s_usb_audio_ready = false;

#define AUDIO_RINGBUF_SIZE (32 * 1024)

/* WiFi event handler */
static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    static int s_retry_num = 0;
    
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < 10) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "Retrying WiFi connection (%d/10)...", s_retry_num);
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Connected! IP: " IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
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

    ESP_LOGI(TAG, "Connecting to WiFi '%s'...", CONFIG_WIFI_SSID);

    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
                                           WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
                                           pdFALSE, pdFALSE, portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "Failed to connect to WiFi");
        return ESP_FAIL;
    }
}

/* USB stream state callback */
static void usb_stream_state_callback(usb_stream_state_t state, void *user_ptr)
{
    switch (state) {
        case STREAM_CONNECTED:
            ESP_LOGI(TAG, "USB Audio device connected");
            s_usb_audio_ready = true;
            break;
        case STREAM_DISCONNECTED:
            ESP_LOGW(TAG, "USB Audio device disconnected");
            s_usb_audio_ready = false;
            break;
        default:
            break;
    }
}

static esp_err_t usb_audio_init(void)
{
    ESP_LOGI(TAG, "Initializing USB Audio Host...");

    /* Configure UAC (USB Audio Class) */
    uac_config_t uac_config = {
        .spk_ch_num = UAC_CH_ANY,              /* Accept any channel config */
        .spk_bit_resolution = UAC_BITS_ANY,     /* Accept any bit resolution */
        .spk_samples_frequence = UAC_FREQUENCY_ANY, /* Accept any sample rate */
        .spk_buf_size = 16 * 1024,              /* Speaker buffer size */
        .mic_ch_num = 0,                        /* No microphone */
        .mic_bit_resolution = 0,
        .mic_samples_frequence = 0,
        .mic_buf_size = 0,
        .mic_cb = NULL,
        .mic_cb_arg = NULL,
        .flags = FLAG_UAC_SPK_SUSPEND_AFTER_START,
    };

    esp_err_t ret = uac_streaming_config(&uac_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "UAC streaming config failed: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Register state callback */
    ret = usb_streaming_state_register(usb_stream_state_callback, NULL);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register state callback: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Start USB streaming */
    ret = usb_streaming_start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "USB streaming start failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "USB Audio Host initialized - connect USB audio device now");
    return ESP_OK;
}

/* HTTP stream handler - receives raw AAC data */
static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            if (evt->data_len > 0) {
                /* For now, just log that we're receiving data */
                /* TODO: Decode AAC to PCM and send to USB audio via uac_spk_streaming_write() */
                static int total_bytes = 0;
                total_bytes += evt->data_len;
                if (total_bytes % (64 * 1024) < evt->data_len) {
                    ESP_LOGI(TAG, "Stream received: %d KB", total_bytes / 1024);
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
    ESP_LOGI(TAG, "Starting radio stream from: %s", CONFIG_RADIO_STREAM_URL);

    esp_http_client_config_t config = {
        .url = CONFIG_RADIO_STREAM_URL,
        .event_handler = http_event_handler,
        .timeout_ms = 30000,
        .buffer_size = 4096,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);

    esp_err_t err;
    while (1) {
        ESP_LOGI(TAG, "Connecting to radio stream...");
        err = esp_http_client_perform(client);
        
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "Stream ended, reconnecting...");
        } else {
            ESP_LOGE(TAG, "Stream error: %s, retrying in 5s...", esp_err_to_name(err));
            vTaskDelay(pdMS_TO_TICKS(5000));
        }
    }

    esp_http_client_cleanup(client);
    vTaskDelete(NULL);
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== Internet Radio ===");
    ESP_LOGI(TAG, "Stream: %s", CONFIG_RADIO_STREAM_URL);

    /* Initialize NVS */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* Initialize USB Audio Host */
    ESP_ERROR_CHECK(usb_audio_init());

    /* Connect to WiFi */
    if (wifi_init() != ESP_OK) {
        ESP_LOGE(TAG, "WiFi failed, halting.");
        return;
    }

    /* Create audio ring buffer */
    s_audio_ringbuf = xRingbufferCreate(AUDIO_RINGBUF_SIZE, RINGBUF_TYPE_BYTEBUF);
    if (s_audio_ringbuf == NULL) {
        ESP_LOGE(TAG, "Failed to create audio ring buffer");
        return;
    }

    /* Start radio streaming task */
    xTaskCreate(radio_stream_task, "radio_stream", 8192, NULL, 5, NULL);

    ESP_LOGI(TAG, "Radio started. Connect USB audio device to hear audio.");
    ESP_LOGW(TAG, "NOTE: AAC decoding not yet implemented - receiving stream data only.");

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10000));
        ESP_LOGI(TAG, "Status: WiFi=OK, USB=%s", s_usb_audio_ready ? "CONNECTED" : "waiting");
    }
}
