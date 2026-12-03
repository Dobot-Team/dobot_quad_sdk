<div align="center">

<img src="assets/cover.png" alt="Dobot Quad SDK" style="max-width: 400px; margin-bottom: 20px;" />

<h1>Dobot Quad SDK</h1>

**Quadruped Robot Development Kit**  
High-performance robot control via CycloneDDS & gRPC  
Supports both legged and wheel-legged configurations

[简体中文](README.zh-CN.md) · [English](README.md) · [📖 High-Level Docs](docs/docs/api/high_level.md) · [📖 Low-Level Docs](docs/docs/api/low_level.md)

[![Platform](https://img.shields.io/badge/Platform-Linux-blue?style=flat-square)](https://www.linux.org/)
[![Architecture](https://img.shields.io/badge/Arch-x86__64%20%7C%20ARM64-green?style=flat-square)](https://github.com)
[![Language](https://img.shields.io/badge/Language-C%2B%2B%20%7C%20Python-orange?style=flat-square)](https://github.com)
[![License](https://img.shields.io/badge/License-MIT-yellow?style=flat-square)](LICENSE)

</div>

---

## Quick Start

### Prerequisites

- **OS**: Ubuntu 22.04; macOS 13+ for high-level C++/Python (low-level DDS remains Linux-only)
- **Python**: 3.10+, **CMake**: 3.16+, **Compiler**: GCC/G++ 9+
- **OpenCV**: 4.5.4 (tested)

### Network Connection

| Method                                    | Robot IP      | Subnet                            | Notes                        |
| ----------------------------------------- | ------------- | --------------------------------- | ---------------------------- |
| **Wired** (Ethernet)                      | `192.168.5.2` | Set your PC to `192.168.5.xxx/24` | Required for DDS (low-level) |
| **WiFi** (`Rover-*`, password `12345678`) | `192.168.1.6` | Auto                              | gRPC (high-level) only       |

### Installation

#### High-Level Control (gRPC)

**Python:**

```bash
# from the repository root
bash high_level/python/install.sh
# already installed: prints path and skips; --force reinstalls
```

**C++:**

```bash
sudo apt-get install -y libgrpc++-dev protobuf-compiler-grpc libprotobuf-dev pkg-config
cmake -S high_level/cpp -B high_level/cpp/build -DDOBOT_QUAD_WITH_GRPC=ON
cmake --build high_level/cpp/build -j
```

This builds the `dobot_quad_client` library and the examples under
`high_level/cpp/examples/`.

#### High-Level SDK API

One `Robot` exposes `state()`, `motion()`, `config()`, `led()`, and `video()`.

**C++:**

```cpp
#include "dobot_quad/robot.h"

dobot_quad::Robot robot("192.168.5.2:50051");
robot.config().set_speed_ratio(10);
robot.config().set_obstacle_avoidance(true);
robot.motion().walk_forward(0.2f);
```

**Python:**

```python
from dobot_quad import Robot

with Robot("192.168.5.2:50051") as robot:
    robot.config.set_speed_ratio(10)
    robot.config.set_obstacle_avoidance(True)
    robot.motion.walk_forward(0.2)
```

Progress callback:

```cpp
robot.on_progress([](const dobot_quad::Progress& p) {
  // p.current_index / p.total_motions / p.motion_id / p.state / p.is_final
});
```

```python
robot.on_progress(lambda p: print(p.current_index, p.motion_id, p.state))
```

#### Low-Level Control (DDS)

> ⚠️ DDS only works over **wired** Ethernet (`192.168.5.0/24`).

**Install DDS middleware:**

```bash
cd dist
sudo dpkg -i dds-middleware-with-thirdparty*.deb
export CYCLONEDDS_HOME="/usr/local/"
```

**Python:**

```bash
sudo apt install -y cyclonedds-dev
cd dist && pip install dds_middleware_python-*.whl
pip install cyclonedds opencv-python
```

**C++:**

```bash
sudo apt install -y libboost-dev libopencv-dev libyaml-cpp-dev cmake build-essential
cd low_level/cpp && mkdir -p build && cd build
cmake .. && make -j
```

**Configure DDS network interface** — edit [cyclonedds.xml](cyclonedds.xml), replace `<USER_PORT_INTERFACE>` with your interface name such as `enp2s0`:

```xml
<NetworkInterfaces>"enp2s0"</NetworkInterfaces>
```

```bash
export CYCLONEDDS_URI=file://$(pwd)/cyclonedds.xml
cyclonedds ps   # verify
```

---

## Running Examples

```bash
# High-level (Python) - grouped by domain
python3 high_level/python/examples/state/list_motions.py <robot-ip:port>
python3 high_level/python/examples/state/current_state.py <robot-ip:port>
python3 high_level/python/examples/motion/walk_sequence.py <robot-ip:port>
python3 high_level/python/examples/motion/line_walk.py <robot-ip:port> 0 0.2
python3 high_level/python/examples/io/led.py <robot-ip:port>
python3 high_level/python/examples/system/estop.py <robot-ip:port>

# High-level (C++)
./high_level/cpp/build/bin/state/list_motions <robot-ip:port>
./high_level/cpp/build/bin/state/current_state <robot-ip:port>
./high_level/cpp/build/bin/motion/line_walk <robot-ip:port> 0 0.2
./high_level/cpp/build/bin/motion/balance_sequence <robot-ip:port>
./high_level/cpp/build/bin/system/estop <robot-ip:port>

# Low-level (requires DDS env configured)
export CYCLONEDDS_URI=file://$(pwd)/cyclonedds.xml
cd low_level/python
python3 e4_imu_state_sub.py
```

---

## Docker (Optional)

```bash
docker build -t quad_sdk:latest .
docker run -it --network host quad_sdk:latest
```

Inside the container, configure DDS as above:

```bash
cd /root/dobot_quad_sdk
vim cyclonedds.xml
export CYCLONEDDS_URI=file:///root/dobot_quad_sdk/cyclonedds.xml
```

---

## Data and Network Boundaries

The SDK deliberately separates **control**, **video**, and **sensor data**:

| Path | Transport | Default port | Wired | Wi-Fi | Covered by this SDK |
|---|---|---|---|---|---|
| State / motion / config / LED / e-stop | gRPC | `50051` | Yes | Yes | Yes |
| Video control (`open` / `close`) | gRPC + RTSP control | `50051` | Yes | Depends on media ports | Yes |
| Video media (H.264/H.265) | RTSP / RTP | `8554` | Yes | Only if reachable | Returned as a URI; player owns media |
| Video status API | HTTP | `1984` | Yes | Only if reachable | Used by the video manager |
| IMU / joints / battery / camera / audio | DDS | - | Yes | No | Low-level only |
| Optional backpack camera / lidar | Backpack-specific | - | Backpack-dependent | Backpack-dependent | **Not part of the base SDK yet** |

Key rules:

- Wi-Fi is a **gRPC control link**, not a DDS link.
- `video.open()` returns an RTSP URI. It does not tunnel video through gRPC.
- If `8554`/`1984` are blocked on Wi-Fi, video fails with `port_unreachable`; motion is unaffected.
- The base SDK only describes sensors present on the stock robot. Do not assume a backpack sensor exists on every robot.

### Optional Backpack

A robot may be fitted with an optional backpack carrying extra cameras and lidar.
Those devices are **not present on the base robot** and are not exposed by the
current base SDK.

For a backpack-equipped robot:

- Backpack camera/lidar topics and frames belong to the backpack package, not
  the base `CameraId` / low-level DDS set.
- Do not silently map a backpack camera to a base camera id.
- Treat the backpack as a separate capability set with its own DDS topics,
  stream URIs, and lifecycle.
- The base `state`/`motion` APIs remain valid; backpack data is additive.
- Add a new adapter/capability contract for each backpack sensor instead of
  widening the base `Robot` API with optional fields.

## Architecture

The SDK provides two independent control layers, each supporting C++ and Python:

### High-Level Control (gRPC)

Depends on the robot's main control program. Provides state machine management and motion planning:

| Feature                      | Description                                      |
| ---------------------------- | ------------------------------------------------ |
| Get Available Motions        | Query all motions and parameters                 |
| State Switch (Manual / Auto) | Follow state machine rules or auto-find path     |
| Velocity Sequence            | Send walking velocity commands                   |
| Robot State Query            | Joints, pose, battery, etc.                      |
| Balance Motion Control       | Posture control in balance stand (legged only)   |
| Composite Pose Control       | Dynamic & static pose (roll/pitch/yaw/height)    |
| LED Control                  | Per-leg RGB control with predefined colors       |
| Atomic Choreography          | Single-motion actions (twirl, groove, bounce...) |
| Wheel/Leg Mode Detection     | Check robot type via `is_quad_wheel()`           |
| Wheel Locomotion             | `wheel_loco()`, `change_mode()` for wheel-legged |
| Wheel-Specific Motions       | `drift()`, `climb()` (wheel-legged only)         |
| Software E-Stop              | `estop()` -> PASSIVE; `clear_estop()` -> READY   |
| Safety Handler               | Auto-recovery on Ctrl+C interruption             |
| Camera Video Streaming       | `robot.video.open()` returns an RTSP address      |

📖 [High-Level API Docs](docs/docs/api/high_level.md)

### Low-Level Control (DDS)

Does NOT depend on the main control program. Direct hardware access:

| Feature                 | Description                |
| ----------------------- | -------------------------- |
| Camera (RGB / Depth)    | Subscribe to image streams |
| IMU / Motor / Battery   | Real-time sensor data      |
| LED / Voice / Motor Cmd | Actuator control           |

📖 [Low-Level API Docs](docs/docs/api/low_level.md)

> ⚠️ Before using direct motor control (E9), you **must** stop the robot's main control program with the `kill_robot` tool. See below.

---

## Software E-Stop and Limits

```cpp
robot.estop();        // PASSIVE
robot.clear_estop();  // READY (only valid in PASSIVE)
robot.motion().set_state("balance_stand");
```

```python
robot.estop()
robot.clear_estop()
robot.motion.set_state("balance_stand")
```

`estop()` is a software passive stop, **not** the hardware e-stop. The current
controller needs the second `clear_estop()` call to leave PASSIVE.

Before walking, always verify the speed ratio:

```bash
./config <robot-ip:port>
```

If it does not read back as the requested value (for example 10), do not run
locomotion. This SDK does not include a safety arbiter; run one client at a
time and keep the hardware e-stop within reach.

## Safely Shutdown Robot Controller

```bash
# Python
python3 high_level/python/examples/system/kill_robot.py 192.168.5.2:50051

# C++
./high_level/cpp/build/bin/system/kill_robot 192.168.5.2:50051
```

This will: switch to PASSIVE state → wait 5 s → terminate controller processes.

⚠️ Required before low-level motor control (E9). Ensure the robot is in a safe position first.

---

## Project Structure

```
dobot_quad_sdk/
├── high_level/          # gRPC-based high-level control
│   ├── cpp/             # C++ client library + examples
│   └── python/          # pip-installable dobot_quad package + examples
├── low_level/           # DDS-based low-level control
│   ├── cpp/             # C++ subscribers/publishers + examples
│   └── python/          # Python subscribers/publishers + examples
├── resources/           # Robot URDF models (legged & wheel-legged)
├── docs/                # API documentation (MkDocs)
├── dist/                # Pre-built DDS middleware packages
└── utils/               # Utility scripts (audio convert, recovery)
```

---

## License

[MIT License](LICENSE)

<div align="center">
<sub>Built by Dobot Team</sub>
</div>
