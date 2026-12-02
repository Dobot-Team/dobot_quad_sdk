#!/usr/bin/env python3
import sys
from dobot_quad import Robot

robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
direction = "right" if len(sys.argv) > 2 and sys.argv[2] == "1" else "left"
angle = float(sys.argv[3]) if len(sys.argv) > 3 else 90.0
ok = robot.motion.rotate(direction, angle) and robot.motion.circle(direction, 1)
print("Done." if ok else "Failed.")
robot.close()
sys.exit(0 if ok else 1)
