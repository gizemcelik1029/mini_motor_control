#!/usr/bin/env python3
"""
ROS 2 Jazzy Zamanlı Otomatik Sürüş Görevi (/cmd_vel)

Klavyeye dokunmadan hem Gazebo simülasyonundaki robotu hem de gerçek fiziksel
robotu sırayla belirlenen sürelerde (ör. 10 sn düz ileri, 10 sn sağa dön,
10 sn düz ileri, 10 sn sola dön, dur) otomatik hareket ettirir.

Süreleri veya hareket sırasını değiştirmek için aşağıdaki GOREV_ADIMLARI
listesini düzenlemeniz yeterlidir. Ctrl+C basıldığında robot anında durur.
"""

import time
from typing import List, Tuple

import rclpy
from geometry_msgs.msg import Twist
from rclpy.node import Node

# Her satır: ("Açıklama", Süre_Saniye, İleri_Hız_m_s, Dönüş_Hızı_rad_s)
# İleri_Hız (linear.x)  : + değer İLERİ, - değer GERİ
# Dönüş_Hızı (angular.z): - değer SAĞA DÖN, + değer SOLA DÖN
GOREV_ADIMLARI: List[Tuple[str, float, float, float]] = [
    ("Duz ileri gidiliyor",   10.0,  0.25,  0.0),
    ("Gecis durusu",           1.0,  0.00,  0.0),
    ("Saga donuluyor",        10.0,  0.00, -1.0),
    ("Gecis durusu",           1.0,  0.00,  0.0),
    ("Duz ileri gidiliyor",   10.0,  0.25,  0.0),
    ("Gecis durusu",           1.0,  0.00,  0.0),
    ("Sola donuluyor",        10.0,  0.00,  1.0),
    ("Gecis durusu",           1.0,  0.00,  0.0),
    ("Geri gidiliyor",         5.0, -0.25,  0.0),
]


class AutoDriveSequence(Node):
    def __init__(self) -> None:
        super().__init__("auto_drive_sequence")
        self.declare_parameter("loop", False)  # True yapılırsa rotayı sonsuz tekrar eder
        self.declare_parameter("time_scale", 1.0)  # Örn: 0.5 verilirse tüm süreler yarıya iner

        self.loop_mission = self.get_parameter("loop").get_parameter_value().bool_value
        self.time_scale = max(
            0.05, self.get_parameter("time_scale").get_parameter_value().double_value
        )

        self.cmd_pub = self.create_publisher(Twist, "/cmd_vel", 10)

        self.step_index = 0
        self.step_start_time = time.monotonic()
        self.finished = False

        # 10 Hz (saniyede 10 kez) /cmd_vel yayınla
        self.timer = self.create_timer(0.1, self.timer_callback)
        self.get_logger().info("Otomatik surus gorevi basladi! (Durdurmak icin Ctrl+C)")
        self._log_current_step()

    def _scaled_duration(self, raw_seconds: float) -> float:
        return raw_seconds * self.time_scale

    def _log_current_step(self) -> None:
        if self.step_index < len(GOREV_ADIMLARI):
            label, dur, lin, ang = GOREV_ADIMLARI[self.step_index]
            real_dur = self._scaled_duration(dur)
            self.get_logger().info(
                f"[Adim {self.step_index + 1}/{len(GOREV_ADIMLARI)}] {label} "
                f"| Sure: {real_dur:.1f} sn | lin={lin:.2f}, ang={ang:.2f}"
            )

    def timer_callback(self) -> None:
        if self.finished:
            return

        label, dur, lin, ang = GOREV_ADIMLARI[self.step_index]
        elapsed = time.monotonic() - self.step_start_time

        if elapsed >= self._scaled_duration(dur):
            self.step_index += 1
            self.step_start_time = time.monotonic()

            if self.step_index >= len(GOREV_ADIMLARI):
                if self.loop_mission:
                    self.step_index = 0
                    self.get_logger().info("Gorev basa sariliyor (loop=True)...")
                else:
                    self.finished = True
                    self.publish_stop()
                    self.get_logger().info("Gorev tamamlandi! Robot guvenle durduruldu.")
                    return

            self._log_current_step()
            _, _, lin, ang = GOREV_ADIMLARI[self.step_index]

        msg = Twist()
        msg.linear.x = float(lin)
        msg.angular.z = float(ang)
        self.cmd_pub.publish(msg)

    def publish_stop(self) -> None:
        stop_msg = Twist()
        for _ in range(3):
            self.cmd_pub.publish(stop_msg)


def main(args=None) -> None:
    rclpy.init(args=args)
    node = AutoDriveSequence()
    try:
        while rclpy.ok() and not node.finished:
            rclpy.spin_once(node, timeout_sec=0.1)
    except KeyboardInterrupt:
        node.get_logger().info("Kullanici durdurdu (Ctrl+C) -> Fren yapiliyor...")
    finally:
        if rclpy.ok():
            node.publish_stop()
            node.destroy_node()
            rclpy.shutdown()


if __name__ == "__main__":
    main()
