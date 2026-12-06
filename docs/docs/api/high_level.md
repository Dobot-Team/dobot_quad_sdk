# High-Level API Reference

High-level control goes through gRPC (`:50051`). One `Robot` exposes
`state()`, `motion()`, `config()`, `led()`, and `video()`.

The low-level DDS API remains separate; this page covers gRPC only.

## Install

Python:

```bash
bash high_level/python/install.sh
```

C++:

```bash
sudo apt-get install -y libgrpc++-dev protobuf-compiler-grpc libprotobuf-dev pkg-config
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=ON
cmake --build build/cpp-sdk -j
```

## Quick Start

C++:

```cpp
#include "dobot_quad/robot.h"

dobot_quad::Robot robot("192.168.5.2:50051");
robot.config().set_speed_ratio(10);
robot.config().set_obstacle_avoidance(true);
robot.motion().walk_forward(0.2f);
```

Python:

```python
from dobot_quad import Robot

with Robot("192.168.5.2:50051") as robot:
    robot.config.set_speed_ratio(10)
    robot.config.set_obstacle_avoidance(True)
    robot.motion.walk_forward(0.2)
```

## State

C++:

```cpp
auto motions = robot.state().motions();       // std::vector<MotionInfo>
std::string name = robot.state().name();      // current FSM state
auto telemetry = robot.state().telemetry();   // joints / body
```

Python:

```python
res = robot.state.motions()       # raw gRPC response
name = robot.state.name()
res = robot.state.telemetry()     # raw gRPC response
```

## Motion

C++:

```cpp
robot.motion().set_state("balance_stand");
robot.motion().walk_forward(0.5f);
robot.motion().walk_backward(0.5f);
robot.motion().move_left(0.5f);
robot.motion().move_right(0.5f);
robot.motion().rotate_left(90.0f);
robot.motion().rotate_right(45.0f);
robot.motion().line_walk(0, 1.0f);       // 0=front 1=back 2=left 3=right
robot.motion().velocity_sequence("0.3,0,0,1;");
robot.motion().balance_pitch(15.0f, 2.0f);
robot.motion().atomic("twirl_jump");
robot.motion().passive();
```

Python:

```python
robot.motion.set_state("balance_stand")
robot.motion.walk_forward(0.5)
robot.motion.line_walk(0, 1.0)
robot.motion.rotate_left(90.0)
robot.motion.velocity_sequence("0.3,0,0,1;")
robot.motion.balance_roll(10.0, 2.0)
robot.motion.atomic("twirl_jump")
robot.motion.passive()
```

All motion calls return `bool`. On failure:

```cpp
const auto& e = robot.last_error();
std::cerr << dobot_quad::to_string(e.code) << ": " << e.message << "\n";
```

```python
print(robot.last_error.code, robot.last_error.message)
```

### Argument boundaries

Invalid names throw (`std::invalid_argument` in C++, `ValueError` in Python);
numeric values are clamped instead of rejected. The temporary speed ratio is
restored after the call, including when the motion fails.

| Argument | Range / values | Out of range |
|---|---|---|
| `line_walk` direction | `0` front, `1` back, `2` left, `3` right | throws |
| `rotate` direction | `0`/`1` or `"left"`/`"right"` (case-insensitive) | throws |
| `circle` turns | `1`-`10` | clamped; invalid direction throws |
| distance | `0`-`3` m | clamped |
| angle | `0`-`3600` deg; `rotate_walk` uses `-180`-`180` | clamped |
| `speed_ratio` | `10`-`100` | clamped |
| gait | `walk`, `flying_trot`, `wheel_loco` | throws |
| balance value | pitch/yaw ±11.5°, roll ±17°, height `-0.08`-`0` m | clamped |
| balance duration | `0.5`-`5` s | clamped |
| pose duration | `1`-`5` s | clamped |

## Config

```cpp
robot.config().set_speed_ratio(50);
robot.config().set_obstacle_avoidance(true);
```

```python
robot.config.set_speed_ratio(50)
robot.config.set_obstacle_avoidance(True)
```

Speed ratio range: `[10, 100]`.

## LED

```cpp
robot.led().set_leg(dobot_quad::Leg::kFl, 255, 0, 0);
robot.led().set_all(dobot_quad::Color::kCyan, 128);
robot.led().reset();
```

```python
from dobot_quad import Color, Leg

robot.led.set_leg(Leg.FL, 255, 0, 0)
robot.led.set_all(Color.CYAN, 128)
robot.led.reset()
```

## Video

`video` only controls the RTSP stream and returns its URI; it does not carry
video over gRPC.

```cpp
const auto uri = robot.video().manager().open(robot::video::CameraId::FrontRgb);
robot.video().manager().close_all();
```

```python
from dobot_quad import CameraId

uri = robot.video.open(CameraId.FRONT_RGB)
robot.video.close_all()
```

## Progress

```cpp
robot.on_progress([](const dobot_quad::Progress& p) {
  // p.current_index / p.total_motions / p.motion_id / p.state / p.is_final
});
```

```python
robot.on_progress(lambda p: print(p.current_index, p.motion_id, p.state))
```

## Software E-Stop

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

`estop()` is a software passive stop, not the hardware e-stop. The controller
needs the second `clear_estop()` call to leave `PASSIVE`.

## Error Codes

| Code | Meaning |
|---|---|
| `OK` | success |
| `INVALID_ARGUMENT` | bad argument |
| `NOT_CONNECTED` | endpoint unreachable within 3 s |
| `TIMEOUT` | RPC deadline exceeded |
| `RPC_FAILED` | other gRPC failure |
| `STATE_NOT_READY` | state does not allow the action |
| `MOTION_REJECTED` | rejected / interrupted |
| `MOTION_FAILED` | controller reported failure |
| `UNSUPPORTED` | unsupported by this robot |
| `VIDEO_UNAVAILABLE` | video port unreachable |
| `INTERNAL` | SDK internal error |

## Examples

```text
high_level/cpp/examples/state/list_motions.cpp
high_level/cpp/examples/state/current_state.cpp
high_level/cpp/examples/motion/walk_sequence.cpp
high_level/cpp/examples/motion/line_walk.cpp
high_level/cpp/examples/io/led.cpp
high_level/cpp/examples/system/estop.cpp

high_level/python/examples/state/list_motions.py
high_level/python/examples/state/current_state.py
high_level/python/examples/motion/walk_sequence.py
high_level/python/examples/motion/line_walk.py
high_level/python/examples/io/led.py
high_level/python/examples/system/estop.py
```

The old `e1`–`e12` names are gone. See
[`high_level/cpp/examples/README.md`](../../../high_level/cpp/examples/README.md)
for the full mapping.

## Boundaries

- Wi-Fi is a gRPC control link; DDS sensor data requires wired Ethernet.
- `video` media is RTSP (`:8554`), not gRPC.
- Optional backpack camera / lidar is not part of the base SDK.
