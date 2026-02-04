idf_component_register(SRCS "main.c" "audio.c" "mp3dec.c"
                       INCLUDE_DIRS "."
                       REQUIRES ssd1306 esp_wifi esp_http_client nvs_flash esp_event driver)
