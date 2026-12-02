#!/usr/bin/env python3
import sys
from dobot_quad import Robot

robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
direction = int(sys.argv[2]) if len(sys.argv) > 2 else 0
distance = float(sys.argv[3]) if len(sys.argv) > 3 else 0.5
ok = robot.motion.line_walk(direction, distance)
print("Done." if ok else "Failed.")
robot.close()
sys.exit(0 if ok else 1)
