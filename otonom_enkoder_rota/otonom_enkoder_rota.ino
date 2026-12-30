#include <Arduino.h>

// TEKNOFEST Hazırlık - Enkoderli Hazır Rota Kodu (Parazit Filtreli Polling Sürümü)
// Donanım: Arduino UNO + Tek L298N + 4x1.5V (6V) AA Pil + 2x Sarı TT Motor + 2x 3-pin Optik Enkoder
//
// Motor Pin Tablosu (L298N -> Arduino UNO):
//   ENA (Yeşil)      -> D6 (PWM)
//   IN1 (Beyaz)      -> D4
//   IN2 (Mor)        -> D3
//   IN3 (Kahverengi) -> D8
//   IN4 (Kırmızı)    -> D7
//   ENB (Sarı)       -> D5 (PWM)
//
// Enkoder Pinleri (3 pinli optik yarık sensör: VCC, OUT, GND):
//   VCC -> Arduino 5V
//   GND -> Arduino GND
//   Sol enkoder OUT -> D2
//   Sağ enkoder OUT -> D12
//
// Okuma Yöntemi (enkoderli_duz.ino ile doğrulanmış):
//   Donanım kesmesi kullanılmaz; her iki pin 1 ms arayla okunur ve
//   ardışık 3 okumada (3 ms) kararlı kalan değişimler gerçek tik sayılır.
//   Bu sayede motor EMI parazitleri tamamen elenir.

const int ENA_L = 6, IN1_L = 4, IN2_L = 3; // Sol motor
const int ENB_R = 5, IN3_R = 8, IN4_R = 7; // Sağ motor

const int ENC_SOL = 2;   // Sol enkoder OUT -> D2
const int ENC_SAG = 12;  // Sağ enkoder OUT -> D12

const bool SOL_TERS = false;
const bool SAG_TERS = false;

// Hız, trim ve yumuşak dönüş ayarları
const int HIZ = 150;
const int SOL_AYAR = -4;                  // Hafif sağa kaymayı düzeltmek için -2 -> -4
const int DONUS_HIZ = 165;                // Dönüşte dış teker hızı
const int IC_TEKER = 0;                   // 0 = iç teker durur (yumuşak pivot dönüş; kavis istersen 50 yap)
const unsigned long DONUS_SURESI = 1100;  // ~90° dönüş süresi (azsa 1300, fazlaysa 900)

// Enkoder hız eşitleme ayarları (her 100 ms pencerede)
const int KP = 1;                         // Yumuşak düzeltme
const int MAX_DUZELTME = 10;              // Sadece izlemek için 0 yapabilirsin
const unsigned long ORNEK_MS = 100;       // 100 ms anlık hız penceresi (hata birikmez)
const int KARARLI_ADET = 3;               // 3 ms boyunca aynı seviyedeyse gerçek tik say

int mevcutSol = 0;
int mevcutSag = 0;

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

// Kademeli hızlanma ve yavaşlama (rampa):
// Ani kalkış/duruşları ve 6V pilde voltaj çökmesini önler.
void rampa(int hedefSol, int hedefSag) {
  const int adim = 10;
  int basSol = mevcutSol;
  int basSag = mevcutSag;
  for (int i = 1; i <= adim; i++) {
    mevcutSol = basSol + (hedefSol - basSol) * i / adim;
    mevcutSag = basSag + (hedefSag - basSag) * i / adim;
    sur(mevcutSol, mevcutSag);
    delay(30);
  }
}

void dur(unsigned long bekleMs) {
  rampa(0, 0);
  delay(bekleMs);
}

// Parazit filtreli enkoderle düz gitme (ileri: yon = +1, geri: yon = -1)
void duzGitEnkoder(int yon, unsigned long sureMs) {
  int solBaz = HIZ + SOL_AYAR;
  int sagBaz = HIZ;

  rampa(yon * solBaz, yon * sagBaz);

  bool solDurum = (digitalRead(ENC_SOL) == HIGH);
  bool sagDurum = (digitalRead(ENC_SAG) == HIGH);
  int solSayac = 0, sagSayac = 0;
  unsigned long solTik = 0, sagTik = 0;

  int duzeltme = 0;
  unsigned long bas = millis();
  unsigned long sonYaz = millis();

  while (millis() - bas < sureMs) {
    // 1 ms arayla kararlı okuma (motor parazitlerini tamamen eler)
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

    // Her 100 ms'de anlık hızları karşılaştır ve düzelt
    if (millis() - sonYaz >= ORNEK_MS) {
      sonYaz = millis();

      long fark = (long)solTik - (long)sagTik;
      if (solTik > 0 && sagTik > 0 && MAX_DUZELTME > 0) {
        duzeltme = (int)constrain(duzeltme + fark * KP, (long)-MAX_DUZELTME, (long)MAX_DUZELTME);
      } else if (MAX_DUZELTME == 0) {
        duzeltme = 0;
      }

      int solHiz = constrain(solBaz - duzeltme, 80, 220);
      int sagHiz = constrain(sagBaz + duzeltme, 80, 220);
      mevcutSol = yon * solHiz;
      mevcutSag = yon * sagHiz;
      sur(mevcutSol, mevcutSag);

      Serial.print("Sol:"); Serial.print(solTik);
      Serial.print(" Sag:"); Serial.print(sagTik);
      Serial.print(" Duz:"); Serial.println(duzeltme);

      solTik = 0;
      sagTik = 0;
    }

    delay(1);
  }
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
  Serial.begin(115200);

  int pinler[] = {ENA_L, IN1_L, IN2_L, ENB_R, IN3_R, IN4_R, LED_BUILTIN};
  for (int p : pinler) pinMode(p, OUTPUT);
  sur(0, 0);

  pinMode(ENC_SOL, INPUT_PULLUP);
  pinMode(ENC_SAG, INPUT_PULLUP);

  // Robotu yere koymak / USB'yi çıkarmak için 5 saniye geri sayım (L ışığı yanıp söner)
  geriSayim(5);

  // --- ENKODERLİ HAZIR ROTA (1 KEZ ÇALIŞIR VE DURUR) ---

  // 1. Enkoderle düz ileri (~4 sn)
  duzGitEnkoder(1, 4000);
  dur(500);

  // 2. Sağa yumuşak dönüş (~1.1 sn, sol 165 / sağ 0)
  rampa(DONUS_HIZ, IC_TEKER);
  delay(DONUS_SURESI);
  dur(500);

  // 3. Enkoderle düz ileri (~2.5 sn)
  duzGitEnkoder(1, 2500);
  dur(500);

  // 4. Sola yumuşak dönüş (~1.1 sn, sol 0 / sağ 165)
  rampa(IC_TEKER, DONUS_HIZ);
  delay(DONUS_SURESI);
  dur(500);

  // 5. Enkoderle düz geri (~2 sn)
  duzGitEnkoder(-1, 2000);
  dur(0);
}

void loop() {
  // Görev bitti -> L ışığı yavaşça yanıp söner (tekrar için RESET)
  digitalWrite(LED_BUILTIN, HIGH);
  delay(1000);
  digitalWrite(LED_BUILTIN, LOW);
  delay(1000);
}
