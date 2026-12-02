#!/usr/bin/env python3
"""Poll IMU from RobotClient and correct tilt with balance_roll."""
from __future__ import annotations

import os
import sys
import time

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..")))

from dobot_quad import Robot
from types import SimpleNamespace
from dobot_quad.motion.balance import BalanceConfig, BalanceController


def main() -> int:
    robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
    ctrl = BalanceController(BalanceConfig(kp=0.8, trigger_deg=3.0, cooldown_s=0.5))
    for _ in range(20):
        res = robot.state.telemetry()
        if res.success:
            rpy = list(res.robot_state.ori_body)
            state = SimpleNamespace(imu=SimpleNamespace(rpy_rad=tuple(rpy[:3])))
            cmd = ctrl.update(state, now_ns=time.time_ns())
            if cmd:
                value = float(cmd.param("value", 0.0))
                duration = float(cmd.param("duration", 1.0))
                if cmd.action == "balance_roll":
                    robot.motion.balance_roll(value, duration)
                else:
                    robot.motion.balance_pitch(value, duration)
                print(f"{cmd.action} -> {value:.2f}")
        time.sleep(0.1)
    robot.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
