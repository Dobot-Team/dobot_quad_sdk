# Dobot Quad SDK 使用文档

面向使用 C++ / Python 控制 Dobot 四足机器人的开发者。

- 适用范围：`MINI_QUAD`（点足）、`MINI_QUAD_WHEEL`（轮足）
- 传输：gRPC `:50051`
- 视频：只控制 RTSP 流地址，不取帧、不解码
- 当前版本：基础能力版（不含 arbiter / 优先级 / 软件安全门）

> 实机使用前请确认：硬件急停可用、场地清空、同一时间只运行一个客户端。

---

## 1. 安装与构建

### C++

依赖：

- CMake >= 3.16
- C++17 编译器
- gRPC / protobuf
- pthread

```bash
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=ON
cmake --build build/cpp-sdk -j
```

产物：

| Target | 内容 |
|---|---|
| `dobot_quad_client` | 对外 client 静态库 |
| `dobot_quad_capabilities` | contracts / IO / motion 算法 |
| `list_motions`、`walk_sequence` 等 | 示例程序 |

在自己的 CMake 工程中使用：

```cmake
add_subdirectory(high_level/cpp)
target_link_libraries(your_app PRIVATE dobot_quad_client)
```

### Python

```bash
bash high_level/python/install.sh
```

Python >= 3.10。

---

## 2. 最小示例

### C++

```cpp
#include <iostream>

#include "dobot_quad/robot.h"

int main() {
  dobot_quad::Robot robot("192.168.5.2:50051");

  robot.config().set_speed_ratio(10);
  robot.config().set_obstacle_avoidance(true);

  const bool ok = robot.motion().walk_forward(0.2f);
  std::cout << (ok ? "ok" : "failed") << "\n";

  robot.motion().passive();
  return 0;
}
```

### Python

```python
from dobot_quad import Robot

with Robot("192.168.5.2:50051") as robot:
    robot.config.set_speed_ratio(10)
    robot.config.set_obstacle_avoidance(True)

    print(robot.motion.walk_forward(0.2))

    robot.motion.passive()
```

---

## 3. 统一 API

### C++

```cpp
dobot_quad::Robot robot(address);

robot.state()   // motions / name / telemetry / robot_type
robot.motion()  // 状态、行走、旋转、速度、平衡、编舞
robot.config()  // speed ratio / obstacle avoidance
robot.led()     // 腿灯
robot.video()   // RTSP 地址控制
```

### Python

```python
robot.state
robot.motion
robot.config
robot.led
robot.video
```

### 3.1 State

| C++ | Python | 说明 |
|---|---|---|
| `robot.state().motions()` | `robot.state.motions()` | 可用动作与参数 |
| `robot.state().name()` | `robot.state.name()` | 当前 FSM 状态 |
| `robot.state().telemetry()` | `robot.state.telemetry()` | 关节、body、接触力 |
| `robot.state().robot_type()` | — | `miniQuad` / `miniQuadW` |

C++ `motions()` 返回 `std::vector<MotionInfo>`；Python 返回原始 gRPC response
（`res.motions` / `res.descriptions`）。

### 3.2 Motion

```cpp
robot.motion().set_state("balance_stand");
robot.motion().walk_forward(0.5f);
robot.motion().walk_backward(0.5f);
robot.motion().move_left(0.5f);
robot.motion().move_right(0.5f);
robot.motion().rotate_left(90.0f);
robot.motion().rotate_right(45.0f);
robot.motion().line_walk(0, 1.0f);             // 0=前 1=后 2=左 3=右
robot.motion().velocity_sequence("0.3,0,0,1;");
robot.motion().balance_pitch(15.0f, 2.0f);
robot.motion().balance_sequence({...});
robot.motion().atomic("twirl_jump");
robot.motion().passive();
```

Python：

```python
robot.motion.walk_forward(0.5)
robot.motion.line_walk(0, 1.0)
robot.motion.rotate_left(90.0)
robot.motion.velocity_sequence("0.3,0,0,1;")
robot.motion.balance_roll(10.0, 2.0)
robot.motion.atomic("twirl_jump")
robot.motion.passive()
```

C++ 动作返回 `bool`；Python 也统一返回 `bool`。

### 3.3 Config

```cpp
robot.config().set_speed_ratio(50);
robot.config().set_obstacle_avoidance(true);
```

Python：

```python
robot.config.set_speed_ratio(50)
robot.config.set_obstacle_avoidance(True)
```

速度比范围 `[10, 100]`。

### 3.4 LED

```cpp
robot.led().set_leg(dobot_quad::Leg::kFl, 255, 0, 0);
robot.led().set_all(dobot_quad::Color::kCyan, 128);
robot.led().reset();
```

Python：

```python
from dobot_quad import Color, Leg
robot.led.set_leg(Leg.FL, 255, 0, 0)
robot.led.set_all(Color.CYAN, 128)
robot.led.reset()
```

