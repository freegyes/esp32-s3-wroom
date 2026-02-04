# rotary-encoder

Reads an EC11B rotary encoder with push button using the ESP32-S3's hardware pulse counter (PCNT).

## Wiring

| Encoder Pin | ESP32-S3 Pin | Description |
|-------------|--------------|-------------|
| GND         | GND          | Ground |
| S1          | GPIO6        | Encoder phase A |
| S2          | GPIO7        | Encoder phase B |
| Key         | GPIO8        | Push button (active LOW) |
| 5V          | 3.3V         | Power (3.3V required - ESP32-S3 GPIOs are not 5V tolerant) |

```
EC11B Module          ESP32-S3
┌─────────────┐       ┌─────────┐
│ GND ────────┼───────┤ GND     │
│ S1 ─────────┼───────┤ GPIO6   │
│ S2 ─────────┼───────┤ GPIO7   │
│ Key ────────┼───────┤ GPIO8   │
│ 5V ─────────┼───────┤ 3.3V    │
└─────────────┘       └─────────┘
```

## Build & Flash

```bash
cd projects/rotary-encoder
idf.py build
idf.py -p /dev/tty.usbmodem* flash monitor
```

## Output

```
I (xxx) rotary-encoder: Rotary Encoder Test
I (xxx) rotary-encoder: Encoder: 1 (delta: +1)
I (xxx) rotary-encoder: Encoder: 2 (delta: +1)
I (xxx) rotary-encoder: Encoder: 1 (delta: -1)
I (xxx) rotary-encoder: Button pressed!
```

Rotate clockwise for positive counts, counter-clockwise for negative.
