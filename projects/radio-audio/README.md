# Radio Audio

Internet radio with OLED display and audio output. Streams MP3 from internet radio stations, displays metadata on OLED, and plays audio through a MAX98357A I2S amplifier.

## Hardware

- **Display**: 0.96" 128×64 I²C OLED (SSD1306)
- **Amplifier**: MAX98357A I2S mono amplifier (3W, 4-8Ω)
- **Speaker**: 3W 4-8Ω speaker
- **WiFi**: ESP32-S3 built-in

## Wiring

### OLED Display (I²C)

| OLED | ESP32-S3 |
|------|----------|
| VCC  | 3V3      |
| GND  | GND      |
| SDA  | GPIO8    |
| SCL  | GPIO9    |

### MAX98357A I2S Amplifier

| MAX98357A | ESP32-S3 | Notes |
|-----------|----------|-------|
| VIN       | 3V3      | 2.5-5.5V input |
| GND       | GND      | |
| BCLK      | GPIO4    | Bit clock |
| LRC       | GPIO5    | Word select / LRCLK |
| DIN       | GPIO6    | Data in |
| GAIN      | —        | Float for 9dB (default) |
| SD        | —        | Float or pull high to enable |

### Speaker

Connect 3W 4-8Ω speaker to the MAX98357A output terminals (+ and −).

## Gain Settings

| GAIN Pin | Gain |
|----------|------|
| Float    | 9dB  |
| GND      | 12dB |
| VIN      | 15dB |

## Features

- MP3 decoding via minimp3 (header-only library)
- I2S audio at 44.1kHz 16-bit mono
- Stereo to mono downmix: (L+R)/2
- Software volume control
- ICY metadata display (station name, now playing)
- Auto-reconnect on stream/WiFi failure

## Configuration

`idf.py menuconfig` → **Radio Audio Configuration**:

- WiFi SSID
- WiFi Password  
- Radio Stream URL (MP3 only)

## Build & Flash

```bash
cd projects/radio-audio
idf.py menuconfig
idf.py build
idf.py -p /dev/tty.usbmodem* flash monitor
```

## Example MP3 Streams

| Station | URL |
|---------|-----|
| Radio Paradise 128k | `http://stream.radioparadise.com/mp3-128` |
## Troubleshooting
