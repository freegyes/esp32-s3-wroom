# ESP32-S3-WROOM Development Playground

Board: **ESP32-S3-WROOM-1-N16R8-M** (16MB Flash, 8MB PSRAM)

## Setup

### Install ESP-IDF

```bash
# Install prerequisites (macOS)
brew install cmake ninja dfu-util python3

# Clone ESP-IDF
mkdir -p ~/esp
cd ~/esp
git clone -b v5.2 --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh esp32s3

# Add to your shell profile (~/.zshrc or ~/.bashrc):
alias get_idf='. $HOME/esp/esp-idf/export.sh'
```

### Activate ESP-IDF

Before working with projects, activate the environment:
```bash
get_idf
```

## Projects

| Project | Description | Status |
|---------|-------------|--------|
| [hello-world](projects/hello-world/) | Minimal test - verifies toolchain and serial communication | ✅ Working |
| [wifi-test](projects/wifi-test/) | WiFi connectivity and internet access test | ✅ Working |
| [rotary-encoder](projects/rotary-encoder/) | EC11B rotary encoder with push button (PCNT driver) | ⚠️ Wiring pending |

## Project Structure

```
├── projects/           # Mini-projects (each is a standalone ESP-IDF project)
│   ├── hello-world/    # Basic serial output test
│   ├── wifi-test/      # WiFi + internet connectivity test
│   ├── rotary-encoder/ # EC11B rotary encoder input
│   └── ...
├── components/         # Shared ESP-IDF components
├── shared/             # Shared utilities/modules
└── scripts/            # Helper scripts
```

## Quick Start

```bash
# Create a new project
./scripts/new-project.sh blink

# Build and flash
cd projects/blink
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/tty.usbmodem* flash monitor
```

## Hardware Reference

Type: ESP32-S3-WROOM-1-N16R8-M

pinout left header:
```
1  3V3
2  RST

3  GPIO4   (T4,  ADC1_CH3, CAM_SIOD)
4  GPIO5   (T5,  ADC1_CH4, CAM_SIOC)
5  GPIO6   (T6,  ADC1_CH5, CAM_VSYNC)
6  GPIO7   (T7,  ADC1_CH6, CAM_HREF)

7  GPIO15  (U0RTS, ADC2_CH4, CAM_XCLK)
8  GPIO16  (U0CTS, ADC2_CH5, CAM_Y9)
9  GPIO17  (U1TXD, ADC2_CH6, CAM_Y8)
10 GPIO18  (U1RXD, ADC2_CH7, CAM_Y7)

11 GPIO8   (T8,  ADC1_CH7, CAM_Y4)
12 GPIO3   (T3,  ADC1_CH2, JTAG_EN)
13 GPIO46  (LOG)

14 GPIO9   (T9,  ADC1_CH8, CAM_Y3)
15 GPIO10  (T10, ADC1_CH9, CAM_Y5)
16 GPIO11  (T11, ADC2_CH0, CAM_Y2)
17 GPIO12  (T12, ADC2_CH1, CAM_Y6)
18 GPIO13  (T13, ADC2_CH2, CAM_PCLK)
19 GPIO14  (T14, ADC2_CH3)

20 5V
```

pinout right header
```
1  GPIO43  (U0TXD, LED_TX)
2  GPIO44  (U0RXD, LED_RX)

3  GPIO1   (ADC1_CH0, T1)
4  GPIO2   (ADC1_CH1, T2, LED_ON)

5  GPIO42  (MTMS)
6  GPIO41  (MTDI)

7  GPIO40  (SD_DATA, MTDO)
8  GPIO39  (SD_CLK,  MTCK)
9  GPIO38  (SD_CMD)

10 GPIO37  (PSRAM)
11 GPIO36  (PSRAM)
12 GPIO35  (PSRAM)

13 GPIO0   (Boot)

14 GPIO45  (VSPI)
15 GPIO48  (WS2812)
16 GPIO47

17 GPIO21
18 GPIO20  (USB_D-, ADC2_CH9, U1CTS)
19 GPIO19  (USB_D+, ADC2_CH8, U1RTS)

20 GND
```