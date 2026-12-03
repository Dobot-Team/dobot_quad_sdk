#!/usr/bin/env python3
"""Walk sequence: forward, turn left, forward, turn right, stand down.

Usage: walk_sequence.py [robot-ip:port]
Each call is a finite gRPC motion.
"""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..")))

from dobot_quad import Robot


def main() -> int:
    robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
    plan = [
        ("walk_forward", {"distance": 0.5}),
        ("rotate_left", {"angle": 90.0}),
        ("walk_forward", {"distance": 0.3}),
        ("rotate_right", {"angle": 45.0}),
        ("stand_down", {}),
    ]
    ok = True
    for action, params in plan:
        ok = getattr(robot.motion, action)(**params) and ok
        print(f"{action:14s} -> {'ok' if ok else 'failed'}")
    robot.close()
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
