#!/usr/bin/env python3
import sys
from dobot_quad import Color, Leg, Robot

robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
robot.led.set_leg(Leg.FL, 255, 0, 0)
robot.led.set_all(Color.CYAN, 128)
robot.led.reset()
print("LED demo complete.")
robot.close()
