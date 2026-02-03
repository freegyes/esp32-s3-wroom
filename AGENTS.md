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
idf.py -p /dev/tty.usbserial-* flash monitor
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
