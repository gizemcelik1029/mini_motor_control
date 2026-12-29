#include <Arduino.h>

// DÜZ GİTME TESTİ (~2 metre)
// Amaç: İki tekerlek aynı hızda mı? Robot sağa/sola kayıyor mu?
// Donanım: Arduino UNO + Tek L298N + 4x1.5V (6V) AA Pil + 2x Sarı TT DC Motor
//
// NASIL TEST EDİLİR:
//  1. Yere düz bir çizgi (bant) çek, robotu çizginin başına çizgiye bakacak şekilde koy.
//  2. RESET'e bas -> 5 sn geri sayım (L ışığı yanıp söner) -> robot düz gider.
//  3. Durduğunda çizgiden ne kadar saptığını ölç.
//     - SAĞA kaydıysa  -> sol teker daha hızlı -> SOL_AYAR = -10 yap (yetmezse -15, -20)
//     - SOLA kaydıysa  -> sağ teker daha hızlı -> SAG_AYAR = -10 yap
//  4. 2 metreden kısa/uzun gittiyse SURE_MS değerini artır/azalt.

const int ENA_L = 6, IN1_L = 4, IN2_L = 3; // Sol motor
const int ENB_R = 5, IN3_R = 8, IN4_R = 7; // Sağ motor

const bool SOL_TERS = false;
const bool SAG_TERS = false;

const int HIZ = 180;               // Temel hız (6V pil için güvenli)
const int SOL_AYAR = 0;            // Sol teker düzeltmesi (negatif = yavaşlat)
const int SAG_AYAR = 0;            // Sağ teker düzeltmesi (negatif = yavaşlat)
const unsigned long SURE_MS = 5500; // ~2 metre için tahmini süre (ölçerek ayarla)

void motor(int en, int in1, int in2, int hiz, bool ters) {
  if (ters) hiz = -hiz;
  hiz = constrain(hiz, -255, 255);
  digitalWrite(in1, (hiz > 0) ? HIGH : LOW);
  digitalWrite(in2, (hiz < 0) ? HIGH : LOW);
  analogWrite(en, abs(hiz));
}

void sur(int sol, int sag) {
  motor(ENA_L, IN1_L, IN2_L, sol, SOL_TERS);
  motor(ENB_R, IN3_R, IN4_R, sag, SAG_TERS);
}

void setup() {
  int pinler[] = {ENA_L, IN1_L, IN2_L, ENB_R, IN3_R, IN4_R, LED_BUILTIN};
  for (int p : pinler) pinMode(p, OUTPUT);
  sur(0, 0);

  // 5 saniye geri sayım
  for (int i = 0; i < 5; i++) {
    digitalWrite(LED_BUILTIN, HIGH); delay(500);
    digitalWrite(LED_BUILTIN, LOW);  delay(500);
  }

  int sol = HIZ + SOL_AYAR;
  int sag = HIZ + SAG_AYAR;

  // Yumuşak kalkış (pil voltajı çökmesin, ani kalkış yön bozmasın)
  for (int i = 1; i <= 10; i++) {
    sur(sol * i / 10, sag * i / 10);
    delay(50);
  }

  delay(SURE_MS);

  // Yumuşak duruş
  for (int i = 9; i >= 0; i--) {
    sur(sol * i / 10, sag * i / 10);
    delay(50);
  }
  sur(0, 0);
}

void loop() {
  // Test bitti: L ışığı yavaş yanıp söner. Tekrar için RESET.
  digitalWrite(LED_BUILTIN, HIGH); delay(1000);
  digitalWrite(LED_BUILTIN, LOW);  delay(1000);
}
