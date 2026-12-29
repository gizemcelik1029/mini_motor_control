# Mini Motor Control (Arduino UNO + Tek L298N + ROS 2 Jazzy)

TEKNOFEST Otonom Forklift / AGV hazırlık çalışmaları kapsamında **Ubuntu 24.04**, **ROS 2 Jazzy Jalisco**, **Arduino UNO** ve **tek L298N motor sürücü** kullanılarak geliştirilmiş diferansiyel sürüş (differential drive) DC motor kontrol uygulamasıdır.

Proje hem **kısa/kablosuz test için zamanlı hazır rota kodunu (`otonom_hazir_rota/otonom_hazir_rota.ino`)** hem de **ROS 2 `/cmd_vel` tabanlı seri port motor kontrolünü (`mini_motor_control.ino` + `ros2/`)** içerir.

## Kurulu Robot

![Kurulu Robot](robot.jpg)

## Proje Yapısı

```text
mini_motor_control/
├── mini_motor_control.ino                # ROS 2 Jazzy (/cmd_vel) + manuel seri port kontrol kodu
├── otonom_hazir_rota/
│   └── otonom_hazir_rota.ino             # Kablosuz / hazır rota (L çizme) test kodu (soft-start)
├── ros2/
│   ├── cmd_vel_serial_bridge.py          # ROS 2 Jazzy (/cmd_vel -> USB Serial) köprü düğümü
│   ├── wasd_teleop.py                    # W, A, S, D klavye kontrol düğümü (/cmd_vel)
│   └── auto_drive_sequence.py            # İsteğe bağlı ROS 2 zamanlı otomatik sürüş görevi
├── robot.jpg                             # Kurulu fiziksel robot fotoğrafı
├── circuit.png                           # İlk Cirkit Designer simülasyon prototipi (referans)
└── README.md
```

## Doğrulanmış Donanım Bağlantısı (Tek L298N)

### Kontrol Pinleri ve Kablo Renkleri (L298N Ön Sıra, Soldan Sağa)

| L298N Pini | Kablo Rengi | Koddaki İsim | Arduino UNO Pini | Açıklama |
| :---: | :--- | :---: | :---: | :--- |
| **`ENA`** | Yeşil | `ENA_L` | **D6 (PWM)** | Motor A (Sol) hız kontrolü *(siyah jumper çıkarılır)* |
| **`IN1`** | Beyaz | `IN1_L` | **D4** | Motor A (Sol) yön pini 1 |
| **`IN2`** | Mor | `IN2_L` | **D3** | Motor A (Sol) yön pini 2 |
| **`IN3`** | Kahverengi | `IN3_R` | **D8** | Motor B (Sağ) yön pini 1 |
| **`IN4`** | Kırmızı | `IN4_R` | **D7** | Motor B (Sağ) yön pini 2 |
| **`ENB`** | Sarı | `ENB_R` | **D5 (PWM)** | Motor B (Sağ) hız kontrolü *(siyah jumper çıkarılır)* |

> **Yön Notu:** Motor kabloları `OUT1–OUT2` (`kırmızı / siyah`) ve `OUT3–OUT4` (`siyah / kırmızı`) klemenslerine simetrik bağlandığı için her iki motor aynı yöne `SOL_TERS = false`, `SAG_TERS = false` (`IN1_L=4, IN2_L=3`, `IN3_R=8, IN4_R=7`) ile düzgün ilerler.

### Güç ve Jumper Ayarları

* **Pil (Saha Testinde Doğrulanan):** `4 × 1.5V AA` (`6V`) alkalin pil kutusu *(alternatif: 12V akü → LM2596 8V)*.
* **Yumuşak Kalkış (`yumusakSur`):** `4 × 1.5V` (`6V`) pille iki motor aynı anda tam gaz (`255`) kalktığında anlık voltaj çökmesi Arduino'yu resetleyip tekerlerin sadece kıpraşmasına yol açtığı için `otonom_hazir_rota.ino` içinde **PWM `180`** ve **kademeli kalkış (`40% → 100%`)** kullanılmıştır.
* **`5V Regülatör Jumper`:** Giriş gerilimi ≤ 12V olduğu için **takılı kalır**.
* **`ENA` / `ENB` Jumper:** **Çıkarılır** (`D6` ve `D5` ön sıradaki iğnelere takılır).

> **Not:** Aşağıdaki `circuit.png` görseli, fiziksel robot gelmeden önce **Cirkit Designer** üzerinde hazırlanan ilk simülasyon prototipidir.

![İlk Simülasyon Devre Şeması](circuit.png)

---

## Çalıştırma Seçenekleri

### Seçenek 1: Kablosuz Hazır Rota Testi (`otonom_hazir_rota.ino`)
1. Arduino IDE'de **`otonom_hazir_rota/otonom_hazir_rota.ino`** dosyasını açın.
2. Kart olarak **Arduino UNO** ve portu (ör. `/dev/ttyUSB0`) seçip **`→` (Upload)** yapın.
3. Yükleme bittikten sonra USB'yi çıkarıp robotu yere koyun:
   * **`L` LED'i 5 kez (5 sn)** düzenli yanıp söner (hazırlık süresi).
   * Sırasıyla **2.5 sn düz ileri → 0.9 sn sağa dön → 2 sn düz ileri → 0.9 sn sola dön → 2 sn düz geri** yapıp **tamamen durur** (`L` LED'i yavaş yanıp söner).
   * Tekrar çalıştırmak için Arduino üzerindeki **`RESET`** tuşuna basın.

### Seçenek 2: ROS 2 Jazzy ile `W, A, S, D` Sürüşü (`mini_motor_control.ino`)
1. **`mini_motor_control.ino`** dosyasını **Arduino IDE** ile karta yükleyin (`115200 baud`) ve Arduino IDE'yi tamamen kapatın.
2. İki terminal açarak çalıştırın:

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
*(İsteğe bağlı zamanlı ROS 2 rotası için 2. terminalde `python3 ros2/auto_drive_sequence.py` kullanılabilir.)*

### Haberleşme Protokolü (`mini_motor_control.ino` — `115200 baud`)
1. **ROS 2 Kademeli Hız (`sol_pwm,sag_pwm\n`):** `-255..255` arası bağımsız hız komutu (`600 ms` watchdog korumalı).
2. **Manuel Seri Monitör (`w, a, s, d, x`):** `w`: `(200, 200)`, `s`: `(-200, -200)`, `a`: `(-150, 150)`, `d`: `(150, -150)`, `x`: `(0, 0)`.
