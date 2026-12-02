#!/usr/bin/env python3
import sys
from dobot_quad import Robot

robot = Robot(sys.argv[1] if len(sys.argv) > 1 else "192.168.5.2:50051")
res = robot.state.motions()
print(f"Available motions ({len(res.motions)}):")
for m in res.motions:
    print(f"  [{m.motion_id}] {res.descriptions.get(m.motion_id, '')}")
    for p in m.parameters:
        print(f"      {p.key}")
robot.close()
