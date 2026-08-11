#include "arduino_secrets.h"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Konfigurasi Layar OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Konfigurasi Pin Sensor Suara
const int MIC_PIN = 34;             // Pin Analog ESP32
const int SAMPLE_WINDOW = 50;       // Jendela waktu sampling dalam milidetik (50ms)

// Variabel Moving Average Filter (Penghalus Angka)
const int NUM_READINGS = 10;
float readings[NUM_READINGS];
int readIndex = 0;
float total = 0;
float averageDB = 0;

void setup() {
  Serial.begin(115200);

  // Inisialisasi I2C (SDA = GPIO 21, SCL = GPIO 22)
  Wire.begin(21, 22);

  // Inisialisasi OLED (Alamat I2C umum: 0x3C)
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("Gagal menemukan Layar OLED SSD1306!"));
    for(;;); // Hentikan program jika OLED tidak terdeteksi
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Inisialisasi array penampung smoothing
  for (int i = 0; i < NUM_READINGS; i++) {
    readings[i] = 0;
  }
}

void loop() {
  unsigned long startMillis = millis();
  unsigned int signalMax = 0;
  unsigned int signalMin = 4095; // ADC ESP32 adalah 12-bit (0 - 4095)

  // 1. Sampling Sinyal Gelombang Suara (Peak-to-Peak)
  while (millis() - startMillis < SAMPLE_WINDOW) {
    int sample = analogRead(MIC_PIN);
    if (sample < 4095) { 
      if (sample > signalMax) {
        signalMax = sample; // Mencari titik tertinggi gelombang
      }
      if (sample < signalMin) {
        signalMin = sample; // Mencari titik terendah gelombang
      }
    }
  }

  // 2. Hitung Amplitudo Tegangan (Peak-to-Peak Voltage)
  unsigned int peakToPeak = signalMax - signalMin;
  float volts = (peakToPeak * 3.3) / 4095.0; // Konversi nilai ADC ke Volt

  // 3. Konversi Tegangan ke Desibel (dB)
  // Catatan: Nilai offset (+15.0) adalah estimasi awal.
  // Sesuaikan nilai offset ini saat kalibrasi dengan Sound Level Meter lab.
  float db = 20 * log10(volts / 0.002) + 15.0; 
  if (db < 30.0) db = 30.0; // Batas minimal kebisingan ruangan hening

  // 4. Proses Moving Average Filter
  total = total - readings[readIndex];
  readings[readIndex] = db;
  total = total + readings[readIndex];
  readIndex = (readIndex + 1) % NUM_READINGS;
  averageDB = total / NUM_READINGS;

  // 5. Output ke Serial Monitor (Bisa dibuka di Serial Plotter untuk grafik)
  Serial.print("Vpp: ");
  Serial.print(volts);
  Serial.print(" V | Intensitas: ");
  Serial.print(averageDB);
  Serial.println(" dB");

  // 6. Tampilkan ke Layar OLED
  display.clearDisplay();

  // Judul
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("PENGUKUR SUARA ESP32");
  display.drawLine(0, 11, 128, 11, SSD1306_WHITE);

  // Angka Desibel Utama
  display.setTextSize(2);
  display.setCursor(10, 22);
  display.print(averageDB, 1);
  display.setTextSize(1);
  display.print(" dB");

  // Graphic Progress Bar (Visualisasi Intensitas)
  int barWidth = map(averageDB, 30, 100, 0, 128);
  barWidth = constrain(barWidth, 0, 128);
  display.drawRect(0, 50, 128, 12, SSD1306_WHITE);
  display.fillRect(0, 50, barWidth, 12, SSD1306_WHITE);

  display.display();
}