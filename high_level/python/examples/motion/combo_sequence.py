#!/usr/bin/env python3
import sys
from dobot_quad import Robot

robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
ok = robot.motion.walk_forward(1.0)
ok = robot.motion.walk_backward(1.0) and ok
ok = robot.motion.rotate_left(90.0) and ok
ok = robot.motion.balance_pitch(15.0) and ok
ok = robot.motion.stand_down() and ok
print("Done." if ok else "Failed.")
robot.close()
sys.exit(0 if ok else 1)
