# hello-world

A minimal test project that verifies the ESP-IDF toolchain, build system, and serial communication are working correctly.

## Hardware Requirements

- ESP32-S3-WROOM-1-N16R8-M

## Build & Flash

```bash
cd projects/hello-world
idf.py build
idf.py -p /dev/tty.usbmodem* flash monitor
```

Or from the root directory:
```bash
./scripts/flash.sh hello-world
```
