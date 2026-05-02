#include <Arduino.h>

#define RELAY_PIN D1  // Pin relay (aktif HIGH atau LOW tergantung modul relay)

// Ubah ke true jika modul relay kamu AKTIF LOW (kebanyakan modul relay murah)
#define RELAY_ACTIVE_LOW false

// Makro helper agar logika tidak terbalik
#define RELAY_ON  (RELAY_ACTIVE_LOW ? LOW : HIGH)
#define RELAY_OFF (RELAY_ACTIVE_LOW ? HIGH : LOW)

// Durasi pengujian (ms)
#define DURASI_BUKA   5000   // Solenoid terbuka 5 detik
#define DURASI_TUTUP  5000   // Solenoid tertutup 5 detik
#define JUMLAH_SIKLUS 5      // Berapa kali uji coba (0 = tak terbatas)

int siklusKe = 0;

void bukaKatup() {
  digitalWrite(RELAY_PIN, RELAY_ON);
  Serial.println(">> Solenoid BUKA (relay ON)");
}

void tutupKatup() {
  digitalWrite(RELAY_PIN, RELAY_OFF);
  Serial.println(">> Solenoid TUTUP (relay OFF)");
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  tutupKatup();  // Pastikan solenoid mati saat start

  Serial.println("=== UJI COBA SOLENOID VALVE ===");
  Serial.printf("Durasi buka : %d ms\n", DURASI_BUKA);
  Serial.printf("Durasi tutup: %d ms\n", DURASI_TUTUP);
  Serial.printf("Jumlah siklus: %s\n", JUMLAH_SIKLUS == 0 ? "Tak terbatas" : String(JUMLAH_SIKLUS).c_str());
  Serial.println("================================\n");
  delay(2000);  // Jeda sebelum mulai
}

void loop() {
  // Cek batas siklus
  if (JUMLAH_SIKLUS > 0 && siklusKe >= JUMLAH_SIKLUS) {
    tutupKatup();
    Serial.println("Pengujian selesai.");
    while (true) delay(1000);  // Berhenti
  }

  siklusKe++;
  Serial.printf("--- Siklus ke-%d ---\n", siklusKe);

  // Buka katup
  bukaKatup();
  delay(DURASI_BUKA);

  // Tutup katup
  tutupKatup();
  delay(DURASI_TUTUP);
}