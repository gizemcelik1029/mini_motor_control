#include <Arduino.h>

// TEKNOFEST Hazırlık - Enkoderli Düz Gidiş Kodu (Doğrulanmış Sürüm)
// Donanım: Arduino UNO + Tek L298N + 4x1.5V (6V) AA Pil + 2x Sarı TT Motor + 2x 3-pin Optik Enkoder
//
// Yöntem:
//   Her iki enkoder de (D2 ve D12) kesmesiz olarak 1 ms arayla okunur.
//   Bir seviye değişimi ardışık 3 okumada (3 ms) kararlı kalırsa gerçek tik sayılır.
//   Bu sayede motor EMI parazitleri tamamen elenir (testte Sol: 5-6, Sag: 5-6 tik/100ms).
//
// Enkoder Pinleri (3 pinli optik yarık sensör: VCC, OUT, GND):
//   VCC -> Arduino 5V
//   GND -> Arduino GND
//   Sol enkoder OUT -> D2
//   Sağ enkoder OUT -> D12

const int ENA_L = 6, IN1_L = 4, IN2_L = 3; // Sol motor
const int ENB_R = 5, IN3_R = 8, IN4_R = 7; // Sağ motor

const int ENC_SOL = 2;   // Sol enkoder OUT -> D2
const int ENC_SAG = 12;  // Sağ enkoder OUT -> D12

const int HIZ = 150;
const int SOL_AYAR = -2;
const unsigned long SURE_MS = 4000;

const int KP = 2;
const int MAX_DUZELTME = 0;   // Doğrulanan ayar: 0 (aktif kapalı çevrim düzeltme için 15 yapılabilir)
const unsigned long ORNEK_MS = 100;
const int KARARLI_ADET = 3;   // 3 ms boyunca aynı seviyedeyse gerçek tik say

void motor(int en, int in1, int in2, int hiz) {
  hiz = constrain(hiz, -255, 255);
  digitalWrite(in1, (hiz > 0) ? HIGH : LOW);
  digitalWrite(in2, (hiz < 0) ? HIGH : LOW);
  analogWrite(en, abs(hiz));
}

void sur(int sol, int sag) {
  motor(ENA_L, IN1_L, IN2_L, sol);
  motor(ENB_R, IN3_R, IN4_R, sag);
}

void setup() {
  Serial.begin(115200);
  int pinler[] = {ENA_L, IN1_L, IN2_L, ENB_R, IN3_R, IN4_R, LED_BUILTIN};
  for (int p : pinler) pinMode(p, OUTPUT);
  sur(0, 0);

  pinMode(ENC_SOL, INPUT_PULLUP);
  pinMode(ENC_SAG, INPUT_PULLUP);

  // 5 sn geri sayım
  for (int i = 0; i < 5; i++) {
    digitalWrite(LED_BUILTIN, HIGH); delay(500);
    digitalWrite(LED_BUILTIN, LOW);  delay(500);
  }

  // Yumuşak kalkış
  int solBaz = HIZ + SOL_AYAR;
  for (int i = 1; i <= 10; i++) {
    sur(solBaz * i / 10, HIZ * i / 10);
    delay(30);
  }

  bool solDurum = (digitalRead(ENC_SOL) == HIGH);
  bool sagDurum = (digitalRead(ENC_SAG) == HIGH);
  int solSayac = 0, sagSayac = 0;
  unsigned long solTik = 0, sagTik = 0;

  int duzeltme = 0;
  unsigned long bas = millis();
  unsigned long sonYaz = millis();

  while (millis() - bas < SURE_MS) {
    // 1 ms arayla kararlı okuma (parazitleri tamamen eler)
    bool solOku = (digitalRead(ENC_SOL) == HIGH);
    if (solOku != solDurum) {
      solSayac++;
      if (solSayac >= KARARLI_ADET) {
        solDurum = solOku;
        solSayac = 0;
        if (solDurum) solTik++; // LOW -> HIGH geçişinde 1 tik
      }
    } else {
      solSayac = 0;
    }

    bool sagOku = (digitalRead(ENC_SAG) == HIGH);
    if (sagOku != sagDurum) {
      sagSayac++;
      if (sagSayac >= KARARLI_ADET) {
        sagDurum = sagOku;
        sagSayac = 0;
        if (sagDurum) sagTik++; // LOW -> HIGH geçişinde 1 tik
      }
    } else {
      sagSayac = 0;
    }

    // Her 100 ms'de hızları karşılaştır ve düzelt
    if (millis() - sonYaz >= ORNEK_MS) {
      sonYaz = millis();

      long fark = (long)solTik - (long)sagTik;
      if (solTik > 0 && sagTik > 0 && MAX_DUZELTME > 0) {
        duzeltme = (int)constrain(duzeltme + fark * KP, (long)-MAX_DUZELTME, (long)MAX_DUZELTME);
      } else if (MAX_DUZELTME == 0) {
        duzeltme = 0;
      }

      int solPwm = constrain(solBaz - duzeltme, 80, 220);
      int sagPwm = constrain(HIZ + duzeltme, 80, 220);
      sur(solPwm, sagPwm);

      Serial.print("Sol:"); Serial.print(solTik);
      Serial.print(" Sag:"); Serial.print(sagTik);
      Serial.print(" Duz:"); Serial.println(duzeltme);

      solTik = 0;
      sagTik = 0;
    }

    delay(1);
  }

  // Yumuşak duruş
  for (int i = 9; i >= 0; i--) {
    sur(solBaz * i / 10, HIZ * i / 10);
    delay(30);
  }
  sur(0, 0);
}

void loop() {
  digitalWrite(LED_BUILTIN, HIGH); delay(1000);
  digitalWrite(LED_BUILTIN, LOW);  delay(1000);
}
