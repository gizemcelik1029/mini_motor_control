#!/usr/bin/env python3
"""
ROS 2 Jazzy WASD Klavye Kontrol Düğümü (/cmd_vel)

Hem Gazebo simülasyonundaki robotu hem de USB ile bağlı gerçek Arduino robotunu
alışık olduğunuz W, A, S, D tuşlarıyla sürmenizi sağlar.

Kontroller:
  W       : İleri
  S       : Geri
  A       : Sola dön
  D       : Sağa dön
  X / Boşluk : Dur
  + / -   : Hızı artır / azalt
  Ctrl+C  : Motorları durdurup çık

(Ekstra kütüphane gerektirmez; Linux termios ile doğrudan terminalde çalışır.)
"""

import select
import sys
import termios
import tty

import rclpy
from geometry_msgs.msg import Twist
from rclpy.node import Node


HELP_TEXT = """
========================================
   ROS 2 Jazzy WASD Robot Kontrolu
========================================
          [ W ] Ileri
[ A ] Sol   [ X ] Dur   [ D ] Sag
          [ S ] Geri

  Bosluk (Space) : Acil Dur
  + / -          : Hiz artir / azalt
  Ctrl+C         : Durdur ve cik
========================================
"""


def compute_twist_for_key(
    key: str, linear_speed: float, angular_speed: float
):
    """Basılan tuşa göre (linear_x, angular_z, etiket) döndürür; tanınmazsa None."""
    k = key.lower()
    if k == "w":
        return linear_speed, 0.0, "ILERI"
    if k == "s":
        return -linear_speed, 0.0, "GERI"
    if k == "a":
        return 0.0, angular_speed, "SOL"
    if k == "d":
        return 0.0, -angular_speed, "SAG"
    if k in ("x", " "):
        return 0.0, 0.0, "DUR"
    return None


class WasdTeleop(Node):
    def __init__(self) -> None:
        super().__init__("wasd_teleop")
        self.declare_parameter("linear_speed", 0.30)
        self.declare_parameter("angular_speed", 1.80)

        self.linear_speed = self.get_parameter("linear_speed").get_parameter_value().double_value
        self.angular_speed = self.get_parameter("angular_speed").get_parameter_value().double_value

        self.cmd_pub = self.create_publisher(Twist, "/cmd_vel", 10)
        self.current_lin = 0.0
        self.current_ang = 0.0
        self.current_label = "DUR"

        # 10 Hz döngü ile aktif komutu yayınlayıp watchdog zamanlayıcısını canlı tut
        self.timer = self.create_timer(0.1, self.publish_current)

    def publish_current(self) -> None:
        msg = Twist()
        msg.linear.x = float(self.current_lin)
        msg.angular.z = float(self.current_ang)
        self.cmd_pub.publish(msg)

    def publish_stop(self) -> None:
        self.current_lin = 0.0
        self.current_ang = 0.0
        self.current_label = "DUR"
        stop_msg = Twist()
        for _ in range(3):
            self.cmd_pub.publish(stop_msg)

    def handle_key(self, key: str) -> bool:
        """Tuşu işler. Çıkılması gerekiyorsa False döndürür."""
        if key == "\x03":  # Ctrl+C
            return False

        if key in ("+", "="):
            self.linear_speed = min(0.50, round(self.linear_speed + 0.05, 2))
            self.angular_speed = min(3.00, round(self.angular_speed + 0.25, 2))
            self._refresh_current_velocity()
            self._print_status(f"Hiz artirildi -> lin={self.linear_speed:.2f}, ang={self.angular_speed:.2f}")
            return True

        if key in ("-", "_"):
            self.linear_speed = max(0.10, round(self.linear_speed - 0.05, 2))
            self.angular_speed = max(0.50, round(self.angular_speed - 0.25, 2))
            self._refresh_current_velocity()
            self._print_status(f"Hiz azaltildi -> lin={self.linear_speed:.2f}, ang={self.angular_speed:.2f}")
            return True

        result = compute_twist_for_key(key, self.linear_speed, self.angular_speed)
        if result is not None:
            self.current_lin, self.current_ang, self.current_label = result
            self.publish_current()
            self._print_status(
                f"{self.current_label} | lin={self.current_lin:.2f}, ang={self.current_ang:.2f}"
            )
        return True

    def _refresh_current_velocity(self) -> None:
        if self.current_label == "ILERI":
            self.current_lin = self.linear_speed
        elif self.current_label == "GERI":
            self.current_lin = -self.linear_speed
        elif self.current_label == "SOL":
            self.current_ang = self.angular_speed
        elif self.current_label == "SAG":
            self.current_ang = -self.angular_speed

    def _print_status(self, text: str) -> None:
        # Raw terminal modunda satır başı için \r\n kullan
        sys.stdout.write(f"\r{text:<55}\r\n")
        sys.stdout.flush()


def main(args=None) -> None:
    if not sys.stdin.isatty():
        print("Hata: wasd_teleop.py etkileşimli bir terminalde çalıştırılmalıdır.")
        sys.exit(1)

    fd = sys.stdin.fileno()
    old_settings = termios.tcgetattr(fd)

    rclpy.init(args=args)
    node = WasdTeleop()
    print(HELP_TEXT)
    print(f"Hazir! Varsayilan hiz: lin={node.linear_speed:.2f}, ang={node.angular_speed:.2f}\n")

    try:
        tty.setraw(fd)
        while rclpy.ok():
            rclpy.spin_once(node, timeout_sec=0.05)
            ready, _, _ = select.select([sys.stdin], [], [], 0.05)
            if ready:
                ch = sys.stdin.read(1)
                if not node.handle_key(ch):
                    break
    except KeyboardInterrupt:
        pass
    finally:
        termios.tcsetattr(fd, termios.TCSADRAIN, old_settings)
        if rclpy.ok():
            node.publish_stop()
            print("\nDurduruldu ve cikildi.")
            node.destroy_node()
            rclpy.shutdown()


if __name__ == "__main__":
    main()
