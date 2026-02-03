# internet-radio

Streams internet radio (AAC) and outputs audio via USB Audio Class to a connected USB audio device.

## Hardware Requirements

- ESP32-S3-WROOM-1-N16R8-M
- USB-OTG cable (USB-A female to connect mixer/speaker)
- Class-compliant USB audio device (mixer, speaker, or DAC)

## Features

- Connects to WiFi on boot
- Streams from configurable internet radio URL (default: Radio Paradise 320k AAC)
- Outputs audio via USB Host to connected USB audio device

## Setup

1. Configure WiFi credentials:
   ```bash
   cd projects/internet-radio
   idf.py menuconfig
   ```
   Navigate to: **Internet Radio Configuration** → Set SSID, password, and stream URL.

2. Build and flash:
   ```bash
   idf.py build
   idf.py -p /dev/tty.usbmodem* flash monitor
   ```

3. Connect your USB audio device to the ESP32-S3's USB port.

## Current Status

⚠️ **Work in Progress** - Builds and runs, but audio output not yet complete.

- ✅ WiFi connection
- ✅ HTTP stream fetching (receives AAC data)
- ✅ USB Audio Host initialization (detects connected devices)
- ❌ AAC decoding (not yet implemented)
- ❌ Audio output to USB device (pending AAC decoder integration)

Next steps to complete:
1. Add AAC decoder (libhelix-aac or esp-adf)
2. Decode AAC frames to PCM
3. Send PCM to USB speaker via `uac_spk_streaming_write()`

## Stream URL

Default: `http://stream.radioparadise.com/aac-320` (Radio Paradise 320k AAC)

## Architecture

```
┌─────────────┐     ┌──────────────┐     ┌─────────────┐     ┌───────────────┐
│ WiFi/HTTP   │────▶│ AAC Decoder  │────▶│ Ring Buffer │────▶│ USB Audio Out │
│ (stream)    │     │ (PCM audio)  │     │ (PCM data)  │     │ (to mixer)    │
└─────────────┘     └──────────────┘     └─────────────┘     └───────────────┘
```

## Notes

- Your USB mixer must be a class-compliant USB audio device
- The ESP32-S3 acts as USB Host, the mixer as USB Device
- Some mixers may not work if they only support being connected to a computer
