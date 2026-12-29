#include <Arduino.h>

// TEKNOFEST Hazırlık - Kablosuz / Kısa Kablo İçin Hazır Yön Test Kodu
// Donanım: Arduino UNO + Tek L298N + 4x1.5V (6V) AA Pil + 2x Sarı TT DC Motor
//
// Kablo Renk & Pin Tablosu (L298N -> Arduino UNO):
//   ENA (Yeşil)      -> D6 (PWM)
//   IN1 (Beyaz)      -> D4
//   IN2 (Mor)        -> D3
//   IN3 (Kahverengi) -> D8
//   IN4 (Kırmızı)    -> D7
//   ENB (Sarı)       -> D5 (PWM)

const int ENA_L = 6, IN1_L = 4, IN2_L = 3; // Sol motor (MotorA / OUT1-OUT2)
const int ENB_R = 5, IN3_R = 8, IN4_R = 7; // Sağ motor (MotorB / OUT3-OUT4)

// Motor kabloları klemenslerde simetrik bağlandığı için ikisi de false.
// (Tekerlek ters dönerse ilgili satırı true <-> false yapın.)
const bool SOL_TERS = false;
const bool SAG_TERS = false;

// 4x1.5V (6V) pille voltaj çökmesini (Arduino reset) önlemek için dengeli hız (180)
const int HIZ_ILERI = 180;
const int HIZ_DONUS = 180;

// Teker düzeltmesi (trim): düz giderken hafif kayma varsa ayarla.
//   SAĞA kayıyorsa -> SOL_AYAR = -5 (yetmezse -10)
//   SOLA kayıyorsa -> SAG_AYAR = -5 (yetmezse -10)
const int SOL_AYAR = 0;
const int SAG_AYAR = 0;

// Ayarı hızın yönüne göre uygular (ileri/geri iki yönde de çalışır)
int ayarla(int hiz, int ayar) {
  if (hiz > 0) return hiz + ayar;
  if (hiz < 0) return hiz - ayar;
  return 0;
}

void motor(int en, int in1, int in2, int hiz, bool ters) {
  if (ters) hiz = -hiz;
  hiz = constrain(hiz, -255, 255);
  digitalWrite(in1, (hiz > 0) ? HIGH : LOW);
  digitalWrite(in2, (hiz < 0) ? HIGH : LOW);
  analogWrite(en, abs(hiz));
}

void sur(int sol, int sag) {
  motor(ENA_L, IN1_L, IN2_L, ayarla(sol, SOL_AYAR), SOL_TERS);
  motor(ENB_R, IN3_R, IN4_R, ayarla(sag, SAG_AYAR), SAG_TERS);
}

// Kademeli (soft-start) kalkış: iki motor aynı anda tam gaz çekince
// pil voltajının çöküp Arduino'yu resetlemesini önler.
void yumusakSur(int hedefSol, int hedefSag) {
  for (int i = 4; i <= 10; i++) {
    sur((hedefSol * i) / 10, (hedefSag * i) / 10);
    delay(40);
  }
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

  // Robotu yere koymak / USB'yi çıkarmak için 5 saniye geri sayım (L ışığı yanıp söner)
  geriSayim(5);

  // --- HAZIR HAREKET ROTASI (1 KEZ ÇALIŞIR VE DURUR) ---

  // 1. Düz ileri
  yumusakSur(HIZ_ILERI, HIZ_ILERI);
  delay(2500);
  dur(800);

  // 2. Sağa dön
  yumusakSur(HIZ_DONUS, -HIZ_DONUS);
  delay(900);
  dur(800);

  // 3. Düz ileri
  yumusakSur(HIZ_ILERI, HIZ_ILERI);
  delay(2000);
  dur(800);

  // 4. Sola dön
  yumusakSur(-HIZ_DONUS, HIZ_DONUS);
  delay(900);
  dur(800);

  // 5. Düz geri
  yumusakSur(-HIZ_ILERI, -HIZ_ILERI);
  delay(2000);

  // Görev bitti -> tamamen dur (tekrar çalıştırmak için Arduino RESET tuşuna basın)
  sur(0, 0);
}

void loop() {
  // Görev tamamlandığında durur ve L ışığını yavaşça yakıp söndürür
  digitalWrite(LED_BUILTIN, HIGH);
  delay(1000);
  digitalWrite(LED_BUILTIN, LOW);
  delay(1000);
}
