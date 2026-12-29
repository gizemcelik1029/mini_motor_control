#include <Arduino.h>

// TEKNOFEST Otonom Forklift - Tek L298N Motor Sürücü Kontrol (ROS 2 Jazzy Uyumlu)
// Donanım: Arduino UNO + 1x L298N + 4x1.5V (6V) AA Pil (veya LM2596 8V) + 2x Sarı TT DC Motor
//
// L298N Ön Sıra Pinleri & Kablo Renkleri (Soldan Sağa):
//   ENA (Yeşil): D6 | IN1 (Beyaz): D4 | IN2 (Mor): D3
//   IN3 (Kahverengi): D8 | IN4 (Kırmızı): D7 | ENB (Sarı): D5
// MotorA (Sol Motor - OUT1/OUT2):
const int ENA_L = 6, IN1_L = 4, IN2_L = 3;
// MotorB (Sağ Motor - OUT3/OUT4):
const int ENB_R = 5, IN3_R = 8, IN4_R = 7;

// Güvenlik (Watchdog) zamanlayıcıları
unsigned long sonKomutZamani = 0;
unsigned long aktifGuvenlikSuresi = 0;
bool motorAktif = false;

const unsigned long ROS_WATCHDOG_MS = 600;      // ROS 2 akışı kesilirse 0.6 sn içinde dur
const unsigned long MANUEL_WATCHDOG_MS = 5000;  // Manuel testte 5 sn komut gelmezse dur

char tampon[32];
uint8_t tamponIndeks = 0;

void motor(int en, int in1, int in2, int hiz) { // hiz: -255..255
  hiz = constrain(hiz, -255, 255);
  digitalWrite(in1, (hiz > 0) ? HIGH : LOW);
  digitalWrite(in2, (hiz < 0) ? HIGH : LOW);
  analogWrite(en, abs(hiz));
}

void sur(int sol, int sag) {
  motor(ENA_L, IN1_L, IN2_L, sol);
  motor(ENB_R, IN3_R, IN4_R, sag);
  motorAktif = (sol != 0 || sag != 0);
}

void manuelKomutIsle(char c) {
  if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
  if (c == 'w')      sur(200, 200);
  else if (c == 's') sur(-200, -200);
  else if (c == 'a') sur(-150, 150);
  else if (c == 'd') sur(150, -150);
  else if (c == 'x') sur(0, 0);
  else return;

  sonKomutZamani = millis();
  aktifGuvenlikSuresi = MANUEL_WATCHDOG_MS;
}

void paketIsle(char* satir) {
  // Boş satırları atla
  while (*satir == ' ' || *satir == '\t') satir++;
  if (*satir == '\0') return;

  // ROS 2 formatı: "sol_pwm,sag_pwm" (örnek: "180,180" veya "-140,140")
  char* virgul = nullptr;
  for (char* p = satir; *p != '\0'; p++) {
    if (*p == ',') {
      virgul = p;
      break;
    }
  }

  if (virgul != nullptr) {
    *virgul = '\0';
    int sol = atoi(satir);
    int sag = atoi(virgul + 1);
    sur(sol, sag);
    sonKomutZamani = millis();
    aktifGuvenlikSuresi = ROS_WATCHDOG_MS;
  } else {
    // Tek harfli manuel komut satır sonu ile gönderildiyse
    manuelKomutIsle(satir[0]);
  }
}

void setup() {
  int pinler[] = {ENA_L, IN1_L, IN2_L, ENB_R, IN3_R, IN4_R};
  for (int p : pinler) pinMode(p, OUTPUT);
  sur(0, 0);

  Serial.begin(115200);
  Serial.println("READY | Manuel: w,a,s,d,x | ROS 2: sol_pwm,sag_pwm");
}

void loop() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();

    // Tampon boşken tek tuş manuel komut gelirse satır sonu beklemeden anında çalıştır
    if (tamponIndeks == 0 &&
        (c == 'w' || c == 's' || c == 'a' || c == 'd' || c == 'x' ||
         c == 'W' || c == 'S' || c == 'A' || c == 'D' || c == 'X')) {
      manuelKomutIsle(c);
      continue;
    }

    if (c == '\n' || c == '\r') {
      if (tamponIndeks > 0) {
        tampon[tamponIndeks] = '\0';
        paketIsle(tampon);
        tamponIndeks = 0;
      }
    } else if (tamponIndeks < sizeof(tampon) - 1) {
      tampon[tamponIndeks++] = c;
    } else {
      // Taşma durumunda tamponu sıfırla
      tamponIndeks = 0;
    }
  }

  // Güvenlik: Belirlenen sürede yeni komut gelmezse motorları otomatik durdur
  if (motorAktif && (millis() - sonKomutZamani > aktifGuvenlikSuresi)) {
    sur(0, 0);
  }
}