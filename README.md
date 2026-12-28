# Mini Motor Control (Arduino UNO + Tek L298N + ROS 2 Jazzy)

TEKNOFEST Otonom Forklift / AGV hazırlık çalışmaları kapsamında **Ubuntu 24.04**, **ROS 2 Jazzy Jalisco**, **Arduino UNO**, **tek L298N motor sürücü** ve **LM2596 voltaj düşürücü (12V → 8V)** kullanılarak geliştirilmiş diferansiyel sürüş (differential drive) DC motor kontrol uygulamasıdır.

Proje; **klavyeden `W, A, S, D` ile ROS 2 `/cmd_vel` kontrolünü (`wasd_teleop.py`)**, **USB seri port üzerinden orantısal PWM sürüşünü (`cmd_vel_serial_bridge.py`)**, **manuel seri monitör testini (`w, a, s, d, x`)** ve **iletişim kopma korumasını (watchdog auto-stop)** destekler.

## Kurulu Robot

![Kurulu Robot](robot.jpg)

## Proje Yapısı

```text
mini_motor_control/
├── mini_motor_control.ino         # Arduino UNO motor sürücü yazılımı (Tek L298N + ROS 2 + Manuel)
├── ros2/
│   ├── cmd_vel_serial_bridge.py   # ROS 2 Jazzy (/cmd_vel -> USB Serial) köprü düğümü
│   ├── wasd_teleop.py             # W, A, S, D klavye kontrol düğümü (/cmd_vel)
│   └── auto_drive_sequence.py     # İsteğe bağlı zamanlı otomatik sürüş görevi
├── robot.jpg                      # Kurulu fiziksel robot fotoğrafı (1x L298N + LM2596 + 12V akü)
├── circuit.png                    # İlk Cirkit Designer simülasyon prototipi (referans)
└── README.md
```

## Gerçek Donanım Bağlantısı (Tek L298N + 12V Akü → LM2596 8V)

### Kontrol Pinleri (L298N Ön Sıra İğneleri, Soldan Sağa)

| L298N Pini | Koddaki İsim | Arduino UNO Pini | Açıklama |
| :---: | :---: | :---: | :--- |
| **`ENA`** | `ENA_L` | **Pin 6 (PWM)** | Motor A (Sol) hız kontrolü *(siyah jumper çıkarılır)* |
| **`IN1`** | `IN1_L` | **Pin 3** | Motor A (Sol) yön pini 1 *(yön düzeltmesi için 3↔4 yer değiştirildi)* |
| **`IN2`** | `IN2_L` | **Pin 4** | Motor A (Sol) yön pini 2 |
| **`IN3`** | `IN3_R` | **Pin 8** | Motor B (Sağ) yön pini 1 |
| **`IN4`** | `IN4_R` | **Pin 7** | Motor B (Sağ) yön pini 2 |
| **`ENB`** | `ENB_R` | **Pin 5 (PWM)** | Motor B (Sağ) hız kontrolü *(siyah jumper çıkarılır)* |

> **Neden `IN1_L = 3, IN2_L = 4`?** Şasiye sırt sırta monte edilen iki sarı TT DC motor aynı kutup sırasıyla lehimlendiği için ileri komutunda biri ters yöne döner; yazılımda sol motorun `IN1` / `IN2` pinlerini yer değiştirmek kablo sökmeden her iki tekeri aynı yöne döndürür.

### Güç, Motorlar ve Jumper Ayarları

| Terminal / Modül | Bağlantı |
| :--- | :--- |
| **12V 1.3Ah Akü** | **LM2596 voltaj düşürücü** `IN+` / `IN-` girişine bağlı |
| **`+12V` vidası (L298N)** | **LM2596 `OUT+` (8V)** çıkışı *(~2V sürücü kaybı sonrası sarı motorlara ideal ~6V ulaşır)* |
| **`GND` vidası (L298N)** | **LM2596 `OUT-`** **ve Arduino UNO `GND`** (ortak toprak) |
| **`+5V` vidası (L298N)** | **Boş** *(Arduino bilgisayardan USB ile beslenir)* |
| **`MotorA` (`OUT1–OUT2`)** | Sol sarı TT motorun iki kablosu |
| **`MotorB` (`OUT3–OUT4`)** | Sağ sarı TT motorun iki kablosu |
| **`5V Regülatör Jumper`** | **Takılı kalır** *(giriş gerilimi 8V ≤ 12V olduğu için çıkarılmaz)* |
| **`ENA` / `ENB` Jumper** | **Çıkarılır** *(Arduino PWM pinleri `6` ve `5` ön sıradaki iğnelere bağlanır)* |

