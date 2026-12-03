# Quick Start

This guide will help you run your first Dobot Quad SDK example program.

## 1. Prerequisites

Make sure you have completed the [Installation](installation.md) guide.

## 2. Running High-Level Examples

### Python

```bash
# High-level (Python)
python3 high_level/python/examples/state/list_motions.py <robot-ip:port>
python3 high_level/python/examples/state/current_state.py <robot-ip:port>
python3 high_level/python/examples/motion/walk_sequence.py <robot-ip:port>
```

### C++

```bash
# High-level (C++)
./build/cpp-sdk/bin/state/list_motions <robot-ip:port>
./build/cpp-sdk/bin/state/current_state <robot-ip:port>
./build/cpp-sdk/bin/motion/walk_sequence <robot-ip:port>
```

High-level examples require gRPC and a robot/mock. Video control returns an RTSP
URI; see the [High-Level API](../api/high_level.md#video).

## 3. Running Low-Level Examples

**Note: DDS Environment Required**

Make sure `CYCLONEDDS_URI` environment variable is set before running low-level examples.

```bash
cd low_level/python
python3 e4_imu_state_sub.py
```

### [Important] Shutdown Robot Controller

Before using low-level motor control (E9), you **must** stop the robot's main control program:

```bash
# Python
python3 high_level/python/examples/system/kill_robot.py 192.168.5.2:50051

# C++
./build/cpp-sdk/bin/system/kill_robot 192.168.5.2:50051
```

This will: switch to PASSIVE state → wait 5 s → terminate controller processes.

**Warning: Important**

Required before low-level motor control (E9). Ensure the robot is in a safe position first.

## Next Steps

- [High-Level API](../api/high_level.md) - Explore high-level examples
- [Low-Level API](../api/low_level.md) - Explore low-level examples
