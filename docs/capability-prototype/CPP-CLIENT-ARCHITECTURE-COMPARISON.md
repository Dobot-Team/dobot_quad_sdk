# C++ Client 新架构与 e 系列重构对比

- **日期**：2026-11-27
- **分支**：`feat/sdk_capabilities`
- **提交**：`2d87f52 refactor(cpp): add client architecture and rewrite e examples`
- **目标**：把 e1–e12 + kill_robot 从“直接操作 `robot::Client`”重构为分层 client API，并对比代码简洁性/易用性

## 1. 新架构

```text
examples/grpc/e*.cpp
        │
        ▼
dobot_quad::client::Robot
├── State     : motions / name / telemetry
├── Motion    : state / locomotion / velocity / balance / choreo
├── Config    : speed ratio / obstacle avoidance
├── Led       : leg LED
└── Video     : RTSP address control
        │
        ▼
Transport（内部，raw gRPC）
        │
        ▼
robot_client / gRPC :50051
```

公开头文件：

```text
high_level/cpp/client/include/dobot_quad/client/
├── robot.h
├── state.h
├── motion.h
├── config.h
├── led.h
├── video.h
└── types.h
```

编译库：

```cmake
dobot_quad_client   # transport + state + motion + config + led + video + robot
```

e 系列现在只 link `dobot_quad_client`，不再直接依赖 `robot::Client`。

## 2. 重构前后代码量

| Example | 重构前 | 重构后 | 变化 |
|---|---:|---:|---:|
| e1_get_available_motions | 47 | 21 | -55% |
| e2_get_current_state | 18 | 15 | -17% |
| e3_auto_state_switch | 107 | 20 | -81% |
| e4_velocity_sequence | 98 | 15 | -85% |
| e5_robot_state | 54 | 39 | -28% |
| e6_balance_motions | 126 | 20 | -84% |
| e7_line_walk | 38 | 18 | -53% |
| e8_rotation | 26 | 18 | -31% |
| e9_combo_sequence | 98 | 27 | -72% |
| e10_config_demo | 56 | 18 | -68% |
| e11_led_control | 90 | 25 | -72% |
| e12_video_stream | 181 | 19 | -89% |
| kill_robot | 21 | 17 | -19% |
| **合计** | **960** | **272** | **-72%** |

> 旧 e3/e4/e6/e9/e12 包含交互菜单、详细进度打印和多种演示分支；新版本保留核心 API 用法，因此行数下降不只是“架构收益”，也有功能收敛。

## 3. 易用性对比

### 3.1 以前：直接拼 `robot::Client`

```cpp
robot::Client client(argv[1]);
robot::enable_safety_ready(client);

auto req = robot::make_request("line_walk");
auto* m = req.mutable_sequence()->add_motions();
m->set_motion_id("line_walk");
robot::set_param(m, "direction", 0);
robot::set_param(m, "distance", 1.0f);
client.execute(req);
```

问题：

- 用户要知道 `make_request`、`motion_id`、参数 key；
- 要自己处理 `execute` 的进度/错误；
- 状态、配置、LED、视频都在一个 `Client` 上；
- 示例为了展示所有选项，代码很快膨胀。

### 3.2 现在：按能力调用

```cpp
dobot_quad::client::Robot robot(argv[1]);
robot.motion().line_walk(0, 1.0f);
```

查询：

```cpp
const auto motions = robot.state().motions();
const auto state = robot.state().name();
const auto telemetry = robot.state().telemetry();
```

运动：

```cpp
robot.motion().walk_forward(0.5f);
robot.motion().rotate_left(90.0f);
robot.motion().balance_pitch(15.0f, 2.0f);
robot.motion().atomic("twirl_jump");
```

配置 / LED / 视频：

```cpp
robot.config().set_speed_ratio(50);
robot.led().set_all(dobot_quad::client::Color::kCyan, 128);
auto& video = robot.video().manager();
const auto uri = video.open(robot::video::CameraId::FrontRgb);
```

## 4. 典型示例对比

### e1：motions 列表

以前：手动 `get_motions()`，逐层读 proto 的 `motions()` / `parameters()` / `value_case()`。

现在：

```cpp
for (const auto& motion : robot.state().motions()) {
  std::cout << motion.id << " " << motion.description << "\n";
  for (const auto& p : motion.parameters) {
    std::cout << p.key << "=" << p.value << "\n";
  }
}
```

### e3：状态切换 / 原子动作

