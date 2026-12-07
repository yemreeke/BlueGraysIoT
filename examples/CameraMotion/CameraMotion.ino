/*
 * ╔══════════════════════════════════════════════════════════════╗
 * ║  BlueGrays IoT · CameraMotion                                ║
 * ║  BlueGrays · bluegrays.com                                   ║
 * ║  Hareket olunca fotoğraf çek, telefona bildirim gönder.      ║
 * ║  Take a photo on motion and notify the phone.                ║
 * ╚══════════════════════════════════════════════════════════════╝
 *
 * Kart / Board: AI Thinker ESP32-CAM, 5V 2A besleme / 5V 2A supply
 * Bağlantı / Wiring
 *   PIR HC-SR501 VCC → 5V   GND → GND   OUT → GPIO 13
 *
 * Uygulama şablonu / App template: "Hareket görünce fotoğraf"
 * "alarm" kapalıyken hareket görünür ama fotoğraf ve bildirim olmaz.
 * With "alarm" off, motion still shows but no photo or notification is sent.
 */

#include <BlueGraysIoT.h>
#include <BlueGraysCamera.h>

const char *DEVICE_KEY = "bgd_PASTE_YOUR_DEVICE_KEY";
const char *WIFI_NAME = "YOUR_WIFI_NAME";
const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

const int PIR_PIN = 13;
// PIR açıldıktan sonra yaklaşık 30 sn yerine oturur / The PIR settles about 30 s after power-up
const unsigned long WARMUP_MS = 30000;
// İki olay fotoğrafı arası en az süre / Minimum time between two event photos
const unsigned long EVENT_GAP_MS = 15000;
const unsigned long FLASH_MAX_MS = 120000;

BlueGraysIoT bg(DEVICE_KEY);
BlueGraysCamera cam;

bool alarmOn = true;
bool lastMotion = false;
bool snapRequested = false;
unsigned long lastEventMs = 0;
unsigned long flashOnAtMs = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  if (!cam.begin(FRAMESIZE_SVGA, 12)) Serial.println("Kamera başlatılamadı / Camera failed to start");

  bg.setDebug(Serial);
  bg.setLanguage(BG_LANG_TR);
  bg.onSwitch("alarm", [](bool on) { alarmOn = on; });
  bg.onSwitch("flas", [](bool on) {
    cam.setFlash(on);
    flashOnAtMs = millis();
  });
  bg.onSwitch("cek", [](bool on) {
    if (on) snapRequested = true;
  });
  bg.begin(WIFI_NAME, WIFI_PASSWORD);
}

void loop() {
  bg.loop();

  bool motion = digitalRead(PIR_PIN) == HIGH;
  bool rising = motion && !lastMotion;  // yükselen kenar / rising edge
  lastMotion = motion;
  bg.send("hareket", motion);

  bool gapOk = lastEventMs == 0 || millis() - lastEventMs >= EVENT_GAP_MS;
  if (rising && alarmOn && millis() > WARMUP_MS && gapOk) {
    lastEventMs = millis();
    cam.snap(bg, "motion");  // fotoğraf + bildirim / photo + notification
  }

  if (snapRequested) {
    snapRequested = false;
    cam.snap(bg, "manual");
    bg.send("cek", false);
  }
  if (cam.flash() && millis() - flashOnAtMs > FLASH_MAX_MS) {
    cam.setFlash(false);
    bg.send("flas", false);
  }
}
