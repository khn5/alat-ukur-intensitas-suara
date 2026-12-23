#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>

// Inisialisasi LCD 16x2 I2C (Deteksi otomatis alamat 0x27 / 0x3F)
hd44780_I2Cexp lcd;

// --- KONFIGURASI PIN & KALIBRASI ---
const int MIC_PIN = 34;
const int SAMPLE_WINDOW = 50; // Window sampling 50 ms (Mode FAST)

// Ubah angka ini jika pembacaan masih selisih dengan Sound Level Meter standar
// Contoh: Jika SLM terbaca 65.0 dBA dan alatmu 60.0 dBA, ubah menjadi 43.0
const float CALIBRATION_OFFSET = 38.0; 

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // SDA = GPIO 21, SCL = GPIO 22

  int status = lcd.begin(16, 2);
  if (status) {
    Serial.println("LCD I2C tidak terdeteksi. Periksa kabel SDA, SCL, dan daya!");
    while (1);
  }

  lcd.backlight();

  // Tampilan awal saat sakelar dinyalakan
  lcd.setCursor(0, 0);
  lcd.print(" SMART  SENSOR  ");
  lcd.setCursor(0, 1);
  lcd.print("  SOUND  METER  ");
  delay(2000);
  lcd.clear();

  // Elemen statis baris 1 (Range & Mode respons)
  lcd.setCursor(0, 0);
  lcd.print("30   FAST    130");
}

void loop() {
  unsigned long startMillis = millis();
  unsigned int signalMax = 0;
  unsigned int signalMin = 4095;

  // Sampling sinyal gelombang suara selama 50 ms
  while (millis() - startMillis < SAMPLE_WINDOW) {
    int rawValue = analogRead(MIC_PIN);
    if (rawValue > signalMax) signalMax = rawValue;
    if (rawValue < signalMin) signalMin = rawValue;
  }

  // Konversi nilai ADC Peak-to-Peak ke Tegangan (Volt)
  unsigned int peakToPeak = signalMax - signalMin;
  float volts = (peakToPeak * 3.3) / 4095.0;
  if (volts < 0.002) volts = 0.002;

  // Konversi Tegangan ke Taraf Intensitas (dBA)
  float db = 33.0 * log10(volts / 0.2) + CALIBRATION_OFFSET;

  // Batasi rentang tampilan agar sesuai spesifikasi SLM (30 - 130 dBA)
  if (db < 30.0) db = 30.0;
  if (db > 130.0) db = 130.0;

  // Cetak ke Serial Monitor (berguna saat proses kalibrasi dengan laptop)
  Serial.print("Vpp: ");
  Serial.print(volts, 3);
  Serial.print(" V | TI: ");
  Serial.print(db, 1);
  Serial.println(" dBA");

  // Tampilkan nilai real-time di Baris 2 LCD
  lcd.setCursor(0, 1);
  lcd.print("    "); // 4 spasi margin kiri

  if (db < 100.0) {
    lcd.print(" "); // Menjaga posisi angka tetap rata kanan
  }

  lcd.print(db, 1);
  lcd.print(" dBA   ");

  delay(150);
}