### 3.5 Video

只负责打开/关闭机器人视频流，返回 RTSP 地址。

```cpp
#include "video/video_manager.h"

auto& video = robot.video().manager();
const auto uri = video.open(robot::video::CameraId::FrontRgb);
video.close_all();
```

Python：

```python
from dobot_quad import CameraId
uri = robot.video.open(CameraId.FRONT_RGB)
robot.video.close_all()
```

需要机器人视频服务可达；否则 `open()` 会报 `port_unreachable`。

### 3.6 软件急停

当前 controller 的 `PASSIVE` 是“二次确认”语义：

- 第一次 `estop()`：进入 `PASSIVE`
- 第二次 `clear_estop()`：`PASSIVE -> READY`
- 然后才能 `balance_stand` / `walk`

C++：

```cpp
robot.estop();        // PASSIVE
robot.clear_estop();  // READY
robot.motion().set_state("balance_stand");
```

Python：

```python
robot.estop()
robot.clear_estop()
robot.motion.set_state("balance_stand")
```

`clear_estop()` 只在状态为 `PASSIVE` 时有效，否则返回 `false`。
`estop()` 是软件 passive，不是硬件急停；安全场景请使用硬件急停。

### 3.7 动作进度

C++：

```cpp
robot.on_progress([](const dobot_quad::Progress& p) {
  std::cout << p.current_index << "/" << p.total_motions
            << " " << p.motion_id << " " << p.state << "\n";
});
```

Python：

```python
robot.on_progress(lambda p: print(p.current_index, p.motion_id, p.state))
```

`Progress` 字段：

```text
current_index / total_motions / motion_id / state / is_final / success / message
```

---

## 4. 示例

C++：

```bash
./build/cpp-sdk/bin/state/list_motions <ip>
./build/cpp-sdk/bin/state/current_state <ip>
./build/cpp-sdk/bin/state/telemetry <ip>
./build/cpp-sdk/bin/state/config <ip>
./build/cpp-sdk/bin/motion/line_walk <ip> 0 0.2
./build/cpp-sdk/bin/motion/rotation <ip> 0 90
./build/cpp-sdk/bin/motion/balance_monitor <ip>
./build/cpp-sdk/bin/io/led <ip>
./build/cpp-sdk/bin/io/video <ip>
```

Python：

```bash
python high_level/python/examples/state/list_motions.py <ip>
python high_level/python/examples/motion/line_walk.py <ip> 0 0.2
python high_level/python/examples/motion/balance_monitor.py <ip>
python high_level/python/examples/io/led.py <ip>
```

所有示例都需要 gRPC + 机器人/mock。`io/video` 还需要视频服务。

---

## 5. 安全与限制

当前版本**没有 arbiter / 优先级 / 软件安全门**，只依赖机器人内置避障和硬件急停。

- 同一时间只运行一个客户端；
- 首次实机从 `speed_ratio=10`、0.1–0.2 m 开始；
- 先验证 `passive()`，再跑动作；
- 不要在 `combo_sequence` 或连续动作时离开现场；
- 动作 RPC 默认 10 分钟超时，查询/配置 10 秒；
- `estop`/`passive()` 是停止 backend，不是带粘滞状态的安全急停。

---

## 6. 错误码

bool API 失败后，用 `last_error()` 读取原因。

C++：

```cpp
if (!robot.motion().walk_forward(0.5f)) {
  const auto& e = robot.last_error();
  std::cerr << dobot_quad::to_string(e.code) << ": " << e.message << "\n";
}
```

Python：

```python
if not robot.motion.walk_forward(0.5):
    e = robot.last_error
    print(e.code, e.message)
```

| 错误码 | 含义 |
|---|---|
| `OK` | 成功 |
| `INVALID_ARGUMENT` | 参数非法 |
| `NOT_CONNECTED` | 3 秒内连不上机器人 |
| `TIMEOUT` | RPC 超时 |
| `RPC_FAILED` | gRPC 其他失败 |
| `STATE_NOT_READY` | 当前状态不允许该动作 |
| `MOTION_REJECTED` | 动作被拒绝/中断 |
| `MOTION_FAILED` | 动作执行失败 |
| `UNSUPPORTED` | 当前机型不支持 |
| `VIDEO_UNAVAILABLE` | 视频端口不可达 |
| `INTERNAL` | SDK 内部错误 |

## 7. 常见问题

**连接失败 / RPC error**

检查地址、端口 `50051`、机器人与本机网络、gRPC 服务是否启动。

**`video` 报 `port_unreachable`**

视频服务（RTSP/gControll/go2rtc）不可达；只影响视频，不影响 motion。

**动作返回 false**

看返回 message / progress；常见是机器人未 ready、速度比非法、动作参数越界、网络超时。

**能不能多进程同时控制？**

当前不建议。没有 arbiter，多个客户端会互相覆盖命令。
