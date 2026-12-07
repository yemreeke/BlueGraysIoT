/*
 * ╔══════════════════════════════════════════════════════════════╗
 * ║  BlueGrays IoT · CameraPhoto                                 ║
 * ║  BlueGrays · bluegrays.com                                   ║
 * ║  Uygulamadan flaşı aç, fotoğraf çek, son fotoğrafı gör.      ║
 * ║  Turn the flash on, take a photo, see the latest one.        ║
 * ╚══════════════════════════════════════════════════════════════╝
 *
 * Kart / Board: AI Thinker ESP32-CAM (Arduino IDE: "AI Thinker ESP32-CAM")
 * Besleme / Power: 5V 2A → 5V, GND → GND (zayıf adaptör kartı yeniden başlatır /
 *   a weak adapter makes the board reboot)
 * Yükleme / Upload: ESP32-CAM-MB USB kartı ya da FTDI (5V, GND, U0R ↔ TX, U0T ↔ RX,
 *   yüklerken IO0 → GND / IO0 → GND while uploading)
 *
 * Uygulama şablonu / App template: "Uzaktan fotoğraf"
 */

#include <BlueGraysIoT.h>
#include <BlueGraysCamera.h>

const char *DEVICE_KEY = "bgd_PASTE_YOUR_DEVICE_KEY";
const char *WIFI_NAME = "YOUR_WIFI_NAME";
const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

BlueGraysIoT bg(DEVICE_KEY);
BlueGraysCamera cam;

// Flaş ısınır, 2 dakika sonra kendini kapatır / The flash gets hot, it turns itself off after 2 minutes
const unsigned long FLASH_MAX_MS = 120000;
unsigned long flashOnAtMs = 0;
bool snapRequested = false;

void setup() {
  Serial.begin(115200);
  if (!cam.begin(FRAMESIZE_SVGA, 12)) Serial.println("Kamera başlatılamadı / Camera failed to start");

  bg.setDebug(Serial);
  bg.setLanguage(BG_LANG_TR);
  bg.onSwitch("flas", [](bool on) {
    cam.setFlash(on);
    flashOnAtMs = millis();
  });
  // Fotoğraf loop() içinde çekilir: yükleme 1-3 sn sürer, komut hemen yanıtlanır.
  // The photo is taken in loop(): the upload takes 1-3 s, the command is answered right away.
  bg.onSwitch("cek", [](bool on) {
    if (on) snapRequested = true;
  });
  bg.begin(WIFI_NAME, WIFI_PASSWORD);
}

void loop() {
  bg.loop();

  if (snapRequested) {
    snapRequested = false;
    cam.snap(bg, "manual");
    bg.send("cek", false);  // düğme kendini kapatır / the button switches itself off
  }
  if (cam.flash() && millis() - flashOnAtMs > FLASH_MAX_MS) {
    cam.setFlash(false);
    bg.send("flas", false);
  }
}