以前：`set_target_state` + `atomic_action` + 交互列表 + 大小写处理。

现在：

```cpp
robot.motion().set_state("walk");
robot.motion().atomic("twirl_jump");
```

### e6：平衡序列

以前：构造 `std::vector<BalanceMotion>`，处理轴、限幅、mode。

现在：

```cpp
robot.motion().balance_sequence({
  {"balance_pitch", 15.0f, 2.0f, "dynamic"},
  {"balance_yaw", 20.0f, 2.0f, "dynamic"},
  {"balance_neutral", 0.0f, 0.5f, "dynamic"},
});
```

### e11：LED

以前：`set_legs_rgb` + 缓存/亮度/填充逻辑暴露在示例里。

现在：

```cpp
robot.led().set_leg(Leg::kFl, Color::kRed);
robot.led().set_all(Color::kCyan, 128);
robot.led().reset();
```

### e12：视频

以前：181 行，包含 `video_client.h`、参数解析、事件订阅、ffmpeg 分支。

现在：

```cpp
auto& video = robot.video().manager();
const auto uri = video.open(robot::video::CameraId::FrontRgb);
```

## 5. 验证

在 Ubuntu + gRPC 容器中：

```text
13 个 e/kill 示例全部编译通过
4 个 capability 示例编译通过
5/5 CTest 通过
```

另外用 mock gRPC server 实际运行了新 e 示例：

| 示例 | 结果 |
|---|---|
| e1 / e2 / e4 / e5 / e6 / e7 / e8 / e9 / e10 / e11 | exit 0 |
| e3（walk） | exit 0 |
| e12 | exit 1（mock 没有视频服务，预期） |
| kill_robot | exit 0 |

真实控制器运动仍未验证：arm64 控制器缺 NPU，x86 仿真构建未完成。本轮验证的是新 API 的**编译、链接、运行路径**。

## 6. 功能差异审计

### 保留

- e1–e12 用到的核心能力：motions、state、telemetry、状态切换、原子动作、velocity、line walk、rotate/circle、balance/pose、speed/OA、LED、video。
- 四足范围：`MINI_QUAD` / `MINI_QUAD_WHEEL`。
- Ctrl+C 自动回 ready：已补 `Robot::enable_safety_ready()`，e3/e4/e6/e7/e8/e9/e10/e11 已调用。
- speed ratio 的临时覆盖/恢复：`line_walk` / `velocity_sequence` 已补回。
- `velocity_sequence(vector<VelocityStep>)`、`rotate("left"/"right")`、`wave_hand()`、`State::is_quad()` 等常用便利 API。

### 减少 / 不同

| 项 | 影响 |
|---|---|
| e3/e4/e6/e9/e12 的交互菜单、详细分支、ffmpeg/事件订阅 | 示例功能减少；SDK 能力仍在 |
| `execute(req, show_progress)` 的进度打印 | 新 Transport 不打印进度，示例更安静 |
| `operator->`、`make_request`、`set_param` 等 raw 访问 | 新公开 API 不暴露；高级用法需走旧 `robot::Client` |
| `set_*` / `set_choreo` / `set_dance0` 等历史别名 | 只保留 canonical 方法 |
| LED 的 verbose 日志、`default_brightness` 细节 | 新 API 更简化，行为语义保持一致 |
| `Config::set_speed_ratio` 返回 bool 而非 response | 对外更简洁，丢失原始 message |

结论：**运动/RPC 主能力没有减少；减少的是示例交互、进度输出、raw/历史别名。** 如果要求 100% 行为兼容，需要保留旧 `robot::Client` 作为兼容层，或继续补别名。

## 7. 当前边界 / 遗留

1. **旧 `robot_client.h`、`robot_client/`、`video/video_client.h` 已删除**；`client::Transport` 现在直接用 `grpc_comm::gRPCService::Stub`。
2. **DDS camera/audio** 未接入新 client；`Video` 仍是 RTSP 控制。
3. **arbiter 未恢复**；当前是基础能力版本。
4. `GrpcActionClient` / `ActionBackend` 仍保留在 capability 层，但 e/app 示例都不再使用它们。

## 8. 结论

- 代码量：e 系列 **960 → 272 行（-72%）**。
- 使用方式：从“拼 proto 请求”变成“调能力方法”。
- 边界：`State` / `Motion` / `Config` / `Led` / `Video` 分开，`Transport` 隐藏。
- 代价：旧 `robot::Client` 还作为 transport 底座存在，需要下一步收掉。
