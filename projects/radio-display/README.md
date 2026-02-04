# Radio Display

Internet radio stream metadata display. Connects to WiFi, streams from any internet radio station, and shows station name and currently playing track on an OLED display.

## Hardware

- **Display**: 0.96" 128×64 I²C OLED (SSD1306)
- **WiFi**: ESP32-S3 built-in

## Wiring

| OLED | ESP32-S3 |
|------|----------|
| VCC  | 3V3      |
| GND  | GND      |
| SDA  | GPIO8    |
| SCL  | GPIO9    |

## Features

- WiFi connection with status feedback on OLED
- ICY metadata parsing (station name, now playing)
- Auto-wrapping text display
- WiFi indicator (`*`) in top-right corner
- Auto-reconnect on stream/WiFi failure

## Configuration

Configure via `idf.py menuconfig` → **Radio Display Configuration**:

| Setting | Description |
|---------|-------------|
| WiFi SSID | Your WiFi network name |
| WiFi Password | Your WiFi password |
| Radio Stream URL | Stream URL (MP3/AAC recommended for metadata) |

## Build & Flash

```bash
cd projects/radio-display
idf.py menuconfig    # Set WiFi credentials and stream URL
idf.py build
idf.py -p /dev/tty.usbmodem* flash monitor
```

## Display Layout

```
┌──────────────────────┐
│ Station Name       * │  <- WiFi indicator
│ (wrapped if long)    │
│                      │
│ Now Playing Title    │
│ (wrapped across      │
│  multiple lines)     │
│                      │
│                      │
└──────────────────────┘
```

## ICY Metadata Protocol

The display uses the ICY (Icecast) metadata protocol:

1. Sends `Icy-MetaData: 1` header with stream request
2. Server responds with `icy-metaint` (bytes between metadata blocks)
3. Parses `icy-name` header for station name
4. Extracts `StreamTitle` from inline metadata for now-playing info

**Note**: Use MP3 or AAC streams for metadata support. Ogg/Vorbis streams typically don't provide ICY metadata.

## Example Streams

| Station | URL |
|---------|-----|
| Radio Paradise (AAC 320k) | `http://stream.radioparadise.com/aac-320` |
