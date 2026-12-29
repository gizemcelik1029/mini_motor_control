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

// Arkadaşların çalışan değerleri: hız 150, ileri 4000 ms.
// 4x1.5V (6V) pilde daha yumuşak ve dengeli çalışır.
const int HIZ = 150;
const int IC_TEKER = 105;                 // Yumuşak kavisli dönüşte iç teker hızı (sağ motor 80'de zorlandığı için artırıldı)
const unsigned long DONUS_SURESI = 1500;  // ~90° yumuşak kavisli dönüş süresi (azsa 1700, fazlaysa 1300)

// Teker düzeltmesi (trim): düz giderken hafif kayma varsa ayarla.
//   -3 ile hafif sola kaydığı için -2 yaptık.
//   Hâlâ sola kayarsa -> 0 yap.  Sağa kayarsa -> -4, -6, -10 diye küçült.
const int SOL_AYAR = -2;
const int SAG_AYAR = 0;

int mevcutSol = 0;
int mevcutSag = 0;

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

  // 1. Düz ileri (~2 metre, arkadaşların değeri: 4000 ms)
  rampa(HIZ, HIZ);
  delay(4000);
  dur(500);

  // 2. Sağa yumuşak yay çiz (yerinde dönmez)
  rampa(HIZ, IC_TEKER);
  delay(DONUS_SURESI);
  dur(500);

  // 3. Düz ileri
  rampa(HIZ, HIZ);
  delay(2500);
  dur(500);

  // 4. Sola yumuşak yay çiz
  rampa(IC_TEKER, HIZ);
  delay(DONUS_SURESI);
  dur(500);

  // 5. Düz geri
  rampa(-HIZ, -HIZ);
  delay(2000);

  // Görev bitti -> yumuşakça dur (tekrar çalıştırmak için Arduino RESET tuşuna basın)
  dur(0);
}

void loop() {
  // Görev tamamlandığında durur ve L ışığını yavaşça yakıp söndürür
  digitalWrite(LED_BUILTIN, HIGH);
  delay(1000);
  digitalWrite(LED_BUILTIN, LOW);
  delay(1000);
}
