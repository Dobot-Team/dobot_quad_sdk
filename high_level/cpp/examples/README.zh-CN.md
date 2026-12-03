# C++ 示例

所有示例都使用 `dobot_quad::Robot` 和编译好的 `dobot_quad_client`，需要
gRPC + 机器人/mock。先构建：

```bash
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=ON
cmake --build build/cpp-sdk -j
```

下文的 `<ip>` 替换成机器人地址，例如 `192.168.5.2:50051`。

## 命令

### 状态

```bash
./build/cpp-sdk/bin/state/list_motions <ip>
./build/cpp-sdk/bin/state/current_state <ip>
./build/cpp-sdk/bin/state/switch_state <ip> [状态|动作]
./build/cpp-sdk/bin/state/telemetry <ip>
./build/cpp-sdk/bin/state/config <ip>
```

`switch_state --help` 会列出可用状态和 atomic action。默认目标是
`balance_stand`。

### 运动

```bash
./build/cpp-sdk/bin/motion/walk_sequence <ip>
./build/cpp-sdk/bin/motion/follow_trajectory <ip>
./build/cpp-sdk/bin/motion/velocity_sequence <ip>
./build/cpp-sdk/bin/motion/line_walk <ip> [方向] [距离]
./build/cpp-sdk/bin/motion/rotation <ip> [方向] [角度]
./build/cpp-sdk/bin/motion/combo_sequence <ip>
./build/cpp-sdk/bin/motion/balance_sequence <ip>
./build/cpp-sdk/bin/motion/balance_monitor <ip>
```

- `line_walk` 方向：`0` 前、`1` 后、`2` 左、`3` 右；默认距离 `0.5m`。
- `rotation` 方向：`0` 左、`1` 右；默认角度 `90°`。旋转后还会执行 circle。
- `follow_trajectory` / `velocity_sequence` 发送 gRPC 速度段。
- `combo_sequence` 会连续执行多个动作，确保场地开阔。

### IO

```bash
./build/cpp-sdk/bin/io/led <ip>
./build/cpp-sdk/bin/io/video <ip>
```

`led` 会让四条腿灯按红/绿/蓝/黄/青/紫/白循环闪烁 4 轮。`video` 会启动 RTSP 流并保持到按 Enter；会打印
地址和 `ffplay` 命令。

观看视频：

```bash
ffplay -rtsp_transport tcp 'rtsp://<robot-ip>:8554/camera1'
# 或用 VLC 打开打印出来的 URI
```

如果 `open()` 报 `port_unreachable`，检查端口：

```bash
nc -vz <robot-ip> 8554
curl http://<robot-ip>:1984/api/streams
```

视频媒体走 RTSP，不走 gRPC。

### 动作序列（仅 gRPC）

```bash
./build/cpp-sdk/bin/motion/motion_sequence <ip>
```

动作：转 360°，前进 0.5m，执行 `groove` 和 `bounce`，再转 360°，最后回到 `READY`。
全部走 gRPC，不依赖 DDS。

### 系统

```bash
./build/cpp-sdk/bin/system/estop <ip>
./build/cpp-sdk/bin/system/kill_robot <ip>
```

`estop` 执行软件 passive，然后 `clear_estop`，再回到 READY；不是硬件急停。

`kill_robot` 会切 PASSIVE 并终止 controller 进程，只在确实要关闭主控时使用。

## 文件

```text
state/    motions / state / switch / telemetry / config
motion/   walk / trajectory / velocity / line / rotation / motion-sequence / combo / balance
io/       LED / video
system/   estop / kill_robot
common/   progress.h
```
