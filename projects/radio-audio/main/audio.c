#include "audio.h"
#include "minimp3.h"
#include "driver/i2s_std.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/ringbuf.h"
#include <string.h>

static const char *TAG = "audio";

#define I2S_BCLK_PIN        4
#define I2S_LRCLK_PIN       5
#define I2S_DOUT_PIN        6

#define MP3_BUF_SIZE        (32 * 1024)
#define PCM_BUF_SIZE        (64 * 1024)
#define DECODE_STACK_SIZE   32768
#define PREBUFFER_SIZE      (48 * 1024)
#define STABLE_FRAMES       10

static i2s_chan_handle_t s_tx_chan = NULL;
static mp3dec_t s_mp3_decoder;
static uint8_t *s_mp3_buf = NULL;
static int s_mp3_buf_len = 0;
static RingbufHandle_t s_mp3_ringbuf = NULL;
static RingbufHandle_t s_pcm_ringbuf = NULL;
static int s_volume = 100;
static volatile bool s_prebuffering = true;
static int s_valid_frames = 0;
static int s_detected_rate = 0;
static int s_rate_stable_count = 0;
static bool s_rate_configured = false;

static int16_t s_pcm[MINIMP3_MAX_SAMPLES_PER_FRAME * 2];
static int16_t s_out[MINIMP3_MAX_SAMPLES_PER_FRAME * 2];  // Stereo output (L+R)

static void reconfigure_i2s_rate(int sample_rate)
{
    ESP_LOGI(TAG, "Reconfiguring I2S for %d Hz", sample_rate);
    i2s_channel_disable(s_tx_chan);

    i2s_std_clk_config_t clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(sample_rate);
    esp_err_t ret = i2s_channel_reconfig_std_clock(s_tx_chan, &clk_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to reconfigure I2S clock: %s", esp_err_to_name(ret));
    }
}

static void decode_task(void *arg)
{
    mp3dec_frame_info_t info;
    uint8_t chunk[2048];
    
    while (1) {
        size_t item_size;
        uint8_t *data = xRingbufferReceiveUpTo(s_mp3_ringbuf, &item_size, pdMS_TO_TICKS(100), sizeof(chunk));
        
        if (!data || item_size == 0) continue;
        
        memcpy(s_mp3_buf + s_mp3_buf_len, data, item_size);
        s_mp3_buf_len += item_size;
        vRingbufferReturnItem(s_mp3_ringbuf, data);
        
        while (s_mp3_buf_len >= 1024) {
            int samples = mp3dec_decode_frame(&s_mp3_decoder, s_mp3_buf, s_mp3_buf_len, s_pcm, &info);
            
            if (info.frame_bytes == 0) break;
            
            memmove(s_mp3_buf, s_mp3_buf + info.frame_bytes, s_mp3_buf_len - info.frame_bytes);
            s_mp3_buf_len -= info.frame_bytes;
            
            if (samples <= 0) continue;

            s_valid_frames++;

            // Wait for stable sample rate detection before outputting audio
            if (!s_rate_configured) {
                if (info.hz > 0) {
                    if (info.hz == s_detected_rate) {
                        s_rate_stable_count++;
                    } else {
                        s_detected_rate = info.hz;
                        s_rate_stable_count = 1;
                    }

                    if (s_rate_stable_count >= STABLE_FRAMES) {
                        ESP_LOGI(TAG, "Stable rate detected: %d Hz, %d ch after %d frames",
                                 s_detected_rate, info.channels, s_valid_frames);
                        reconfigure_i2s_rate(s_detected_rate);
                        s_rate_configured = true;
                    }
                }
                continue;  // Skip output until rate is configured
            }
            
            for (int i = 0; i < samples; i++) {
                int32_t sample;
                if (info.channels == 2) {
                    sample = ((int32_t)s_pcm[i*2] + s_pcm[i*2+1]) >> 1;
                } else {
                    sample = s_pcm[i];
                }
                if (s_volume < 100) {
                    sample = (sample * s_volume) / 100;
                }
                // Duplicate mono sample to both L and R for stereo I2S
                s_out[i*2] = (int16_t)sample;
                s_out[i*2+1] = (int16_t)sample;
            }

            size_t bytes = samples * 2 * sizeof(int16_t);  // Stereo output
            for (int retry = 0; retry < 100; retry++) {
                if (xRingbufferSend(s_pcm_ringbuf, s_out, bytes, 0) == pdTRUE) break;
                vTaskDelay(pdMS_TO_TICKS(5));
            }
            
            if (s_prebuffering) {
                UBaseType_t free_size = xRingbufferGetCurFreeSize(s_pcm_ringbuf);
                size_t buffered = PCM_BUF_SIZE - free_size;
                if (buffered >= PREBUFFER_SIZE) {
                    ESP_LOGI(TAG, "Prebuffer full (%zu bytes), starting playback", buffered);

                    // Pre-fill I2S DMA buffers BEFORE enabling to avoid startup noise
                    // DMA buffer size = dma_desc_num * dma_frame_num * bytes_per_frame = 16 * 512 * 4 = 32KB
                    size_t total_preloaded = 0;
                    while (total_preloaded < 32768) {
                        size_t chunk_size;
                        int16_t *chunk = xRingbufferReceiveUpTo(s_pcm_ringbuf, &chunk_size, 0, 4096);
                        if (!chunk || chunk_size == 0) break;

                        size_t loaded;
                        esp_err_t ret = i2s_channel_preload_data(s_tx_chan, chunk, chunk_size, &loaded);
                        vRingbufferReturnItem(s_pcm_ringbuf, chunk);

                        if (ret != ESP_OK || loaded == 0) break;
                        total_preloaded += loaded;
                    }
                    ESP_LOGI(TAG, "Preloaded %zu bytes into I2S DMA", total_preloaded);

                    i2s_channel_enable(s_tx_chan);
                    s_prebuffering = false;
                }
            }
        }
    }
}

