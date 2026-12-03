<div align="center">

<img src="assets/cover.png" alt="Dobot Quad SDK" style="max-width: 400px; margin-bottom: 20px;" />

<h1>Dobot Quad SDK</h1>

**四足机器人开发套件**  
基于 CycloneDDS & gRPC 的高性能机器人控制框架  
同时支持点足与轮足构型

[简体中文](README.zh-CN.md) · [English](README.md) · [📖 高层文档](docs/docs/api/high_level.zh.md) · [📖 底层文档](docs/docs/api/low_level.zh.md)

[![Platform](https://img.shields.io/badge/Platform-Linux-blue?style=flat-square)](https://www.linux.org/)
[![Architecture](https://img.shields.io/badge/Arch-x86__64%20%7C%20ARM64-green?style=flat-square)](https://github.com)
[![Language](https://img.shields.io/badge/Language-C%2B%2B%20%7C%20Python-orange?style=flat-square)](https://github.com)
[![License](https://img.shields.io/badge/License-MIT-yellow?style=flat-square)](LICENSE)

</div>

---

## 快速开始

### 环境要求

- **系统**: Ubuntu 22.04；macOS 13+ 可跑高层 C++/Python（底层 DDS 仍仅 Linux）
- **Python**: 3.10+, **CMake**: 3.16+, **编译器**: GCC/G++ 9+
- **OpenCV**: 4.5.4 (测试版本)

### 网络连接

| 方式                                  | 机器人 IP     | 子网配置                   | 说明                  |
| ------------------------------------- | ------------- | -------------------------- | --------------------- |
| **有线** (网线)                       | `192.168.5.2` | PC 设为 `192.168.5.xxx/24` | DDS（底层）必须用有线 |
| **WiFi** (`Rover-*`，密码 `12345678`) | `192.168.1.6` | 自动                       | 仅 gRPC（高层）可用   |

### 安装

#### 高层 (gRPC)

**Python：**

```bash
# 在仓库根目录执行
bash high_level/python/install.sh
# 已安装时只打印路径并跳过；--force 强制重装
```

**C++：**

```bash
sudo apt-get install -y libgrpc++-dev protobuf-compiler-grpc libprotobuf-dev pkg-config
cmake -S high_level/cpp -B high_level/cpp/build -DDOBOT_QUAD_WITH_GRPC=ON
cmake --build high_level/cpp/build -j
```

构建 `dobot_quad_client` 库和 `high_level/cpp/examples/` 下的示例。

#### 高层 SDK API

一个 `Robot` 统一暴露 `state()`、`motion()`、`config()`、`led()`、`video()`。

**C++：**

```cpp
#include "dobot_quad/robot.h"

dobot_quad::Robot robot("192.168.5.2:50051");
robot.config().set_speed_ratio(10);
robot.config().set_obstacle_avoidance(true);
robot.motion().walk_forward(0.2f);
```

**Python：**

```python
from dobot_quad import Robot

with Robot("192.168.5.2:50051") as robot:
    robot.config.set_speed_ratio(10)
    robot.config.set_obstacle_avoidance(True)
    robot.motion.walk_forward(0.2)
```

进度回调：

```cpp
robot.on_progress([](const dobot_quad::Progress& p) {
  // p.current_index / p.total_motions / p.motion_id / p.state / p.is_final
});
```

```python
robot.on_progress(lambda p: print(p.current_index, p.motion_id, p.state))
```

#### 底层控制层 (DDS)

> ⚠️ DDS 仅支持**有线**网络连接（`192.168.5.0/24`）。

**安装 DDS 中间件：**

```bash
cd dist
sudo dpkg -i dds-middleware-with-thirdparty*.deb
export CYCLONEDDS_HOME="/usr/local/"
```

**Python：**

```bash
sudo apt install -y cyclonedds-dev
cd dist && pip install dds_middleware_python-*.whl
pip install cyclonedds opencv-python
```

**C++：**

```bash
sudo apt install -y libboost-dev libopencv-dev libyaml-cpp-dev cmake build-essential
cd low_level/cpp && mkdir -p build && cd build
cmake .. && make -j
```

**配置 DDS 网络接口** — 编辑 [cyclonedds.xml](cyclonedds.xml)，将 `<USER_PORT_INTERFACE>` 替换为你的网卡名：

```xml
<NetworkInterfaces>"enp2s0"</NetworkInterfaces>
```

```bash
export CYCLONEDDS_URI=file://$(pwd)/cyclonedds.xml
cyclonedds ps   # 验证
```

---

## 运行示例

```bash
# 高层控制 (Python) - 按领域分组
python3 high_level/python/examples/state/list_motions.py <robot-ip:port>
python3 high_level/python/examples/state/current_state.py <robot-ip:port>
python3 high_level/python/examples/motion/walk_sequence.py <robot-ip:port>
python3 high_level/python/examples/motion/line_walk.py <robot-ip:port> 0 0.2
python3 high_level/python/examples/io/led.py <robot-ip:port>
python3 high_level/python/examples/system/estop.py <robot-ip:port>

# 高层控制 (C++)
./high_level/cpp/build/bin/state/list_motions <robot-ip:port>
./high_level/cpp/build/bin/state/current_state <robot-ip:port>
./high_level/cpp/build/bin/motion/line_walk <robot-ip:port> 0 0.2
./high_level/cpp/build/bin/motion/balance_sequence <robot-ip:port>
./high_level/cpp/build/bin/system/estop <robot-ip:port>

# 底层控制（需先配置 DDS 环境）
export CYCLONEDDS_URI=file://$(pwd)/cyclonedds.xml
cd low_level/python
python3 e4_imu_state_sub.py
```

---

## Docker（可选）

```bash
docker build -t quad_sdk:latest .
docker run -it --network host quad_sdk:latest
```

容器内配置 DDS：

```bash
cd /root/dobot_quad_sdk
vim cyclonedds.xml
export CYCLONEDDS_URI=file:///root/dobot_quad_sdk/cyclonedds.xml
```

---

## 数据与网络边界

SDK 刻意把 **控制、视频、传感器数据** 分开：

| 链路 | 传输 | 默认端口 | 有线 | Wi-Fi | 当前 SDK 覆盖 |
|---|---|---|---|---|---|
| 状态 / 运动 / 配置 / LED / 急停 | gRPC | `50051` | 可以 | 可以 | 是 |
| 视频控制（`open` / `close`） | gRPC + RTSP 控制 | `50051` | 可以 | 取决于媒体端口 | 是 |
| 视频媒体（H.264/H.265） | RTSP / RTP | `8554` | 可以 | 端口通才行 | 只返回 URI，播放器取流 |
| 视频状态接口 | HTTP | `1984` | 可以 | 端口通才行 | 视频管理器使用 |
| IMU / 关节 / 电池 / 相机 / 音频 | DDS | - | 可以 | 不行 | 仅底层 |
| 选装背包相机 / 雷达 | 背包专用 | - | 取决于背包 | 取决于背包 | **暂不属于基础 SDK** |

关键规则：

- Wi-Fi 是 **gRPC 控制链路**，不是 DDS 链路；
- `video.open()` 返回 RTSP 地址，不通过 gRPC 传输视频；
- Wi-Fi 下如果 `8554`/`1984` 不通，video 会报 `port_unreachable`，但不影响 motion；
- 基础 SDK 只描述本体已有的传感器，不能假设每台机器都有背包传感器。

### 选装背包

机器人可以选装背包，背包上会额外带相机、雷达等设备。这些设备
**不在基础本体上**，当前基础 SDK 也不提供对应接口。

对带背包的机器人：

- 背包相机/雷达的 topic、frame 属于背包包，不应塞进基础 `CameraId` 或底层 DDS 集合；
- 不要把背包相机静默映射成基础相机 ID；
- 背包应作为独立能力集，拥有自己的 DDS topic、流地址和生命周期；
- 基础 `state`/`motion` 仍然有效，背包数据是增量；
- 每个背包传感器新增独立 adapter / capability contract，不要用可选字段无限扩展基础 `Robot` API。

## 架构

SDK 提供两层独立的控制接口，均支持 C++ 和 Python：

### 高层 (gRPC)

依赖机器人主控程序，提供状态机管理和运动规划：

| 功能                  | 说明                                         |
| --------------------- | -------------------------------------------- |
| 获取可用动作          | 查询所有动作及参数                           |
| 状态切换（手动/自动） | 按状态机规则切换或自动寻路                   |
| 速度序列控制          | 发送行走速度指令                             |
| 机器人状态查询        | 关节、姿态、电池等                           |
| 平衡动作控制          | 平衡站立模式下的姿态控制（仅点足）           |
| 组合姿态控制          | 动态与静态姿态（横滚/俯仰/偏航/高度）       |
| 腿灯控制              | 单腿独立 RGB 控制，支持预定义颜色             |
| 原子编舞动作          | 单一编舞动作（转体、律动、弹跳等）           |
| 轮足/点足构型检测     | 通过 `is_quad_wheel()` 判断机器人类型        |
| 轮足运动模式          | `wheel_loco()`、`change_mode()` 切换运动模式 |
| 轮足专属动作          | `drift()`、`climb()` 等（仅轮足）             |
| 安全处理器            | Ctrl+C 中断时自动恢复                         |
| 视频流获取            | `robot.video.open()` 返回相机 RTSP 地址        |

📖 [高层控制 API 文档](docs/docs/api/high_level.zh.md)

### 底层控制层 (DDS)

不依赖主控程序，直接访问硬件：

| 功能                  | 说明           |
| --------------------- | -------------- |
| 相机（RGB / 深度）    | 订阅图像流     |
| IMU / 电机 / 电池     | 实时传感器数据 |
| LED / 语音 / 电机指令 | 执行器控制     |

📖 [底层控制 API 文档](docs/docs/api/low_level.zh.md)

> ⚠️ 使用底层电机控制 (E9) 前，**必须**先用 `kill_robot` 工具停止主控程序。见下文。

---

## 软件急停与限制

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
`clear_estop()` 才能离开 PASSIVE。

走路前必须确认速度比：

```bash
./config <robot-ip:port>
```

如果读回不是请求值（例如 10），不要跑运动。本 SDK 不含安全仲裁；
同一时间只运行一个客户端，并保持硬件急停在手边。

## 安全关闭机器人主控程序

```bash
# Python
python3 high_level/python/examples/system/kill_robot.py 192.168.5.2:50051

# C++
./high_level/cpp/build/bin/system/kill_robot 192.168.5.2:50051
```

执行流程：切换到 PASSIVE 状态 → 等待 5 秒 → 终止控制器进程。

⚠️ 底层电机控制 (E9) 前必须执行。请确保机器人处于安全位置。

---

## 项目结构

```
dobot_quad_sdk/
├── high_level/          # 基于 gRPC 的高层控制
│   ├── cpp/             # C++ 客户端库 + 示例
│   └── python/          # pip 可安装的 dobot_quad 包 + 示例
├── low_level/           # 基于 DDS 的底层控制
│   ├── cpp/             # C++ 订阅/发布 + 示例
│   └── python/          # Python 订阅/发布 + 示例
├── resources/           # 机器人 URDF 模型（点足 & 轮足）
├── docs/                # API 文档（MkDocs）
├── dist/                # 预编译 DDS 中间件包
└── utils/               # 实用脚本（音频转换、主控恢复）
```

---

## 许可证

[MIT 许可证](LICENSE)

<div align="center">
<sub>Built by Dobot Team</sub>
</div>
