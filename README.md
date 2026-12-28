# Mini Motor Control (Arduino UNO + Dual L298N + ROS 2 Jazzy)

TEKNOFEST Otonom Forklift / AGV hazırlık çalışmaları kapsamında **Ubuntu 24.04**, **ROS 2 Jazzy Jalisco**, **Gazebo Harmonic**, **Arduino UNO** ve **2 adet L298N motor sürücü** kullanılarak geliştirilmiş diferansiyel sürüş (differential drive) DC motor kontrol uygulamasıdır.

Proje; **zamanlı hazır rota sürüşünü (`auto_drive_sequence.py`)**, **klavyeden ROS 2 `/cmd_vel` kontrolünü**, **manuel seri port testini (`w, a, s, d, x`)** ve **iletişim kopma korumasını (watchdog auto-stop)** destekler.

## Proje Yapısı

```text
mini_motor_control/
├── mini_motor_control.ino         # Arduino UNO motor sürücü yazılımı (ROS 2 + Manuel destekli)
├── ros2/
│   ├── cmd_vel_serial_bridge.py   # ROS 2 Jazzy (/cmd_vel -> USB Serial) köprü düğümü
│   └── auto_drive_sequence.py     # Klavyesiz zamanlı otomatik sürüş görevi (10 sn düz, 10 sn sağ vb.)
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

## Çalıştırma (Önce Gazebo Simülasyon, Sonra Gerçek Robot)

### Aşama 1: Gazebo Harmonic Simülasyonunda Otomatik Sürüş
```bash
# Terminal 1: Gazebo
gz sim -r diff_drive.sdf

# Terminal 2: ROS 2 <-> Gazebo Köprüsü
source /opt/ros/jazzy/setup.bash
ros2 run ros_gz_bridge parameter_bridge "/model/vehicle_blue/cmd_vel@geometry_msgs/msg/Twist]gz.msgs.Twist" --ros-args -r /model/vehicle_blue/cmd_vel:=/cmd_vel

# Terminal 3: Klavyesiz Hazır Sürüş Rotasını Başlat (10 sn düz, 10 sn sağ, 10 sn düz, 10 sn sol...)
cd ~/mini_motor_control
source /opt/ros/jazzy/setup.bash
python3 ros2/auto_drive_sequence.py
```

### Aşama 2: Gerçek Fiziksel Robotta Otomatik Sürüş
1. `mini_motor_control.ino` dosyasını **Arduino IDE** ile Arduino UNO kartına bir kez yükleyin (**Upload**) ve Arduino IDE'yi kapatın.
2. İki terminal açarak çalıştırın:

```bash
# Terminal 1: ROS 2 <-> Arduino USB Seri Köprüsü
cd ~/mini_motor_control
source /opt/ros/jazzy/setup.bash
python3 ros2/cmd_vel_serial_bridge.py

# Terminal 2: Klavyesiz Hazır Sürüş Rotasını Başlat
cd ~/mini_motor_control
source /opt/ros/jazzy/setup.bash
python3 ros2/auto_drive_sequence.py
```

*(Dar alanda veya kısa USB kabloyla test ederken süreleri kısaltmak isterseniz `--ros-args -p time_scale:=0.3` parametresini ekleyebilir veya `ros2/auto_drive_sequence.py` içindeki `GOREV_ADIMLARI` listesini düzenleyebilirsiniz. Manuel klavye kontrolü isterseniz `ros2 run teleop_twist_keyboard teleop_twist_keyboard` komutunu kullanabilirsiniz.)*
