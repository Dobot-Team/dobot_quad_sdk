# Dobot Quad C++ SDK

[English](README.md) | 简体中文

面向 `MINI_QUAD` / `MINI_QUAD_WHEEL` 的 C++17 高层 SDK。

- `dobot_quad_client`：编译库（transport + state / motion / config / LED / video）
- `dobot_quad_capabilities`：contracts、IO 协议、motion 算法
- `dobot_quad::Robot`：统一公开门面
- 当前版本不含 arbiter / 安全策略

## 编译

只构建库 + 测试（无 gRPC，macOS/Linux 都可）：

```bash
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=OFF
cmake --build build/cpp-sdk -j
ctest --test-dir build/cpp-sdk --output-on-failure
```

构建 gRPC client + examples：

```bash
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=ON
cmake --build build/cpp-sdk -j
```

Linux 依赖：

```bash
sudo apt-get install -y libgrpc++-dev protobuf-compiler-grpc libprotobuf-dev pkg-config
```

macOS 依赖：

```bash
brew install grpc protobuf
export PKG_CONFIG_PATH="$(brew --prefix grpc)/lib/pkgconfig:$(brew --prefix protobuf)/lib/pkgconfig:$PKG_CONFIG_PATH"
```

Build output layout:

```text
build/cpp-sdk/
├── bin/
│   ├── state/     list_motions, current_state, switch_state, telemetry, config
│   ├── motion/    walk_sequence, follow_trajectory, velocity_sequence, line_walk,
│   │              rotation, motion_sequence, combo_sequence, balance_sequence,
│   │              balance_monitor
│   ├── io/        led, video
│   ├── system/    estop, kill_robot
│   └── tests/     test_contracts ... test_polling_state
└── lib/           libdobot_quad_client.a, libdobot_quad_capabilities.a, libproto_lib.a
```

## 运行

```bash
./build/cpp-sdk/bin/state/list_motions <robot-ip:port>
./build/cpp-sdk/bin/state/current_state <robot-ip:port>
./build/cpp-sdk/bin/motion/line_walk <robot-ip:port> 0 0.5
./build/cpp-sdk/bin/motion/balance_sequence <robot-ip:port>
./build/cpp-sdk/bin/system/estop <robot-ip:port>
```

全部示例见 [examples/README.zh-CN.md](examples/README.zh-CN.md)。

## Target

| Target | 内容 |
|---|---|
| `dobot_quad_client` | transport + state / motion / config / LED / video |
| `dobot_quad_capabilities` | contracts、IO 协议、motion 算法 |
| `list_motions` ... `kill_robot` | 17 个 gRPC examples |
| `test_contracts` ... `test_polling_state` | 5 个 CTest |

## 目录

```text
high_level/cpp/
├── client/
│   ├── include/dobot_quad/client/   # Robot + 领域接口 + 错误码
│   └── src/                         # transport + 领域实现
├── include/dobot_quad/
│   ├── contracts/                   # command / trajectory / state / sensor
│   ├── io/                          # state / camera / audio / video / LED
│   ├── motion/                      # backend / follower / balance
│   ├── clock.h
│   └── robot.h                      # 统一公开门面
├── src/                             # action_backend / trajectory / balance
├── tests/                           # 能力测试
├── examples/                        # state / motion / io / system
└── proto/                           # gRPC 定义
```

## 说明

- 只有 `client::Transport` 接触 protobuf/gRPC。
- `on_progress()` 回调 `ExecuteSequence` 进度。
- `estop()` 是软件 passive，需要再调用 `clear_estop()` 才能回到 READY。
- `video` 只返回 RTSP 地址，媒体流不走 gRPC。
- arbiter / 安全联锁和 DDS camera/audio 适配器不在当前版本。
