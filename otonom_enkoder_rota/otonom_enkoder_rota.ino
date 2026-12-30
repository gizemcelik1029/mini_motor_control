#include <Arduino.h>

// TEKNOFEST Hazırlık - Enkoderli Hazır Rota Kodu (Tek Teker Pivot 90° Dönüşlü)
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

// Hız ve temel denge ayarları
const int HIZ = 150;
const int SOL_AYAR = -8;                  // Düz gidişte sağa kaymayı dengeler

// İki teker zıt yönlü (yerinde) enkoderli 90° dönüş ayarları:
//   Sağa dönüş -> Sol +DONUS_HIZ, sağ -DONUS_HIZ (ortalama tik sayılır)
//   Sola dönüş -> Sol -DONUS_HIZ, sağ +DONUS_HIZ (ortalama tik sayılır)
// Hesap: Tekerlek çapı ~6.4 cm (20 delik -> 1 tik ~1 cm).
//   İki teker zıt yöne döndüğünde her teker ~10.6 cm gider -> ~11 tik!
const int DONUS_HIZ = 180;                // 6V pilde rahat dönen hız (rampa ile yumuşak kalkar)
const int DONUS_TIK = 11;                 // 90°'den azsa artır (13-15), fazlaysa azalt (8-9)
const unsigned long MAX_DONUS_MS = 3500;  // Güvenlik zaman aşımı (takılırsa sonsuza dek dönmesin)

// Enkoder düz gidiş hız eşitleme ayarları (her 100 ms pencerede)
const int KP = 1;                         // Yumuşak düzeltme
const int MAX_DUZELTME = 15;              // Sadece izlemek için 0 yapabilirsin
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

// 1 ms arayla parazit filtreli okuma yardımcısı
bool kararliTik(int pin, bool &durum, int &sayac) {
  bool oku = (digitalRead(pin) == HIGH);
  if (oku != durum) {
    sayac++;
    if (sayac >= KARARLI_ADET) {
      durum = oku;
      sayac = 0;
      if (durum) return true; // LOW -> HIGH geçişinde 1 tik
    }
  } else {
    sayac = 0;
  }
  return false;
}

// Enkoderle düz gitme (ileri: yon = +1, geri: yon = -1)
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
    if (kararliTik(ENC_SOL, solDurum, solSayac)) solTik++;
    if (kararliTik(ENC_SAG, sagDurum, sagSayac)) sagTik++;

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

      Serial.print("DUZ -> Sol:"); Serial.print(solTik);
      Serial.print(" Sag:"); Serial.print(sagTik);
      Serial.print(" Duz:"); Serial.println(duzeltme);

      solTik = 0;
      sagTik = 0;
    }

    delay(1);
  }
}

// İki teker zıt yöne dönerek enkoder tik sayarak ~90° döner
// yon: +1 = sağa (sol +DONUS_HIZ, sağ -DONUS_HIZ)
//      -1 = sola (sol -DONUS_HIZ, sağ +DONUS_HIZ)
void donPivotEnkoder(int yon, int hedefTik) {
  bool solDurum = (digitalRead(ENC_SOL) == HIGH);
  bool sagDurum = (digitalRead(ENC_SAG) == HIGH);
  int solSayac = 0, sagSayac = 0;
  unsigned long solTik = 0, sagTik = 0;

  int hedefSol = yon * DONUS_HIZ;
  int hedefSag = -yon * DONUS_HIZ;

  unsigned long bas = millis();
  unsigned long sonYaz = millis();

  // Yumuşak kalkış sırasında da iki tekeri sayıyoruz (açı kaçmasın)
  while (millis() - bas < MAX_DONUS_MS) {
    unsigned long gecen = millis() - bas;
    int anlikSol = (gecen < 200) ? (int)((long)hedefSol * gecen / 200) : hedefSol;
    int anlikSag = (gecen < 200) ? (int)((long)hedefSag * gecen / 200) : hedefSag;

    mevcutSol = anlikSol;
    mevcutSag = anlikSag;
    sur(mevcutSol, mevcutSag);

    if (kararliTik(ENC_SOL, solDurum, solSayac)) solTik++;
    if (kararliTik(ENC_SAG, sagDurum, sagSayac)) sagTik++;

    unsigned long ortTik = (solTik + sagTik) / 2;

    if (millis() - sonYaz >= 100) {
      sonYaz = millis();
      Serial.print(yon > 0 ? "SAG DONUS -> Sol:" : "SOL DONUS -> Sol:");
      Serial.print(solTik);
      Serial.print(" Sag:"); Serial.print(sagTik);
      Serial.print(" Ort:"); Serial.println(ortTik);
    }

    if (ortTik >= (unsigned long)hedefTik) {
      break;
    }

    delay(1);
  }

  Serial.print(yon > 0 ? "SAG BITTI -> Sol:" : "SOL BITTI -> Sol:");
  Serial.print(solTik);
  Serial.print(" Sag:"); Serial.println(sagTik);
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

  // 2. Sağa 90° pivot dönüş (sağ teker TAM DURUR, sol teker döner)
  donPivotEnkoder(1, DONUS_TIK);
  dur(500);

  // 3. Enkoderle düz ileri (~2.5 sn)
  duzGitEnkoder(1, 2500);
  dur(500);

  // 4. Sola 90° pivot dönüş (sol teker TAM DURUR, sağ teker döner)
  donPivotEnkoder(-1, DONUS_TIK);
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
