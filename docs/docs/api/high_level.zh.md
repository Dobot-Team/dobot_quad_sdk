# 高层 API 参考

高层控制走 gRPC（`:50051`）。一个 `Robot` 暴露
`state()`、`motion()`、`config()`、`led()`、`video()`。

底层 DDS 接口独立；本页只讲 gRPC。

## 安装

Python：

```bash
bash high_level/python/install.sh
```

C++：

```bash
sudo apt-get install -y libgrpc++-dev protobuf-compiler-grpc libprotobuf-dev pkg-config
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=ON
cmake --build build/cpp-sdk -j
```

## 快速开始

C++：

```cpp
#include "dobot_quad/robot.h"

dobot_quad::Robot robot("192.168.5.2:50051");
robot.config().set_speed_ratio(10);
robot.config().set_obstacle_avoidance(true);
robot.motion().walk_forward(0.2f);
```

Python：

```python
from dobot_quad import Robot

with Robot("192.168.5.2:50051") as robot:
    robot.config.set_speed_ratio(10)
    robot.config.set_obstacle_avoidance(True)
    robot.motion.walk_forward(0.2)
```

## State

C++：

```cpp
auto motions = robot.state().motions();       // std::vector<MotionInfo>
std::string name = robot.state().name();      // 当前 FSM 状态
auto telemetry = robot.state().telemetry();   // 关节 / body / 接触力
```

Python：

```python
res = robot.state.motions()       # 原始 gRPC response
name = robot.state.name()
res = robot.state.telemetry()     # 原始 gRPC response
```

## Motion

C++：

```cpp
robot.motion().set_state("balance_stand");
robot.motion().walk_forward(0.5f);
robot.motion().walk_backward(0.5f);
robot.motion().move_left(0.5f);
robot.motion().move_right(0.5f);
robot.motion().rotate_left(90.0f);
robot.motion().rotate_right(45.0f);
robot.motion().line_walk(0, 1.0f);       // 0=前 1=后 2=左 3=右
robot.motion().velocity_sequence("0.3,0,0,1;");
robot.motion().balance_pitch(15.0f, 2.0f);
robot.motion().atomic("twirl_jump");
robot.motion().passive();
```

Python：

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

所有动作返回 `bool`。失败时：

```cpp
const auto& e = robot.last_error();
std::cerr << dobot_quad::to_string(e.code) << ": " << e.message << "\n";
```

```python
print(robot.last_error.code, robot.last_error.message)
```

## Config

```cpp
robot.config().set_speed_ratio(50);
robot.config().set_obstacle_avoidance(true);
```

```python
robot.config.set_speed_ratio(50)
robot.config.set_obstacle_avoidance(True)
```

速度比范围：`[10, 100]`。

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

`video` 只控制 RTSP 流并返回地址，不通过 gRPC 传视频。

```cpp
const auto uri = robot.video().manager().open(robot::video::CameraId::FrontRgb);
robot.video().manager().close_all();
```

```python
from dobot_quad import CameraId

uri = robot.video.open(CameraId.FRONT_RGB)
robot.video.close_all()
```

## 进度

```cpp
robot.on_progress([](const dobot_quad::Progress& p) {
  // p.current_index / p.total_motions / p.motion_id / p.state / p.is_final
});
```

```python
robot.on_progress(lambda p: print(p.current_index, p.motion_id, p.state))
```

## 软件急停

```cpp
robot.estop();        // PASSIVE
robot.clear_estop();  // READY（仅 PASSIVE 有效）
robot.motion().set_state("balance_stand");
```

```python
robot.estop()
robot.clear_estop()
robot.motion.set_state("balance_stand")
```

`estop()` 是软件 passive，不是硬件急停。当前 controller 需要第二次
`clear_estop()` 才能离开 `PASSIVE`。

## 错误码

| 错误码 | 含义 |
|---|---|
| `OK` | 成功 |
| `INVALID_ARGUMENT` | 参数非法 |
| `NOT_CONNECTED` | 3 秒内连不上机器人 |
| `TIMEOUT` | RPC 超时 |
| `RPC_FAILED` | 其他 gRPC 失败 |
| `STATE_NOT_READY` | 当前状态不允许该动作 |
| `MOTION_REJECTED` | 动作被拒绝/中断 |
| `MOTION_FAILED` | 控制器返回失败 |
| `UNSUPPORTED` | 当前机型不支持 |
| `VIDEO_UNAVAILABLE` | 视频端口不可达 |
| `INTERNAL` | SDK 内部错误 |

## 示例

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

旧的 `e1`–`e12` 名字已去掉。完整映射见
[`high_level/cpp/examples/README.zh-CN.md`](../../../high_level/cpp/examples/README.zh-CN.md)。

## 边界

- Wi-Fi 是 gRPC 控制链路；DDS 传感器数据需要有线。
- `video` 媒体是 RTSP（`:8554`），不走 gRPC。
- 选装背包相机 / 雷达不属于基础 SDK。
