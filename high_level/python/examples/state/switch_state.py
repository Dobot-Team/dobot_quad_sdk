#!/usr/bin/env python3
"""Switch state or run an atomic action.

Usage: switch_state.py <robot-ip:port> [state|action]
"""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..")))

from dobot_quad import Robot

STATES = [
    "passive", "ready", "stand_down", "balance_stand", "walk", "rl",
    "flying_trot", "flat", "wave", "dance0", "dance_mimic", "recovery",
    "handstand", "track", "gongxi", "high_payload",
]
ACTIONS = [
    "twirl_jump", "diag_step", "hop_step", "groove",
    "bounce", "body_wave", "hip_circle", "head_circle",
]


def main() -> int:
    if len(sys.argv) > 1 and sys.argv[1] in ("--help", "-h"):
        print("Usage: switch_state.py <robot-ip:port> [state|action]\n")
        print("States:")
        for state in STATES:
            print(f"  {state}")
        print("\nAtomic actions:")
        for action in ACTIONS:
            print(f"  {action}")
        print("\nDefault target: balance_stand")
        return 0

    address = sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051"
    target = sys.argv[2] if len(sys.argv) > 2 else "balance_stand"
    if target not in STATES and target not in ACTIONS:
        print(f"Unknown state/action: {target}", file=sys.stderr)
        return 2

    robot = Robot(address)
    try:
        ok = robot.motion.atomic(target) if target in ACTIONS else robot.motion.set_state(target)
        print(f"Switching to: {target} -> {'ok' if ok else 'failed'}")
        return 0 if ok else 1
    finally:
        robot.close()


if __name__ == "__main__":
    raise SystemExit(main())
