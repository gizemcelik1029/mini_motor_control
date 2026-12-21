# Mini Motor Control (Arduino UNO + Dual L298N + ROS 2 Jazzy)

TEKNOFEST Otonom Forklift / AGV hazırlık çalışmaları kapsamında **Ubuntu 24.04**, **ROS 2 Jazzy Jalisco**, **Arduino UNO** ve **2 adet L298N motor sürücü** kullanılarak geliştirilmiş diferansiyel sürüş (differential drive) DC motor kontrol uygulamasıdır.

Proje hem **manuel seri port testini (`w, a, s, d, x`)** hem de **ROS 2 `/cmd_vel` (`geometry_msgs/msg/Twist`) üzerinden kademeli hız kontrolünü (`sol_pwm,sag_pwm`)** ve **iletişim kopma korumasını (watchdog auto-stop)** destekler.

## Proje Yapısı

```text
mini_motor_control/
├── mini_motor_control.ino         # Arduino UNO motor sürücü yazılımı (ROS 2 + Manuel destekli)
├── ros2/
│   └── cmd_vel_serial_bridge.py   # ROS 2 Jazzy (/cmd_vel -> USB Serial) köprü düğümü
├── circuit.png                    # Devre bağlantı şeması
└── README.md
```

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

## Haberleşme Protokolü (`115200 baud`)

Arduino yazılımı iki formatı aynı anda destekler:

1. **ROS 2 Kademeli Hız Formatı (`sol_pwm,sag_pwm\n`):**
   * `-255` ile `255` arasında bağımsız sol ve sağ PWM değerleri alır (ör. `180,180`, `-140,140`, `120,200`, `0,0`).
   * **Watchdog Koruması:** ROS 2 akışı kesilirse `600 ms` içinde motorları otomatik durdurur.
2. **Manuel Klavye / Seri Monitör Test Formatı (`w, a, s, d, x`):**

| Tuş | Hareket | Sol / Sağ PWM Değeri |
| :---: | :--- | :---: |
| **`w`** | İleri | `(200, 200)` |
| **`s`** | Geri | `(-200, -200)` |
| **`a`** | Sola Dön | `(-150, 150)` |
| **`d`** | Sağa Dön | `(150, -150)` |
| **`x`** | Dur | `(0, 0)` |

---

## Kurulum ve Çalıştırma

### 1. Arduino UNO Tarafı
1. `mini_motor_control.ino` dosyasını **Arduino IDE** ile açın.
2. Kart olarak **Arduino Uno** ve ilgili portu (`/dev/ttyACM0` veya `/dev/ttyUSB0`) seçip kodu karta yükleyin (**Upload**).
3. Manuel test için **Serial Monitor**'ü **`115200 baud`** hızında açıp `w`, `a`, `s`, `d`, `x` gönderebilirsiniz. *(ROS 2'ye bağlanmadan önce Serial Monitor penceresini kapatın.)*

### 2. Ubuntu 24.04 & ROS 2 Jazzy Tarafı

Gerekli paketlerin kurulu olduğundan emin olun:
```bash
sudo apt update && sudo apt install -y python3-serial ros-jazzy-teleop-twist-keyboard
sudo usermod -aG dialout $USER
```

**Terminal 1 — ROS 2 ↔ Arduino Seri Köprüsünü Başlatın:**
```bash
source /opt/ros/jazzy/setup.bash
python3 ros2/cmd_vel_serial_bridge.py
```
*(Not: Fiziksel Arduino takılı değilse düğüm otomatik olarak **TEST (Dry-Run)** modunda açılır; böylece robot olmadan da hesaplanan sağ/sol PWM değerlerini terminalden canlı izleyebilirsiniz.)*

İsteğe bağlı parametrelerle çalıştırma:
```bash
python3 ros2/cmd_vel_serial_bridge.py --ros-args -p serial_port:=/dev/ttyACM0 -p wheel_base:=0.30 -p max_pwm:=220
```

**Terminal 2 — Klavye veya Otonom Sürüş (`/cmd_vel`) Başlatın:**
```bash
source /opt/ros/jazzy/setup.bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard
```
`i`, `j`, `l`, `,` tuşlarıyla gönderilen `/cmd_vel` hız komutları anlık olarak sağ ve sol motor PWM sinyallerine dönüştürülüp Arduino'ya iletilir (`k` tuşu durdurur).
