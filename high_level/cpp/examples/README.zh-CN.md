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
./build/cpp-sdk/list_motions <ip>
./build/cpp-sdk/current_state <ip>
./build/cpp-sdk/switch_state <ip> [状态|动作]
./build/cpp-sdk/telemetry <ip>
./build/cpp-sdk/config <ip>
```

`switch_state --help` 会列出可用状态和 atomic action。默认目标是
`balance_stand`。

### 运动

```bash
./build/cpp-sdk/walk_sequence <ip>
./build/cpp-sdk/follow_trajectory <ip>
./build/cpp-sdk/velocity_sequence <ip>
./build/cpp-sdk/line_walk <ip> [方向] [距离]
./build/cpp-sdk/rotation <ip> [方向] [角度]
./build/cpp-sdk/combo_sequence <ip>
./build/cpp-sdk/balance_sequence <ip>
./build/cpp-sdk/balance_monitor <ip>
```

- `line_walk` 方向：`0` 前、`1` 后、`2` 左、`3` 右；默认距离 `0.5m`。
- `rotation` 方向：`0` 左、`1` 右；默认角度 `90°`。旋转后还会执行 circle。
- `follow_trajectory` / `velocity_sequence` 发送 gRPC 速度段。
- `combo_sequence` 会连续执行多个动作，确保场地开阔。

### IO

```bash
./build/cpp-sdk/led <ip>
./build/cpp-sdk/video <ip>
```

`led` 会让四条腿灯闪烁 5 次。`video` 会启动 RTSP 流并保持到按 Enter；会打印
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

### 系统

```bash
./build/cpp-sdk/estop <ip>
./build/cpp-sdk/kill_robot <ip>
```

`estop` 执行软件 passive，然后 `clear_estop`，再回到 READY；不是硬件急停。

`kill_robot` 会切 PASSIVE 并终止 controller 进程，只在确实要关闭主控时使用。

## 文件

```text
state/    motions / state / switch / telemetry / config
motion/   walk / trajectory / velocity / line / rotation / combo / balance
io/       LED / video
system/   estop / kill_robot
common/   progress.h
```
