#!/usr/bin/env python3
import sys
from dobot_quad import Robot

robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
target = sys.argv[2] if len(sys.argv) > 2 else "balance_stand"
ok = robot.motion.atomic(target) if target in {"twirl_jump", "diag_step", "hop_step", "groove", "bounce", "body_wave", "hip_circle", "head_circle"} else robot.motion.set_state(target)
print(f"Switching to: {target} -> {'ok' if ok else 'failed'}")
robot.close()
sys.exit(0 if ok else 1)
