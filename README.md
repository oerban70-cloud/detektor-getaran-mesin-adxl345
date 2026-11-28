# Detektor Getaran Mesin — ESP32 + ADXL345 + OLED SSD1306

Mesinmu bergetar berlebih, tapi kamu baru tahu setelah rusak? Alat kecil
ini menangkap getaran mesin sebelum kerusakannya parah. Sensor ADXL345
membaca percepatan tiga sumbu, ESP32 mengubahnya jadi satu angka getaran
dalam satuan g, dan menampilkannya di OLED 128x64. Begitu getaran melewati
batas aman 0,50 g, buzzer berbunyi dan LED merah menyala — jadi kamu tahu
kondisi mesin dari angka di layar, bukan dari bunyi yang sudah terlambat.

Video penjelasan (60 detik):
https://www.youtube.com/shorts/X1s19zScf9Q

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat |
| ADXL345 | Sensor percepatan 3 sumbu, rentang +-16 g, alamat I2C 0x53 |
| OLED SSD1306 128x64 | Tampil besar getaran + status AMAN/ALARM (bus I2C, alamat 0x3C) |
| Buzzer aktif | Bunyi kalau getaran lewat ambang (GPIO25, aktif HIGH) |
| LED merah + resistor 220 ohm | Menyala kalau alarm aktif (GPIO26, aktif HIGH) |
| Catu USB 5V | Catu daya ESP32 (VIN) |

## Wiring

| Dari | Ke |
|---|---|
| ADXL345 VCC | ESP32 3V3 |
| ADXL345 GND | ESP32 GND |
| ADXL345 SDA | ESP32 GPIO21 (SDA I2C) |
| ADXL345 SCL | ESP32 GPIO22 (SCL I2C) |
| OLED VCC | ESP32 3V3 |
| OLED GND | ESP32 GND |
| OLED SDA / SCL | ESP32 GPIO21 / GPIO22 (satu bus I2C dengan ADXL345) |
| Buzzer + | ESP32 GPIO25 (aktif HIGH) |
| Buzzer - | ESP32 GND |
| LED merah anoda | ESP32 GPIO26 via resistor 220 ohm (aktif HIGH) |
| LED merah katoda | ESP32 GND |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

1. ADXL345 dibaca lewat library Adafruit ADXL345 (rentang +-16 g — paling
   lebar, cocok untuk getaran mesin). Tiap bacaan menghasilkan percepatan
   X, Y, Z dalam m/s², lalu diubah ke satuan g (dibagi 9,80665).
2. Besar getaran dihitung dari magnitude vektor percepatan dikurangi 1 g
   gravitasi: saat mesin diam, magnitude-nya 1 g (gravitasi bumi) sehingga
   getarannya 0. Begitu mesin bergetar, magnitude menyimpang dari 1 g dan
   selisihnya itulah angka getaran yang ditampilkan.
3. ESP32 membaca sensor dan memperbarui OLED tiap 100 milidetik (10 kali
   per detik). OLED menampilkan besar getaran besar di tengah, ambang yang
   dipakai, dan status: AMAN atau ALARM!.
4. Alarm memakai histeresis supaya tidak bergetar on-off di sekitar ambang:
   alarm NYALA saat getaran mencapai 0,50 g, dan baru MATI setelah getaran
   turun sampai 0,30 g.
5. Kalau ADXL345 atau OLED tidak menjawab di alamat I2C-nya, sketch
   berhenti di setup dan mencetak pesan kesalahan ke Serial Monitor — cek
   kabel SDA/SCL dan alamatnya.

## Konfigurasi

- `PIN_SDA` (21) / `PIN_SCL` (22) — pin bus I2C ESP32.
- `PIN_BUZZER` (25) / `PIN_LED_MERAH` (26) — pin output alarm, aktif HIGH.
- `ALAMAT_ADXL345` (0x53) / `ALAMAT_OLED` (0x3C) — alamat I2C kedua modul.
- `AMBANG_GETARAN_NYALA_G` (0,50) / `AMBANG_GETARAN_MATI_G` (0,30) —
  ambang alarm nyala dan mati (histeresis).
- `INTERVAL_BACA_MS` (100) — seberapa sering sensor dibaca dan OLED
  diperbarui (10 kali per detik).
- `RENTANG_ADXL345` (+-16 g) — rentang ukur sensor; turunkan ke +-2 g
  kalau mengukur getaran yang sangat halus.

## Library yang dibutuhkan

| Library | Versi | Keterangan |
|---|---|---|
| Adafruit ADXL345 | 1.3.4 | Driver sensor ADXL345 |
| Adafruit Unified Sensor | 1.1.15 | Antarmuka sensor Adafruit |
| Adafruit BusIO | 1.17.4 | Dependensi bus I2C/SPI Adafruit |
| Adafruit GFX Library | 1.13.0 | Grafis dasar untuk OLED |
| Adafruit SSD1306 | 2.5.17 | Driver OLED 128x64 I2C |

Library di atas juga tersedia sebagai ZIP di folder [`libraries/`](libraries/)
— install lewat Arduino IDE: Sketch → Include Library → Add .ZIP Library.

## Compile

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 DetektorGetaranMesinAdxl345
```

Terverifikasi 28 Nov 2026: sketch 331.857 byte (25% flash),
RAM 24.800 byte (7%), ESP32 core 4.0.0.

## Lisensi

MIT — lihat [LICENSE](LICENSE).
