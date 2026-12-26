#!/usr/bin/env python3
"""Example 8b: Rotate in place and verify the achieved angle.

``rotate_deg`` / ``rotate_rad`` / ``rotate_to`` read the robot's yaw feedback and
keep correcting until the result is accurate, so you get a verifiable angle
instead of "fire and forget" (that is what ``e8_rotation.py`` demonstrates).

Usage:
    python e8b_rotate_feedback.py [server_address] [angle_deg]

    angle_deg: signed angle, positive = right/clockwise, negative = left (default 90)

The robot must be in a state that allows rotation (e.g. balance_stand / walk).
Run ``pip install -e .`` in high_level/python first so this repository is the one
being imported.
"""

import argparse
import math
import sys

from dobot_quad import RobotClient


def main():
    ap = argparse.ArgumentParser(
        description="Rotate in place and verify the achieved angle (closed loop)"
    )
    ap.add_argument("addr", nargs="?", default="192.168.5.2:50051", help="robot gRPC address")
    ap.add_argument("angle", nargs="?", type=float, default=90.0,
                    help="signed angle in degrees, positive = right/clockwise (default 90)")
    ap.add_argument("--tol", type=float, default=0.1,
                    help="allowed error in rad (default 0.1 ~= 5.73 deg)")
    args = ap.parse_args()

    angle = args.angle
    robot = RobotClient(args.addr)
    robot.enable_safety_ready()

    # 1) Read the yaw the feedback loop uses (median of several samples).
    yaw0 = robot.get_yaw_rad()
    if yaw0 is None:
        print("No yaw feedback from the robot: check the state / firmware.")
        return 1
    print(f"Current yaw: {math.degrees(yaw0):.2f} deg")

    # 2) Turn by a signed angle; the call returns after the residual is corrected.
    print(f"Rotating {angle:+.1f} deg (tol = {args.tol} rad ~= {math.degrees(args.tol):.2f} deg) ...")
    res = robot.rotate_deg(angle, tol=args.tol)
    print(f"  {res}")  # RotateResult: target / achieved / error / attempts / time
    if not res.ok:
        print(f"  Rotation did not reach the tolerance: {res.message}")
        return 1

    # 3) The same thing in radians (useful when your math is in SI units).
    back = robot.rotate_rad(-math.radians(angle), tol=args.tol)
    print(f"Rotated back: error {back.error_deg:+.2f} deg "
          f"({back.error_rad:+.4f} rad), {back.attempts} command(s), {back.elapsed_s:.2f} s")

    # 4) rotate_to(target_rad) turns to an absolute heading, taking the shortest path.
    #    print(robot.rotate_to(math.radians(180)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
