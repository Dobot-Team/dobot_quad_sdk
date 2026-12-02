#!/usr/bin/env python3
import sys
from dobot_quad import Robot

robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
print(f"speed ratio: {robot.config.speed_ratio()}")
robot.config.set_speed_ratio(10)
print(f"speed ratio after set: {robot.config.speed_ratio()}")
robot.config.set_obstacle_avoidance(True)
print(f"obstacle avoidance: {robot.config.obstacle_avoidance()}")
robot.close()
