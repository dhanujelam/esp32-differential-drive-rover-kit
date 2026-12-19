# ESP32 / ESP32-S3 Differential Drive Rover Kit

![Platform](https://img.shields.io/badge/Platform-ESP32%20%2F%20ESP32--S3-blue)
![Driver](https://img.shields.io/badge/Motor%20Driver-L298N%20PWM-orange)
![Control](https://img.shields.io/badge/Control-Wi--Fi%20AP%20%7C%20AsyncWeb%20%7C%20Bluetooth-green)
![License](https://img.shields.io/badge/License-MIT-lightgrey)

Collection of recovered **ESP32 & ESP32-S3 L298N differential-drive robotics firmware** progressing from basic motor diagnostics to Bluetooth Classic control, AsyncWebServer control, and a self-hosted ESP32-S3 Wi-Fi hotspot dashboard (`http://192.168.4.1`).

---

## Included Sketches

| Sketch | Board | Control Mode | Key Pins |
|---|---|---|---|
| [`firmware/esp32s3-wifi-hotspot/`](firmware/esp32s3-wifi-hotspot/) | ESP32-S3 | Self-hosted Wi-Fi AP + embedded HTML dashboard (`192.168.4.1`) | `IN1–IN4: 4, 5, 6, 7`, `ENA: 10`, `ENB: 11` |
| [`firmware/esp32-async-webserver/`](firmware/esp32-async-webserver/) | ESP32 | `ESPAsyncWebServer` browser UI | `ENA 14, IN1 27, IN2 26` / `ENB 32, IN3 25, IN4 33` |
| [`firmware/esp32-bluetooth-classic/`](firmware/esp32-bluetooth-classic/) | ESP32 (Core 2.x) | Bluetooth Classic Serial (`BluetoothSerial.h`) with fail-safe stop on invalid cmd | Same L298N channel mapping |
| [`firmware/diagnostics/esp32-motor-web-test/`](firmware/diagnostics/esp32-motor-web-test/) | ESP32 | Web-based motor verification harness | L298N |
| [`firmware/diagnostics/esp32-l298n-basic-test/`](firmware/diagnostics/esp32-l298n-basic-test/) | ESP32 | Minimal forward/reverse/PWM hardware test | L298N |
| [`firmware/diagnostics/esp32s3-l298n-test/`](firmware/diagnostics/esp32s3-l298n-test/) | ESP32-S3 | S3 L298N pin-check & motor ramp test | L298N |

## Setup
- Replace placeholder hotspot/Wi-Fi strings (`ESP32_AP` / `CHANGE_ME_1234` or `YOUR_WIFI_SSID`) locally before flashing.
- For `esp32-async-webserver`, install `AsyncTCP` and `ESPAsyncWebServer`.

## License
MIT License — see [LICENSE](LICENSE).
