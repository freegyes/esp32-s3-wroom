#!/bin/bash
# Create a new project from template
# Usage: ./scripts/new-project.sh <project_name>

set -e

PROJECT_NAME="$1"

if [ -z "$PROJECT_NAME" ]; then
    echo "Usage: $0 <project_name>"
    exit 1
fi

PROJECT_DIR="projects/$PROJECT_NAME"

if [ -d "$PROJECT_DIR" ]; then
    echo "Error: Project '$PROJECT_NAME' already exists"
    exit 1
fi

mkdir -p "$PROJECT_DIR/main"

# Create CMakeLists.txt
cat > "$PROJECT_DIR/CMakeLists.txt" << 'EOF'
cmake_minimum_required(VERSION 3.16)

# Include shared components
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../../components")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(PROJECT_NAME_PLACEHOLDER)
EOF

sed -i '' "s/PROJECT_NAME_PLACEHOLDER/$PROJECT_NAME/" "$PROJECT_DIR/CMakeLists.txt"

# Create main component CMakeLists.txt
cat > "$PROJECT_DIR/main/CMakeLists.txt" << 'EOF'
idf_component_register(SRCS "main.c"
                       INCLUDE_DIRS ".")
EOF

# Create main.c
cat > "$PROJECT_DIR/main/main.c" << 'EOF'
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "main";

void app_main(void)
{
    ESP_LOGI(TAG, "Hello from PROJECT_NAME_PLACEHOLDER!");
    
    while (1) {
        ESP_LOGI(TAG, "Running...");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
EOF

sed -i '' "s/PROJECT_NAME_PLACEHOLDER/$PROJECT_NAME/" "$PROJECT_DIR/main/main.c"

# Create README
cat > "$PROJECT_DIR/README.md" << EOF
# $PROJECT_NAME

## Description

TODO: Describe what this project does.

## Hardware Requirements

- ESP32-S3-WROOM-1-N16R8-M

## Pin Connections

TODO: List pin connections if applicable.

## Build & Flash

\`\`\`bash
cd projects/$PROJECT_NAME
idf.py build
idf.py -p /dev/tty.usbserial-* flash monitor
\`\`\`

Or from the root directory:
\`\`\`bash
./scripts/flash.sh $PROJECT_NAME
\`\`\`
EOF

echo "Created project: $PROJECT_DIR"
echo "Next steps:"
echo "  cd $PROJECT_DIR"
echo "  idf.py set-target esp32s3"
echo "  idf.py build"
