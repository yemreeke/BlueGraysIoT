/*
 * ╔══════════════════════════════════════════════════════════════╗
 * ║  BlueGrays IoT · kamera / camera                             ║
 * ║  BlueGrays · bluegrays.com                                   ║
 * ╚══════════════════════════════════════════════════════════════╝
 */

#if defined(ARDUINO_ARCH_ESP32)

#include "BlueGraysCamera.h"
#include <string.h>

// AI Thinker ESP32-CAM pinleri / AI Thinker ESP32-CAM pins
#define BG_CAM_PWDN 32
#define BG_CAM_RESET -1
#define BG_CAM_XCLK 0
#define BG_CAM_SIOD 26
#define BG_CAM_SIOC 27
#define BG_CAM_Y9 35
#define BG_CAM_Y8 34
#define BG_CAM_Y7 39
#define BG_CAM_Y6 36
#define BG_CAM_Y5 21
#define BG_CAM_Y4 19
#define BG_CAM_Y3 18
#define BG_CAM_Y2 5
#define BG_CAM_VSYNC 25
#define BG_CAM_HREF 23
#define BG_CAM_PCLK 22

static int bgClampQuality(int q) { return q < 4 ? 4 : (q > 63 ? 63 : q); }

bool BlueGraysCamera::begin(framesize_t frameSize, int quality) {
  _quality = bgClampQuality(quality);
  if (_flashPin >= 0) {
    pinMode(_flashPin, OUTPUT);
    digitalWrite(_flashPin, LOW);
  }

  camera_config_t c;
  memset(&c, 0, sizeof(c));
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = BG_CAM_Y2;
  c.pin_d1 = BG_CAM_Y3;
  c.pin_d2 = BG_CAM_Y4;
  c.pin_d3 = BG_CAM_Y5;
  c.pin_d4 = BG_CAM_Y6;
  c.pin_d5 = BG_CAM_Y7;
  c.pin_d6 = BG_CAM_Y8;
  c.pin_d7 = BG_CAM_Y9;
  c.pin_xclk = BG_CAM_XCLK;
  c.pin_pclk = BG_CAM_PCLK;
  c.pin_vsync = BG_CAM_VSYNC;
  c.pin_href = BG_CAM_HREF;
  c.pin_sccb_sda = BG_CAM_SIOD;
  c.pin_sccb_scl = BG_CAM_SIOC;
  c.pin_pwdn = BG_CAM_PWDN;
  c.pin_reset = BG_CAM_RESET;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = frameSize;
  c.jpeg_quality = _quality;
  // PSRAM varsa iki kare, her zaman en yenisi; yoksa küçük tek kare
  // With PSRAM two frames and always the latest; without it one small frame
  if (psramFound()) {
    c.fb_count = 2;
    c.fb_location = CAMERA_FB_IN_PSRAM;
    c.grab_mode = CAMERA_GRAB_LATEST;
  } else {
    c.fb_count = 1;
    c.fb_location = CAMERA_FB_IN_DRAM;
    c.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    if (frameSize > FRAMESIZE_SVGA) c.frame_size = FRAMESIZE_SVGA;
  }

  _ready = esp_camera_init(&c) == ESP_OK;
  return _ready;
}

void BlueGraysCamera::setFlash(bool on) {
  _flash = on;
  if (_flashPin >= 0) digitalWrite(_flashPin, on ? HIGH : LOW);
}

void BlueGraysCamera::setQuality(int quality) {
  _quality = bgClampQuality(quality);
  sensor_t *s = _ready ? esp_camera_sensor_get() : nullptr;
  if (s) s->set_quality(s, _quality);
}

void BlueGraysCamera::setFrameSize(framesize_t frameSize) {
  sensor_t *s = _ready ? esp_camera_sensor_get() : nullptr;
  if (s) s->set_framesize(s, frameSize);
}

void BlueGraysCamera::setVerticalFlip(bool on) {
  sensor_t *s = _ready ? esp_camera_sensor_get() : nullptr;
  if (s) s->set_vflip(s, on ? 1 : 0);
}

void BlueGraysCamera::setMirror(bool on) {
  sensor_t *s = _ready ? esp_camera_sensor_get() : nullptr;
  if (s) s->set_hmirror(s, on ? 1 : 0);
}

camera_fb_t *BlueGraysCamera::capture() {
  return _ready ? esp_camera_fb_get() : nullptr;
}

void BlueGraysCamera::release(camera_fb_t *fb) {
  if (fb) esp_camera_fb_return(fb);
}

bool BlueGraysCamera::snap(BlueGraysIoT &bg, const char *reason) {
  bool isEvent = reason && strcmp(reason, "manual") != 0;
  if (!_ready) return isEvent ? bg.sendEvent(reason) : false;

  // Bekleyen eski kareyi at: fotoğraf şu anı göstersin
  // Drop the waiting old frame so the photo shows this moment
  release(capture());

  sensor_t *s = esp_camera_sensor_get();
  camera_fb_t *fb = capture();
  int q = _quality;
  // Çok büyükse kaliteyi düşürüp en fazla 3 kez yeniden dene
  // If too large, lower the quality and retry up to 3 times
  for (int i = 0; fb && fb->len > BG_PHOTO_MAX_BYTES && i < 3 && s; i++) {
    release(fb);
    q = bgClampQuality(q + 10);
    s->set_quality(s, q);
    release(capture());
    fb = capture();
  }
  if (s && q != _quality) s->set_quality(s, _quality);

  if (!fb) return isEvent ? bg.sendEvent(reason) : false;
  bool ok = bg.sendPhoto(fb->buf, fb->len, reason);
  release(fb);
  return ok;
}

#endif // ARDUINO_ARCH_ESP32
