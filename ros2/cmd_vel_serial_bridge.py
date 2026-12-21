#!/usr/bin/env python3
"""
ROS 2 Jazzy <-> Arduino Seri Port Motor Köprüsü (Differential Drive)

/cmd_vel (geometry_msgs/msg/Twist) mesajlarını dinler, sol ve sağ tekerlek
PWM değerlerine (-255..255) dönüştürür ve USB seri port üzerinden Arduino'ya
"sol_pwm,sag_pwm\n" formatında gönderir.

Fiziksel Arduino takılı değilse otomatik olarak TEST (Dry-Run) modunda çalışır;
böylece robot gelmeden önce de terminalde üretilen PWM değerleri test edilebilir.
"""

import glob
import time
from typing import Optional, Tuple

import rclpy
from geometry_msgs.msg import Twist
from rclpy.node import Node

try:
    import serial
except ImportError:
    serial = None


def compute_wheel_pwm(
    linear_x: float,
    angular_z: float,
    wheel_base: float,
    max_speed: float,
    min_pwm: int,
    max_pwm: int,
) -> Tuple[int, int]:
    """Diferansiyel sürüş hızlarını (m/s, rad/s) sol ve sağ PWM değerine çevirir."""
    v_left = linear_x - (angular_z * wheel_base / 2.0)
    v_right = linear_x + (angular_z * wheel_base / 2.0)

    # Tekerlek hızlarından biri max_speed'i aşarsa dönüş oranını koruyarak ölçekle
    peak = max(abs(v_left), abs(v_right), max_speed)
    norm_left = v_left / peak
    norm_right = v_right / peak

    def to_pwm(norm: float) -> int:
        if abs(norm) < 0.01:
            return 0
        sign = 1 if norm > 0 else -1
        scaled = min_pwm + abs(norm) * (max_pwm - min_pwm)
        return int(round(sign * min(max(scaled, 0), 255)))

    return to_pwm(norm_left), to_pwm(norm_right)


def detect_serial_port() -> Optional[str]:
    """Ubuntu'da takılı Arduino portunu (/dev/ttyACM* veya /dev/ttyUSB*) otomatik bulur."""
    candidates = sorted(glob.glob("/dev/ttyACM*") + glob.glob("/dev/ttyUSB*"))
    return candidates[0] if candidates else None


class CmdVelSerialBridge(Node):
    def __init__(self) -> None:
        super().__init__("cmd_vel_serial_bridge")

        self.declare_parameter("serial_port", "")
        self.declare_parameter("baud_rate", 115200)
        self.declare_parameter("wheel_base", 0.30)   # İki teker arası mesafe (metre)
        self.declare_parameter("max_speed", 0.50)    # Tam PWM'e karşılık gelen hız (m/s)
        self.declare_parameter("min_pwm", 70)        # Sürtünmeyi yenmek için alt PWM eşiği
        self.declare_parameter("max_pwm", 220)       # Güvenli üst PWM sınırı (0..255)
        self.declare_parameter("cmd_timeout", 1.5)   # Yeni /cmd_vel gelmezse durma süresi (sn)

        requested_port = self.get_parameter("serial_port").get_parameter_value().string_value
        self.baud_rate = self.get_parameter("baud_rate").get_parameter_value().integer_value
        self.wheel_base = self.get_parameter("wheel_base").get_parameter_value().double_value
        self.max_speed = self.get_parameter("max_speed").get_parameter_value().double_value
        self.min_pwm = self.get_parameter("min_pwm").get_parameter_value().integer_value
        self.max_pwm = self.get_parameter("max_pwm").get_parameter_value().integer_value
        self.cmd_timeout = self.get_parameter("cmd_timeout").get_parameter_value().double_value

        self.ser = None
        port = requested_port or detect_serial_port()

        if port and serial is not None:
            try:
                self.ser = serial.Serial(port, self.baud_rate, timeout=0.05)
                time.sleep(2.0)  # Arduino seri bağlantı açılışındaki otomatik reseti bekle
                self.get_logger().info(f"Arduino baglandi: {port} @ {self.baud_rate} baud")
            except Exception as exc:
                self.get_logger().warn(
                    f"Seri port acilamadi ({port}: {exc}). TEST (Dry-Run) modunda devam ediliyor."
                )
        else:
            if serial is None:
                self.get_logger().warn(
                    "pyserial kurulu degil (sudo apt install python3-serial). TEST modunda calisiliyor."
                )
            else:
                self.get_logger().warn(
                    "Fiziksel Arduino bulunamadi -> TEST (Dry-Run) modu aktif! (/cmd_vel dinleniyor)"
                )

        self.target_left = 0
        self.target_right = 0
        self.last_cmd_time = 0.0
        self.last_logged_pair: Optional[Tuple[int, int]] = None

        self.sub = self.create_subscription(Twist, "/cmd_vel", self.cmd_vel_callback, 10)
        # 20 Hz döngü ile Arduino watchdog zamanlayıcısını canlı tut
        self.timer = self.create_timer(0.05, self.publish_serial_loop)
        self.get_logger().info("/cmd_vel dinleniyor... Surmek icin teleop_twist_keyboard acabilirsiniz.")

    def cmd_vel_callback(self, msg: Twist) -> None:
        self.target_left, self.target_right = compute_wheel_pwm(
            linear_x=msg.linear.x,
            angular_z=msg.angular.z,
            wheel_base=self.wheel_base,
            max_speed=self.max_speed,
            min_pwm=self.min_pwm,
            max_pwm=self.max_pwm,
        )
        self.last_cmd_time = time.monotonic()

        pair = (self.target_left, self.target_right)
        if pair != self.last_logged_pair:
            mode = "USB" if self.ser else "TEST"
            self.get_logger().info(
                f"[{mode}] /cmd_vel (lin={msg.linear.x:.2f}, ang={msg.angular.z:.2f}) "
                f"-> Arduino PWM: '{self.target_left},{self.target_right}'"
            )
            self.last_logged_pair = pair

    def publish_serial_loop(self) -> None:
        if self.last_cmd_time > 0.0 and (time.monotonic() - self.last_cmd_time > self.cmd_timeout):
            if (self.target_left, self.target_right) != (0, 0):
                self.get_logger().info("Komut zaman asimi -> Motorlar durduruldu (0,0)")
                self.target_left, self.target_right = 0, 0
                self.last_logged_pair = (0, 0)

        self.send_pwm(self.target_left, self.target_right)

    def send_pwm(self, left_pwm: int, right_pwm: int) -> None:
        if self.ser and self.ser.is_open:
            packet = f"{left_pwm},{right_pwm}\n".encode("ascii")
            try:
                self.ser.write(packet)
            except Exception as exc:
                self.get_logger().error(f"Seri port yazma hatasi: {exc}")

    def stop_motors_and_close(self) -> None:
        self.send_pwm(0, 0)
        if self.ser and self.ser.is_open:
            self.ser.close()


def main(args=None) -> None:
    rclpy.init(args=args)
    node = CmdVelSerialBridge()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.stop_motors_and_close()
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == "__main__":
    main()
