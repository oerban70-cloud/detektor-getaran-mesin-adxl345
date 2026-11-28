/*
 * Detektor Getaran Mesin — ESP32 + ADXL345 + OLED SSD1306
 *
 * Membaca percepatan tiga sumbu dari sensor ADXL345 (I2C), menghitung
 * besar getaran (selisih magnitude percepatan terhadap gravitasi 1 g),
 * menampilkannya di OLED, dan membunyikan buzzer + menyalakan LED merah
 * begitu getaran melewati ambang batas yang diatur.
 *
 * Wiring:
 *   ADXL345 VCC  -> 3V3 ESP32
 *   ADXL345 GND  -> GND ESP32
 *   ADXL345 SDA  -> GPIO21 (SDA I2C)
 *   ADXL345 SCL  -> GPIO22 (SCL I2C)
 *   OLED SSD1306 VCC -> 3V3 ESP32
 *   OLED SSD1306 GND -> GND ESP32
 *   OLED SSD1306 SDA -> GPIO21 (SDA I2C, berbagi bus dengan ADXL345)
 *   OLED SSD1306 SCL -> GPIO22 (SCL I2C, berbagi bus dengan ADXL345)
 *   Buzzer +      -> GPIO25 (aktif HIGH)
 *   Buzzer -      -> GND
 *   LED merah anoda -> GPIO26 via resistor 220 ohm (aktif HIGH)
 *   LED merah katoda -> GND
 *
 * Library yang dipakai:
 *   Adafruit ADXL345 (1.3.4), Adafruit Unified Sensor (1.1.15),
 *   Adafruit SSD1306 (2.5.17), Adafruit GFX Library (1.13.0)
 */

// ---------------------------------------------------------------------------
// Konfigurasi
// ---------------------------------------------------------------------------
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Pin I2C (bawaan ESP32)
const uint8_t PIN_SDA = 21;
const uint8_t PIN_SCL = 22;

// Pin output alarm
const uint8_t PIN_BUZZER = 25;  // buzzer aktif HIGH
const uint8_t PIN_LED_MERAH = 26;  // LED merah aktif HIGH

// Alamat I2C perangkat
const uint8_t ALAMAT_ADXL345 = 0x53;
const uint8_t ALAMAT_OLED = 0x3C;

// Ukuran layar OLED
const uint8_t LEBAR_OLED = 128;
const uint8_t TINGGI_OLED = 64;

// Ambang getaran (dalam g): alarm NYALA di ambang atas, MATI di ambang bawah
// (histeresis supaya alarm tidak bergetar on-off di sekitar ambang).
const float AMBANG_GETARAN_NYALA_G = 0.50;
const float AMBANG_GETARAN_MATI_G = 0.30;

// Jeda antar pembacaan sensor (milidetik)
const unsigned long INTERVAL_BACA_MS = 100;

// Percepatan gravitasi (m/s^2) untuk mengubah m/s^2 menjadi satuan g
const float GRAVITASI_MS2 = 9.80665;

// Rentang ukur sensor: +-16 g (paling lebar, cocok untuk getaran mesin)
const range_t RENTANG_ADXL345 = ADXL345_RANGE_16_G;

// ---------------------------------------------------------------------------
// Objek perangkat
// ---------------------------------------------------------------------------
Adafruit_ADXL345_Unified sensorGetar = Adafruit_ADXL345_Unified(345);
Adafruit_SSD1306 layarOled(LEBAR_OLED, TINGGI_OLED, &Wire, -1);

// Status alarm saat ini (false = aman, true = alarm menyala)
bool alarmAktif = false;

