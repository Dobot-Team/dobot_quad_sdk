#!/usr/bin/env python3
"""Start the camera stream and keep it open for a player.

Usage: video.py [robot-ip:port]
Play the printed RTSP URI with ffplay/VLC, then press Enter here.
"""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..")))

from dobot_quad import CameraId, Robot


def main() -> int:
    robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
    try:
        uri = robot.video.open(CameraId.FRONT_RGB)
        print(f"RTSP address: {uri}")
        print(f"  ffplay -rtsp_transport tcp '{uri}'")
        input("Press Enter to close the stream...")
    finally:
        robot.video.close_all()
        robot.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
