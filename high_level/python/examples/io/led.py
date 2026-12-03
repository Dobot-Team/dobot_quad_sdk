#!/usr/bin/env python3
"""Blink all leg LEDs five times. Usage: led.py [robot-ip:port]"""
from __future__ import annotations

import os
import sys
import time

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..")))

from dobot_quad import Color, Robot


def main() -> int:
    robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
    try:
        for _ in range(5):
            robot.led.set_all(Color.RED)
            time.sleep(0.3)
            robot.led.set_all(Color.BLUE)
            time.sleep(0.3)
        robot.led.reset()
        print("LED blink complete (5 cycles).")
    finally:
        robot.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
