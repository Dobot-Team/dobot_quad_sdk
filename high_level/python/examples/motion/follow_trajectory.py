#!/usr/bin/env python3
"""8-point trajectory -> velocity string -> RobotClient."""
from __future__ import annotations

import os
import sys
import time

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..")))

from dobot_quad import Robot, Trajectory
from dobot_quad.motion.trajectory import MotionLimits, WaypointFollower


def main() -> int:
    points = [(i * 0.1, i * 0.05, 0.0, 0.0) for i in range(8)]
    traj = Trajectory.from_tuples(seq=1, stamp_ns=time.time_ns(), points=points)
    steps = WaypointFollower().follow(traj, MotionLimits(max_vx=0.5))
    payload = ";".join(f"{s.vx},{s.vy},{s.vyaw},{s.duration_s}" for s in steps) + ";"
    print(f"trajectory: {len(traj.points)} points, {len(steps)} steps")
    robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
    ok = robot.motion.velocity_sequence(payload)
    print(f"submit -> {'ok' if ok else 'failed'}")
    robot.close()
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
