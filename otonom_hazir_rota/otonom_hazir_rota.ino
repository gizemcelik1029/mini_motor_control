#include <Arduino.h>

// TEKNOFEST Hazırlık - Kablosuz / Kısa Kablo İçin Hazır Yön Test Kodu
// Donanım: Arduino UNO + Tek L298N + 2x Sarı TT DC Motor
//
// Kablo Renk & Pin Tablosu (L298N -> Arduino UNO):
//   ENA (Yeşil / الأخضر)       -> D6 (PWM)
//   IN1 (Beyaz / الأبيض)       -> D4
//   IN2 (Mor / البنفسجي)       -> D3
//   IN3 (Kahverengi / البني)   -> D8
//   IN4 (Kırmızı / الأحمر)     -> D7
//   ENB (Sarı / الأصفر)        -> D5 (PWM)

const int ENA_L = 6, IN1_L = 4, IN2_L = 3; // Sol motor (MotorA / OUT1-OUT2)
const int ENB_R = 5, IN3_R = 8, IN4_R = 7; // Sağ motor (MotorB / OUT3-OUT4)

// Tekerlek yön ayarı: Bir tekerlek ileri yerine geri dönerse
// sadece ilgili satırı true <-> false yapın (kablo sökmeye gerek yok).
const bool SOL_TERS = true;
const bool SAG_TERS = false;

// Hız ayarları (0..255) - 4x1.5V (6V) pil ve L298N (~2V düşüş) ile motorlara
// ~3.5-4V ulaştığı için maksimum tork/güç olan 255 seçildi.
const int HIZ_ILERI = 255;
const int HIZ_DONUS = 255;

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

void dur(unsigned long sureMs) {
  sur(0, 0);
  delay(sureMs);
}

void geriSayim(int saniye) {
  for (int i = 0; i < saniye; i++) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(500);
    digitalWrite(LED_BUILTIN, LOW);
    delay(500);
  }
}

void setup() {
  int pinler[] = {ENA_L, IN1_L, IN2_L, ENB_R, IN3_R, IN4_R, LED_BUILTIN};
  for (int p : pinler) pinMode(p, OUTPUT);
  sur(0, 0);

  // Robotu yere koymak / USB'yi çıkarmak için 5 saniye geri sayım (LED yanıp söner)
  geriSayim(5);

  // --- HAZIR HAREKET ROTASI (1 KEZ ÇALIŞIR VE DURUR) ---

  // 1. Düz ileri
  sur(HIZ_ILERI, HIZ_ILERI);
  delay(2500);
  dur(800);

  // 2. Sağa dön
  sur(HIZ_DONUS, -HIZ_DONUS);
  delay(900);
  dur(800);

  // 3. Düz ileri
  sur(HIZ_ILERI, HIZ_ILERI);
  delay(2000);
  dur(800);

  // 4. Sola dön
  sur(-HIZ_DONUS, HIZ_DONUS);
  delay(900);
  dur(800);

  // 5. Düz geri
  sur(-HIZ_ILERI, -HIZ_ILERI);
  delay(2000);

  // Görev bitti -> tamamen dur (tekrar çalıştırmak için Arduino RESET tuşuna basın)
  sur(0, 0);
}

void loop() {
  // Görev tamamlandığında durur ve LED'i yavaşça yakıp söndürür
  digitalWrite(LED_BUILTIN, HIGH);
  delay(1000);
  digitalWrite(LED_BUILTIN, LOW);
  delay(1000);
}
