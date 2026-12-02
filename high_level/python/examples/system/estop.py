#!/usr/bin/env python3
"""Software stop and recovery; not a hardware e-stop."""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..")))

from dobot_quad import Robot


def main() -> int:
    robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
    try:
        print(f"estop -> {robot.estop()} state={robot.state.name()}")
        print(f"clear_estop -> {robot.clear_estop()} state={robot.state.name()}")
        print(f"balance_stand -> {robot.motion.set_state('balance_stand')} state={robot.state.name()}")
    finally:
        robot.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
