#!/usr/bin/env python3
"""Multicolor blink on all leg LEDs. Usage: led.py [robot-ip:port]"""
from __future__ import annotations

import os
import sys
import time

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..")))

from dobot_quad import Color, Robot


def main() -> int:
    robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
    colors = [Color.RED, Color.GREEN, Color.BLUE, Color.YELLOW,
              Color.CYAN, Color.PURPLE, Color.WHITE]
    try:
        for _ in range(4):
            for color in colors:
                robot.led.set_all(color)
                time.sleep(0.18)
        robot.led.reset()
        print("LED multicolor blink complete (4 cycles).")
    finally:
        robot.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