> **Not:** Aşağıdaki `circuit.png` görseli, fiziksel robot gelmeden önce **Cirkit Designer** üzerinde hazırlanan ilk simülasyon prototipidir; gerçek robottaki güncel bağlantı yukarıdaki **tek L298N + LM2596 (8V)** kurulumuna göredir.

![İlk Simülasyon Devre Şeması](circuit.png)

## Haberleşme Protokolü (`115200 baud`)

Arduino yazılımı iki formatı aynı anda destekler:

1. **ROS 2 Kademeli Hız Formatı (`sol_pwm,sag_pwm\n`):**
   * `-255` ile `255` arasında bağımsız sol ve sağ PWM değerleri alır (ör. `180,180`, `-140,140`, `120,200`, `0,0`).
   * **Watchdog Koruması:** ROS 2 akışı kesilirse `600 ms` içinde motorları otomatik durdurur.
2. **Manuel Seri Monitör Test Formatı (`w, a, s, d, x`):**

| Tuş | Hareket | Sol / Sağ PWM Değeri |
| :---: | :--- | :---: |
| **`w`** | İleri | `(200, 200)` |
| **`s`** | Geri | `(-200, -200)` |
| **`a`** | Sola Dön | `(-150, 150)` |
| **`d`** | Sağa Dön | `(150, -150)` |
| **`x`** | Dur | `(0, 0)` |

---

## Çalıştırma (Gerçek Robot + ROS 2 Jazzy)

### 1. Arduino UNO'ya Kodu Yükleme (Bir Kez)
1. `mini_motor_control.ino` dosyasını **Arduino IDE** ile açın.
2. Kart olarak **Arduino UNO** ve portu (ör. `/dev/ttyUSB0`) seçip **`→` (Upload)** butonuna basın.
3. Yükleme bittikten sonra (`Done uploading.`) Serial Monitor'de **`115200 baud`** hızında `READY | Manuel: w,a,s,d,x | ROS 2: sol_pwm,sag_pwm` mesajını doğrulayıp **Arduino IDE'yi tamamen kapatın**.

### 2. ROS 2 ile `W, A, S, D` Sürüşü

```bash
# Terminal 1: ROS 2 <-> Arduino USB Seri Köprüsü
cd ~/mini_motor_control
sudo chmod 666 /dev/ttyUSB0
source /opt/ros/jazzy/setup.bash
python3 ros2/cmd_vel_serial_bridge.py

# Terminal 2: WASD Klavye Kontrolü
cd ~/mini_motor_control
source /opt/ros/jazzy/setup.bash
python3 ros2/wasd_teleop.py
```

**Tuşlar:** `W` İleri, `S` Geri, `A` Sola dön, `D` Sağa dön, `X` / `Boşluk` Dur, `+` / `-` Hız artır / azalt, `Ctrl+C` Durdur ve çık.

### Hızlı Notlar / Sorun Giderme
* **Port adı farklıysa:** `ls /dev/ttyUSB* /dev/ttyACM*` ile kontrol edip `sudo chmod 666` komutunu o porta uygulayın (`cmd_vel_serial_bridge.py` portu otomatik bulur).
* **Tekerlek ters dönüyorsa:** Kablo sökmeden `mini_motor_control.ino` içinde o motorun `IN1` ve `IN2` (veya `IN3` ve `IN4`) pin numaralarını yer değiştirip tekrar `Upload (→)` yapın.
* **İsteğe bağlı araçlar:** Klavyesiz zamanlı sürüş için `python3 ros2/auto_drive_sequence.py`, standart ROS 2 aracı için `ros2 run teleop_twist_keyboard teleop_twist_keyboard` kullanılabilir.
* **Gazebo testi (isteğe bağlı):** `gz sim -r diff_drive.sdf` ve `ros_gz_bridge` ile aynı `/cmd_vel` üzerinden `wasd_teleop.py` simülasyonda da çalışır.
