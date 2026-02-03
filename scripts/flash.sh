#!/bin/bash
# Flash a project to the ESP32-S3
# Usage: ./scripts/flash.sh <project_name> [port]

set -e

PROJECT_NAME="$1"
PORT="${2:-/dev/tty.usbserial-*}"

if [ -z "$PROJECT_NAME" ]; then
    echo "Usage: $0 <project_name> [port]"
    echo "Available projects:"
    ls -1 projects/
    exit 1
fi

PROJECT_DIR="projects/$PROJECT_NAME"

if [ ! -d "$PROJECT_DIR" ]; then
    echo "Error: Project '$PROJECT_NAME' not found in projects/"
    exit 1
fi

cd "$PROJECT_DIR"
idf.py -p "$PORT" flash monitor
