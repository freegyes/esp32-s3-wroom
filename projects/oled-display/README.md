# OLED Display

Drives a 0.96" 128×64 I²C OLED display (SSD1306) with scrolling text output - a visual alternative to serial monitor.

## Hardware

- **Display**: 0.96" 128×64 I²C OLED (GME12864 / SSD1306)
- **Interface**: I²C @ 400kHz
- **Address**: 0x3C

## Wiring

| OLED | ESP32-S3 |
|------|----------|
| VCC  | 3V3      |
| GND  | GND      |
| SDA  | GPIO8    |
| SCL  | GPIO9    |

## Features

- 21 characters × 8 lines text display
- Auto-scrolling when text fills the screen
- `oled_printf()` for formatted output (like serial printf, but on OLED)
- 5×7 pixel font with 6-pixel character spacing
- Uses new I2C master driver API

## Build & Flash

```bash
cd projects/oled-display
idf.py build
idf.py -p /dev/tty.usbmodem* flash monitor
```

## SSD1306 Component API

The reusable `ssd1306` component in `components/ssd1306/` provides:

| Function | Description |
|----------|-------------|
| `ssd1306_init(dev, bus, addr)` | Initialize display on I2C bus |
| `ssd1306_clear(dev)` | Clear frame buffer |
| `ssd1306_update(dev)` | Push buffer to display |
| `ssd1306_draw_pixel(dev, x, y, on)` | Set/clear a pixel |
| `ssd1306_draw_char(dev, x, y, c)` | Draw single character |
| `ssd1306_draw_string(dev, x, y, str)` | Draw text string |
