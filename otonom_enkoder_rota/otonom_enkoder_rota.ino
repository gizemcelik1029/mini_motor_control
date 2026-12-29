#include <Arduino.h>

// TEKNOFEST Hazırlık - Enkoder Destekli Düz Gidiş & Yumuşak Dönüş Kodu
// Donanım: Arduino UNO + Tek L298N + 4x1.5V (6V) AA Pil + 2x Sarı TT Motor + 2x LM393 Enkoder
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
//   Sol enkoder OUT -> D2  (donanım kesmesi INT0)
//   Sağ enkoder OUT -> D12 (pin değişim kesmesi PCINT4)
//   (Ters bağladıysanız aşağıdaki iki sayıyı yer değiştirin!)

const int ENA_L = 6, IN1_L = 4, IN2_L = 3; // Sol motor
const int ENB_R = 5, IN3_R = 8, IN4_R = 7; // Sağ motor

const int ENC_SOL_PIN = 2;   // Sol teker enkoderi
const int ENC_SAG_PIN = 12;  // Sağ teker enkoderi

const bool SOL_TERS = false;
const bool SAG_TERS = false;

// Hız ve dönüş ayarları (arkadaşların çalışan hızı: 150)
const int HIZ = 150;
const int IC_TEKER = 105;                 // Yumuşak kavisli dönüşte iç teker hızı
const unsigned long DONUS_SURESI = 1500;  // ~90° yumuşak kavisli dönüş süresi

// Enkoder düzeltme katsayısı (P kontrol):
// İki teker arasındaki toplam tur farkını sıfırlamak için kullanılır.
// Yavaş tepki verirse 3-4 yap, robot sağa-sola sallanırsa 1 yap.
const int KP = 2;
const int MAX_DUZELTME = 45;  // PWM en fazla bu kadar artırılır/azaltılır

// Kesme içinde güncellenen enkoder sayaçları
volatile unsigned long solTik = 0;
volatile unsigned long sagTik = 0;
volatile bool sonD12 = false;

int mevcutSol = 0;
int mevcutSag = 0;

// D2 (INT0) kesmesi: sadece LOW -> HIGH (yükselen kenar) sayar
void solEnkoderISR() {
  solTik++;
}

// D12 (PCINT4 / Port B, bit 4) kesmesi: sadece LOW -> HIGH (yükselen kenar) sayar
ISR(PCINT0_vect) {
  bool simdi = (digitalRead(ENC_SAG_PIN) == HIGH);
  if (simdi && !sonD12) {
    sagTik++;
  }
  sonD12 = simdi;
}

void enkoderSifirla() {
  noInterrupts();
  solTik = 0;
  sagTik = 0;
  interrupts();
}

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

// Enkoderle sağ ve sol tekeri eşitleyerek düz gitme
// yon: +1 = ileri, -1 = geri
void duzGitEnkoder(int yon, unsigned long sureMs) {
  enkoderSifirla();
  rampa(yon * HIZ, yon * HIZ);

  unsigned long baslangic = millis();
  while (millis() - baslangic < sureMs) {
    noInterrupts();
    unsigned long s = solTik;
    unsigned long g = sagTik;
    interrupts();

    // Sol öndeyse (+) sol yavaşlar, sağ hızlanır; sağ öndeyse (-) tersi
    long fark = (long)s - (long)g;
    int duzeltme = constrain((int)(fark * KP), -MAX_DUZELTME, MAX_DUZELTME);

    int solPwm = constrain(HIZ - duzeltme, 70, 230);
    int sagPwm = constrain(HIZ + duzeltme, 70, 230);

    mevcutSol = yon * solPwm;
    mevcutSag = yon * sagPwm;
    sur(mevcutSol, mevcutSag);

    // USB bağlıyken Seri Monitör'de (115200) tik sayılarını ve ham D2/D12 durumunu kontrol edebilirsiniz
    Serial.print("Sol:"); Serial.print(s);
    Serial.print(" Sag:"); Serial.print(g);
    Serial.print(" (D2:"); Serial.print(digitalRead(ENC_SOL_PIN));
    Serial.print(" D12:"); Serial.print(digitalRead(ENC_SAG_PIN));
    Serial.print(") Duzeltme:"); Serial.println(duzeltme);

    delay(50);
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

  // Enkoder pinlerini giriş olarak ayarla
  pinMode(ENC_SOL_PIN, INPUT_PULLUP);
  pinMode(ENC_SAG_PIN, INPUT_PULLUP);
  sonD12 = (digitalRead(ENC_SAG_PIN) == HIGH);

  // D2 için donanım kesmesi (INT0)
  attachInterrupt(digitalPinToInterrupt(ENC_SOL_PIN), solEnkoderISR, RISING);

  // D12 için pin değişim kesmesi (PCINT4 / PCICR PCIE0)
  PCICR  |= (1 << PCIE0);
  PCMSK0 |= (1 << PCINT4);

  // Robotu yere koymak / USB'yi çıkarmak için 5 saniye geri sayım (L ışığı yanıp söner)
  geriSayim(5);

  // --- ENKODERLİ HAZIR ROTA (1 KEZ ÇALIŞIR VE DURUR) ---

  // 1. Enkoderle düz ileri (~4 sn)
  duzGitEnkoder(1, 4000);
  dur(500);

  // 2. Sağa yumuşak yay çiz (~1.5 sn)
  rampa(HIZ, IC_TEKER);
  delay(DONUS_SURESI);
  dur(500);

  // 3. Enkoderle düz ileri (~2.5 sn)
  duzGitEnkoder(1, 2500);
  dur(500);

  // 4. Sola yumuşak yay çiz (~1.5 sn)
  rampa(IC_TEKER, HIZ);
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
