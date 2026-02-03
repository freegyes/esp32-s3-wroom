#!/bin/bash
# Build a project
# Usage: ./scripts/build.sh <project_name>

set -e

PROJECT_NAME="$1"

if [ -z "$PROJECT_NAME" ]; then
    echo "Usage: $0 <project_name>"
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
idf.py build
