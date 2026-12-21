// Sol motor (Sarı: 6, Yeşil: 4, Bordo: 3)
const int ENA_L = 6, IN1_L = 4, IN2_L = 3;
// Sağ motor (Lacivert: 5, Mor: 8, Mavi: 7)
const int ENA_R = 5, IN1_R = 8, IN2_R = 7;

void motor(int en, int in1, int in2, int hiz) { // hiz: -255..255
  digitalWrite(in1, (hiz > 0) ? HIGH : LOW);
  digitalWrite(in2, (hiz < 0) ? HIGH : LOW);
  analogWrite(en, abs(hiz));
}

void sur(int sol, int sag) {
  motor(ENA_L, IN1_L, IN2_L, sol);
  motor(ENA_R, IN1_R, IN2_R, sag);
}

void setup() {
  int pinler[] = {ENA_L, IN1_L, IN2_L, ENA_R, IN1_R, IN2_R};
  for (int p : pinler) pinMode(p, OUTPUT);
  Serial.begin(9600);
  Serial.println("w: ileri, s: geri, a: sol, d: sag, x: dur");
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'w') sur(200, 200);
    if (c == 's') sur(-200, -200);
    if (c == 'a') sur(-150, 150);
    if (c == 'd') sur(150, -150);
    if (c == 'x') sur(0, 0);
  }
}