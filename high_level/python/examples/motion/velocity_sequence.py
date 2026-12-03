#!/usr/bin/env python3
"""Finite velocity sequence over gRPC.

Usage: velocity_sequence.py [robot-ip:port] [1|2]
  1 = walk (default), 2 = flying_trot
Sequence: "vx,vy,vyaw,duration;..."
"""
import sys
from dobot_quad import Robot

robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
gait = "flying_trot" if len(sys.argv) > 2 and sys.argv[2] == "2" else "walk"
ok = robot.motion.velocity_sequence("0.5,0,0,2;0,0,0,1;", gait)
print("Done." if ok else "Failed.")
robot.close()
sys.exit(0 if ok else 1)
