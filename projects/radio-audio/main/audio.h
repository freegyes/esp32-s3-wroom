#pragma once

#include "esp_err.h"
#include <stdint.h>
#include <stddef.h>

esp_err_t audio_init(void);
esp_err_t audio_feed_mp3(const uint8_t *data, size_t len);
void audio_set_volume(int volume_percent);
void audio_reset(void);
