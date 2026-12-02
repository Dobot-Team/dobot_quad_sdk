#!/usr/bin/env python3
import sys
from dobot_quad import CameraId, Robot

robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
try:
    print(f"RTSP address: {robot.video.open(CameraId.FRONT_RGB)}")
finally:
    robot.video.close_all()
    robot.close()
