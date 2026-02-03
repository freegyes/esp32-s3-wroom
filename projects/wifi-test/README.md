# wifi-test

Tests WiFi connectivity and verifies internet access by making an HTTP request to httpbin.org.

## Hardware Requirements

- ESP32-S3-WROOM-1-N16R8-M

## Setup Credentials (not stored in git)

Configure your WiFi credentials using menuconfig:

```bash
cd projects/wifi-test
idf.py menuconfig
```

Navigate to: **WiFi Configuration** → Set your SSID and password.

The credentials are stored in `sdkconfig` which is gitignored.

## Build & Flash

```bash
cd projects/wifi-test
idf.py build
idf.py -p /dev/tty.usbmodem* flash monitor
```

## Expected Output

```
I (xxx) wifi-test: Connecting to 'YourSSID'...
I (xxx) wifi-test: Connected! IP: 192.168.x.x
I (xxx) wifi-test: Testing internet connection...
I (xxx) wifi-test: HTTP GET success! Status: 200, Content-Length: xxx
I (xxx) wifi-test: === INTERNET CONNECTION VERIFIED ===
```
