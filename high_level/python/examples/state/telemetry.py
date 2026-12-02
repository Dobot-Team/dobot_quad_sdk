#!/usr/bin/env python3
import sys
from dobot_quad import Robot

robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
t = robot.state.telemetry()
print(f"state={t.current_state} speed={t.current_speed_ratio} oa={t.obstacle_avoidance_enabled}")
print(f"rpy={list(t.robot_state.ori_body)}")
print(f"jpos={list(t.robot_state.jpos_leg)}")
robot.close()
