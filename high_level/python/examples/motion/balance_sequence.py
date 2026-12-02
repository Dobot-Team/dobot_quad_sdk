#!/usr/bin/env python3
import sys
from dobot_quad import Robot

robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
ok = robot.motion.balance_sequence([
    ("balance_pitch", 15.0, 2.0, "dynamic"),
    ("balance_neutral", 0.0, 0.5, "dynamic"),
])
print("Done." if ok else "Failed.")
robot.close()
sys.exit(0 if ok else 1)