// ---------------------------------------------------------------------------
// Setup: inisialisasi pin, I2C, sensor, dan layar
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_MERAH, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED_MERAH, LOW);

  Wire.begin(PIN_SDA, PIN_SCL);

  if (!sensorGetar.begin(ALAMAT_ADXL345)) {
    Serial.println("ADXL345 tidak ditemukan! Periksa wiring SDA/SCL.");
    while (true) {
      delay(1000);
    }
  }
  sensorGetar.setRange(RENTANG_ADXL345);

  if (!layarOled.begin(SSD1306_SWITCHCAPVCC, ALAMAT_OLED)) {
    Serial.println("OLED SSD1306 tidak ditemukan! Periksa wiring SDA/SCL.");
    while (true) {
      delay(1000);
    }
  }
  layarOled.clearDisplay();
  layarOled.setTextSize(1);
  layarOled.setTextColor(SSD1306_WHITE);
  layarOled.setCursor(0, 0);
  layarOled.println("Detektor Getaran");
  layarOled.println("ADXL345 + OLED");
  layarOled.println("Siap mengukur...");
  layarOled.display();

  Serial.println("Detektor getaran siap.");
}

// ---------------------------------------------------------------------------
// Loop utama: baca sensor tiap INTERVAL_BACA_MS, hitung getaran,
// tampilkan di OLED, dan atur alarm.
// ---------------------------------------------------------------------------
void loop() {
  static unsigned long waktuBacaTerakhir = 0;
  unsigned long sekarang = millis();

  if (sekarang - waktuBacaTerakhir < INTERVAL_BACA_MS) {
    return;
  }
  waktuBacaTerakhir = sekarang;

  float getaranG = bacaGetaranG();
  perbaruiAlarm(getaranG);
  tampilkanOled(getaranG);
}

// ---------------------------------------------------------------------------
// bacaGetaranG: baca percepatan tiga sumbu (m/s^2), ubah ke g, lalu hitung
// besar getaran = |magnitude - 1 g| (saat diam magnitude = 1 g gravitasi).
// Mengembalikan besar getaran dalam satuan g.
// ---------------------------------------------------------------------------
float bacaGetaranG() {
  sensors_event_t event;
  sensorGetar.getEvent(&event);

  float axG = event.acceleration.x / GRAVITASI_MS2;
  float ayG = event.acceleration.y / GRAVITASI_MS2;
  float azG = event.acceleration.z / GRAVITASI_MS2;

  float magnitudeG = sqrt(axG * axG + ayG * ayG + azG * azG);
  float getaranG = fabs(magnitudeG - 1.0);

  Serial.print("Getaran: ");
  Serial.print(getaranG, 2);
  Serial.println(" g");
  return getaranG;
}

// ---------------------------------------------------------------------------
// perbaruiAlarm: nyalakan buzzer + LED kalau getaran melewati ambang atas,
// matikan kalau sudah turun di bawah ambang bawah (histeresis).
// ---------------------------------------------------------------------------
void perbaruiAlarm(float getaranG) {
  if (!alarmAktif && getaranG >= AMBANG_GETARAN_NYALA_G) {
    alarmAktif = true;
  } else if (alarmAktif && getaranG <= AMBANG_GETARAN_MATI_G) {
    alarmAktif = false;
  }
  digitalWrite(PIN_BUZZER, alarmAktif ? HIGH : LOW);
  digitalWrite(PIN_LED_MERAH, alarmAktif ? HIGH : LOW);
}

// ---------------------------------------------------------------------------
// tampilkanOled: tampilkan besar getaran + status AMAN/ALARM di layar.
// ---------------------------------------------------------------------------
void tampilkanOled(float getaranG) {
  layarOled.clearDisplay();
  layarOled.setCursor(0, 0);
  layarOled.println("GETARAN MESIN");
  layarOled.setTextSize(2);
  layarOled.setCursor(0, 16);
  layarOled.print(getaranG, 2);
  layarOled.println(" g");
  layarOled.setTextSize(1);
  layarOled.setCursor(0, 40);
  layarOled.print("Ambang: ");
  layarOled.print(AMBANG_GETARAN_NYALA_G, 1);
  layarOled.println(" g");
  layarOled.setCursor(0, 52);
  if (alarmAktif) {
    layarOled.println("STATUS: ALARM!");
  } else {
    layarOled.println("STATUS: AMAN");
  }
  layarOled.display();
}
