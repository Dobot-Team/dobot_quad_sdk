#!/usr/bin/env python3
import sys
from dobot_quad import Robot

if input("Kill robot controller? (y/N): ").strip().lower() != "y":
    print("Aborted.")
    sys.exit(0)
robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
ok = robot.motion.kill()
robot.close()
sys.exit(0 if ok else 1)
