# ESP32-S3-WROOM Development

## Board
ESP32-S3-WROOM-1-N16R8-M (16MB Flash, 8MB PSRAM)

## Commands

Before running any commands, activate ESP-IDF:
```bash
. ~/esp/esp-idf/export.sh
```

### Build a project
```bash
cd projects/<name>
idf.py build
```

### Flash and monitor
```bash
idf.py -p /dev/tty.usbmodem* flash monitor
```

### Configure project settings (WiFi, URLs, pins)
```bash
idf.py menuconfig
```

### Create new project
```bash
./scripts/new-project.sh <name>
cd projects/<name>
idf.py set-target esp32s3
```

## Structure
- `projects/` - Individual ESP-IDF projects (each with own README)
- `components/` - Shared ESP-IDF components (auto-discovered)
- `shared/` - Shared utilities
- `scripts/` - Helper scripts

## Conventions
- Each project in `projects/` is a standalone ESP-IDF project
- Shared components go in `components/` and are auto-included
- Each project has its own README documenting pins and usage
- Uses ESP-IDF v5.2 with modern driver APIs (e.g., I2C master driver)

## Code Patterns

Entry point and logging:
```c
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "project-name";

void app_main(void) {
    ESP_LOGI(TAG, "Starting...");
}
```

Adding component dependencies in `main/CMakeLists.txt`:
```cmake
idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES ssd1306 esp_wifi esp_http_client
)
```

## Common Pin Assignments
- GPIO8, GPIO9: I2C (SDA, SCL) for OLED displays
- GPIO4, GPIO5, GPIO6: I2S audio (BCLK, LRCLK, DIN)
- GPIO0: Boot button

Full pinout reference in main README.md.
