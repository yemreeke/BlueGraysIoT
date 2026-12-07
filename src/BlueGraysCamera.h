/*
 * ╔══════════════════════════════════════════════════════════════╗
 * ║  BlueGrays IoT · kamera / camera                             ║
 * ║  BlueGrays · bluegrays.com                                   ║
 * ║  ESP32-CAM ile fotoğraf çek, uygulamaya gönder.              ║
 * ║  Take a photo with an ESP32-CAM and send it to the app.      ║
 * ╚══════════════════════════════════════════════════════════════╝
 *
 * Kartta kullanılan pinler / Pins taken by the board:
 *   Kamera / camera: GPIO 0, 5, 18, 19, 21, 22, 23, 25, 26, 27, 32, 34, 35, 36, 39
 *   Flaş LED / flash LED: GPIO 4
 *   Boş ve güvenli / free and safe: GPIO 13, 14 (ADC2: Wi-Fi açıkken analog okunmaz /
 *   ADC2: no analog reads while Wi-Fi is on). GPIO 12 açılışta HIGH olmamalı / must not be
 *   HIGH at boot. GPIO 1 ve 3 programlama için / are for programming.
 */

#ifndef BLUEGRAYS_CAMERA_H
#define BLUEGRAYS_CAMERA_H

#if !defined(ARDUINO_ARCH_ESP32)
#error "BlueGraysCamera yalnız ESP32-CAM ile çalışır / BlueGraysCamera needs an ESP32-CAM board."
#endif

#include <Arduino.h>
#include "esp_camera.h"
#include "BlueGraysIoT.h"

class BlueGraysCamera {
public:
  // AI Thinker ESP32-CAM pinleriyle başlatır. quality: 4-63, küçük sayı = daha iyi ve daha büyük dosya.
  // Starts with the AI Thinker ESP32-CAM pins. quality: 4-63, a lower number = better and bigger file.
  bool begin(framesize_t frameSize = FRAMESIZE_VGA, int quality = 12);
  bool ready() const { return _ready; }

  // Flaş LED'i (GPIO 4) / The flash LED (GPIO 4)
  void setFlash(bool on);
  bool flash() const { return _flash; }
  // Flaş başka pindeyse ya da yoksa (-1) / If the flash is on another pin or missing (-1)
  void setFlashPin(int pin) { _flashPin = pin; }

  void setQuality(int quality);
  void setFrameSize(framesize_t frameSize);
  void setVerticalFlip(bool on);
  void setMirror(bool on);

  // Fotoğraf çekip gönderir. Dosya çok büyükse kaliteyi düşürüp yeniden dener.
  // Kamera hazır değilse ve bir olaysa fotoğrafsız bildirim gönderir.
  // Takes a photo and sends it. If the file is too large it lowers the quality and tries again.
  // Without a camera, an event is still sent as a notice without a photo.
  bool snap(BlueGraysIoT &bg, const char *reason = "manual");

  // Kendi işin için kare al ve geri ver / Grab a frame for your own use and give it back
  camera_fb_t *capture();
  void release(camera_fb_t *fb);

private:
  bool _ready = false;
  bool _flash = false;
  int _flashPin = 4;
  int _quality = 12;
};

#endif // BLUEGRAYS_CAMERA_H
