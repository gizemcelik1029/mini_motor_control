# Mini Motor Control (Arduino UNO & Dual L298N)

TEKNOFEST Otonom Forklift / AGV hazırlık çalışmaları kapsamında **Arduino UNO** ve **2 adet L298N motor sürücü** kullanılarak geliştirilmiş diferansiyel sürüş (differential drive) DC motor kontrol uygulamasıdır.

## Devre Şeması

![Devre Şeması](circuit.png)

## Pin Bağlantı Tablosu

| Motor Sürücü | Sürücü Pini | Kablo Rengi | Arduino UNO Pini | Açıklama |
| :--- | :--- | :--- | :--- | :--- |
| **Sol L298N** | `ENA` | Sarı | **Pin 6 (PWM)** | Sol motor hız kontrolü |
| **Sol L298N** | `IN1` | Yeşil | **Pin 4** | Sol motor yön pini 1 |
| **Sol L298N** | `IN2` | Bordo | **Pin 3** | Sol motor yön pini 2 |
| **Sağ L298N** | `ENA` | Lacivert | **Pin 5 (PWM)** | Sağ motor hız kontrolü |
| **Sağ L298N** | `IN1` | Mor | **Pin 8** | Sağ motor yön pini 1 |
| **Sağ L298N** | `IN2` | Mavi | **Pin 7** | Sağ motor yön pini 2 |
| **Her İki L298N** | `GND` | Turuncu/Kahve | **GND** | Ortak toprak (12V Akü `-` ile ortak) |
| **Her İki L298N** | `+12V / VMS` | Pembe | — | 12V Akü `+` kutbu |

## Seri Monitör (Serial Monitor) Kontrol Komutları

Seri haberleşme hızı **`9600` baud** olarak ayarlanmıştır:

| Tuş | Hareket | Sol / Sağ PWM Değeri |
| :---: | :--- | :---: |
| **`w`** | İleri | `(200, 200)` |
| **`s`** | Geri | `(-200, -200)` |
| **`a`** | Sola Dön | `(-150, 150)` |
| **`d`** | Sağa Dön | `(150, -150)` |
| **`x`** | Dur | `(0, 0)` |

## Çalıştırma

1. `mini_motor_control.ino` dosyasını **Arduino IDE** ile açın (veya **Cirkit Designer** simülasyonuna yükleyin).
2. Kart olarak **Arduino Uno** seçip kodu derleyin / yükleyin.
3. **Serial Monitor** penceresini `9600 baud` hızında açıp `w`, `a`, `s`, `d`, `x` karakterlerini göndererek motorları kontrol edin.
