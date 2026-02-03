# rotary-encoder

Reads an EC11B rotary encoder with push button using the ESP32-S3's hardware pulse counter (PCNT).

## Hardware Requirements

- ESP32-S3-WROOM-1-N16R8-M
- EC11B rotary encoder module (20 pulses/revolution, with push button)

## Wiring

| Encoder Pin | ESP32-S3 Pin | Description |
|-------------|--------------|-------------|
| GND         | GND          | Ground |
| S1          | GPIO4        | Encoder phase A |
| S2          | GPIO5        | Encoder phase B |
| Key         | GPIO6        | Push button (active LOW) |
| 5V          | 3.3V         | Power (use 3.3V - ESP32-S3 GPIOs are not 5V tolerant) |

```
EC11B Module          ESP32-S3
┌─────────────┐       ┌─────────┐
│ GND ────────┼───────┤ GND     │
│ S1 ─────────┼───────┤ GPIO4   │
│ S2 ─────────┼───────┤ GPIO5   │
│ Key ────────┼───────┤ GPIO6   │
│ 5V ─────────┼───────┤ 3.3V    │
└─────────────┘       └─────────┘
```

## Build & Flash

```bash
cd projects/rotary-encoder
idf.py build
idf.py -p /dev/tty.usbmodem* flash monitor
```

## Expected Output

```
I (xxx) rotary-encoder: Rotary Encoder Test
I (xxx) rotary-encoder: Wiring: A->GPIO4, B->GPIO5, SW->GPIO6, VCC->3.3V, GND->GND
I (xxx) rotary-encoder: Encoder: 1 (delta: +1)
I (xxx) rotary-encoder: Encoder: 2 (delta: +1)
I (xxx) rotary-encoder: Encoder: 1 (delta: -1)
I (xxx) rotary-encoder: Button pressed!
```

Rotate clockwise for positive counts, counter-clockwise for negative.

## Notes

- **3.3V power is required** - ESP32-S3 GPIOs are not 5V tolerant. Powering the module from 5V would output 5V signals and damage the chip.
- **No external pull-ups needed** - The module has built-in pull-up resistors for S1/S2, and the code enables internal pull-up for the Key button.

## Status

⚠️ **Wiring not yet verified** - Code is ready, but the encoder module needs proper soldered connections to work reliably on a breadboard.
