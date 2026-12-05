/*
 * ╔══════════════════════════════════════════════════════════════╗
 * ║  BlueGrays IoT · ServoCurtain                                ║
 * ║  BlueGrays · bluegrays.com                                   ║
 * ║  Perdeyi (ya da herhangi bir kolu) telefondan döndür.        ║
 * ║  Turn a curtain, or any lever, from your phone.              ║
 * ╚══════════════════════════════════════════════════════════════╝
 *
 * Bağlantı / Wiring
 *   Servo sinyal (turuncu) → ESP32 GPIO 18  ·  Pico W GP17
 *   Servo VCC (kırmızı)    → 5V (VIN / VBUS)    Servo GND (kahverengi) → GND
 *
 * ESP32'de "ESP32Servo" kütüphanesi gerekir (Kütüphane Yöneticisi). Pico W'de kartın kendi Servo kütüphanesi kullanılır.
 * ESP32 needs the "ESP32Servo" library (Library Manager). Pico W uses the Servo library that ships with the core.
 *
 * Uygulama şablonu / App template: "Servo ile perde"
 *   aci → 0–180° kaydırıcı / slider
 */

#include <BlueGraysIoT.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <ESP32Servo.h>
#else
#include <Servo.h>
#endif

const char *DEVICE_KEY = "bgd_PASTE_YOUR_DEVICE_KEY";
const char *WIFI_NAME = "YOUR_WIFI_NAME";
const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#if defined(ARDUINO_ARCH_ESP32)
const int SERVO_PIN = 18;
#elif defined(ARDUINO_ARCH_ESP8266)  // NodeMCU / Wemos D1 mini: GPIO numarası, kartta yazan D adı yorumda / GPIO number, the D label printed on the board in the comment
const int SERVO_PIN = 14;  // D5
#else
const int SERVO_PIN = 17;
#endif

BlueGraysIoT bg(DEVICE_KEY);
Servo servo;

void setup() {
  Serial.begin(115200);
  servo.attach(SERVO_PIN);

  bg.setDebug(Serial);
  bg.setLanguage(BG_LANG_TR);

  // Elektrik gidip gelince son açı sunucudan gelir ve servo oraya döner.
  // After a power cut the last angle comes from the server and the servo returns to it.
  bg.onNumber("aci", [](float v) { servo.write(constrain((int)v, 0, 180)); });

  bg.begin(WIFI_NAME, WIFI_PASSWORD);
}

void loop() {
  bg.loop();
}
