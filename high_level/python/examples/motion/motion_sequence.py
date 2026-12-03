#!/usr/bin/env python3
"""gRPC motion sequence: turn, walk, groove, bounce, turn, READY.

Usage: motion_sequence.py [robot-ip:port]
"""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..")))

from dobot_quad import Robot


def main() -> int:
    robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
    try:
        steps = [
            ("rotate_left 360", lambda: robot.motion.rotate_left(360.0)),
            ("walk_forward 0.5m", lambda: robot.motion.walk_forward(0.5)),
            ("groove", lambda: robot.motion.atomic("groove")),
            ("bounce", lambda: robot.motion.atomic("bounce")),
            ("rotate_left 360", lambda: robot.motion.rotate_left(360.0)),
            ("ready", lambda: robot.motion.ready()),
        ]
        ok = True
        for name, action in steps:
            result = action()
            print(f"{name:20s} -> {'ok' if result else 'failed'}")
            ok = result and ok
        return 0 if ok else 1
    finally:
        robot.close()


if __name__ == "__main__":
    raise SystemExit(main())
