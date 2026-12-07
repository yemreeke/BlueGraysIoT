# Changelog

## 0.3.0 · 2026-12-24

- ESP32-CAM photos: `BlueGraysCamera` (AI Thinker pins, PSRAM frame buffers, flash LED on GPIO 4) with `snap()`, which lowers the JPEG quality and retries when a frame is over the size limit.
- `sendPhoto()` uploads a JPEG (up to 200 KB) over HTTPS with the device key; `sendEvent()` sends an event without a photo. A reason other than `manual` (`motion`, `laser`, `distance`) notifies the phone. ESP32 only; other boards log a message and return false.
- `lastPhotoStatus()` and `setApiServer()`.
- Four camera examples: CameraPhoto, CameraMotion (PIR), CameraLaser (laser + LDR module) and CameraDistance (HC-SR04 with a threshold from the app).
- CI also compiles for the AI Thinker ESP32-CAM; camera examples are skipped on ESP8266 and Pico W.

## 0.2.0 · 2026-12-05

- ESP8266 support (esp8266 core 3.x: NodeMCU, Wemos D1 mini and other ESP-12 boards). TLS uses BearSSL with the same bundled root certificates.
- Every example now has ESP8266 pins (GPIO number, with the D label in a comment); SoilPump reads the 10-bit A0 input on the ESP8266.
- The board reports `esp8266` in the `X-BG-Lib` header.

## 0.1.0 · 2026-11-06

First preview.

- ESP32 (esp32 core 3.x) and Raspberry Pi Pico W (arduino-pico) support.
- Secure WebSocket to `iot.bluegrays.com` with bundled root certificates (GTS R1, GTS R4, GlobalSign R1, ISRG X1, ISRG X2).
- `onSwitch`, `onNumber`, `onColor`, `onChoice` commands with acknowledgements.
- `send` for numbers, booleans, text and colors; change detection, deadband and server-driven rate limit.
- Automatic Wi-Fi and server reconnects with backoff, 60 s wait after a duplicate-key kick.
- State restore after reconnect, clock sync before TLS.
- English and Turkish status messages.
- Six examples matching the BlueGrays app templates.