static void playback_task(void *arg)
{
    while (1) {
        if (s_prebuffering) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        
        size_t item_size;
        int16_t *pcm = xRingbufferReceiveUpTo(s_pcm_ringbuf, &item_size, pdMS_TO_TICKS(100), 4096);
        
        if (pcm && item_size > 0) {
            size_t written;
            i2s_channel_write(s_tx_chan, pcm, item_size, &written, pdMS_TO_TICKS(1000));
            vRingbufferReturnItem(s_pcm_ringbuf, pcm);
        }
    }
}

esp_err_t audio_init(void)
{
    ESP_LOGI(TAG, "Initializing I2S for MAX98357A");
    
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = 16;
    chan_cfg.dma_frame_num = 512;
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &s_tx_chan, NULL));
    
    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(44100),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = I2S_BCLK_PIN,
            .ws = I2S_LRCLK_PIN,
            .dout = I2S_DOUT_PIN,
            .din = I2S_GPIO_UNUSED,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(s_tx_chan, &std_cfg));
    // Don't enable I2S yet - wait until prebuffer is full to avoid garbled startup

    mp3dec_init(&s_mp3_decoder);
    
    s_mp3_buf = heap_caps_malloc(MP3_BUF_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_mp3_buf) s_mp3_buf = malloc(MP3_BUF_SIZE);
    if (!s_mp3_buf) {
        ESP_LOGE(TAG, "Failed to allocate MP3 buffer");
        return ESP_ERR_NO_MEM;
    }
    s_mp3_buf_len = 0;
    
    s_mp3_ringbuf = xRingbufferCreate(MP3_BUF_SIZE, RINGBUF_TYPE_BYTEBUF);
    if (!s_mp3_ringbuf) {
        ESP_LOGE(TAG, "Failed to create MP3 ring buffer (%d bytes)", MP3_BUF_SIZE);
        return ESP_ERR_NO_MEM;
    }
    s_pcm_ringbuf = xRingbufferCreate(PCM_BUF_SIZE, RINGBUF_TYPE_BYTEBUF);
    if (!s_pcm_ringbuf) {
        ESP_LOGE(TAG, "Failed to create PCM ring buffer (%d bytes)", PCM_BUF_SIZE);
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "Ring buffers created: MP3=%dKB PCM=%dKB", MP3_BUF_SIZE/1024, PCM_BUF_SIZE/1024);
    
    xTaskCreatePinnedToCore(decode_task, "mp3_decode", DECODE_STACK_SIZE, NULL, 5, NULL, 1);
    xTaskCreatePinnedToCore(playback_task, "i2s_play", 4096, NULL, 6, NULL, 0);
    
    ESP_LOGI(TAG, "Audio initialized - BCLK:%d LRCLK:%d DOUT:%d", I2S_BCLK_PIN, I2S_LRCLK_PIN, I2S_DOUT_PIN);
    return ESP_OK;
}

esp_err_t audio_feed_mp3(const uint8_t *data, size_t len)
{
    if (!s_mp3_ringbuf) return ESP_ERR_INVALID_STATE;
    
    size_t offset = 0;
    for (int retry = 0; offset < len && retry < 50; ) {
        size_t chunk = (len - offset > 512) ? 512 : len - offset;
        if (xRingbufferSend(s_mp3_ringbuf, data + offset, chunk, pdMS_TO_TICKS(10)) == pdTRUE) {
            offset += chunk;
        } else {
            retry++;
        }
    }
    return ESP_OK;
}

void audio_set_volume(int volume_percent)
{
    if (volume_percent < 0) volume_percent = 0;
    if (volume_percent > 100) volume_percent = 100;
    s_volume = volume_percent;
    ESP_LOGI(TAG, "Volume set to %d%%", s_volume);
}

void audio_reset(void)
{
    s_prebuffering = true;
    s_valid_frames = 0;
    s_mp3_buf_len = 0;
    s_detected_rate = 0;
    s_rate_stable_count = 0;
    s_rate_configured = false;

    i2s_channel_disable(s_tx_chan);
    
    size_t item_size;
    void *item;
    while ((item = xRingbufferReceive(s_mp3_ringbuf, &item_size, 0)) != NULL) {
        vRingbufferReturnItem(s_mp3_ringbuf, item);
    }
    while ((item = xRingbufferReceive(s_pcm_ringbuf, &item_size, 0)) != NULL) {
        vRingbufferReturnItem(s_pcm_ringbuf, item);
    }
    
    mp3dec_init(&s_mp3_decoder);
    // Don't re-enable I2S here - decode_task will enable it when prebuffer is full

    ESP_LOGI(TAG, "Audio reset");
}
