# C++ Examples 整体验证报告

- **日期**：2026-11-27
- **分支**：`feat/sdk_capabilities`
- **代码版本**：`5cc128f fix(cpp): wire examples through ActionBackend and proto_lib`
- **验证目标**：C++ 基础能力版（无 arbiter）的所有 example，先于 Python 验证
- **结论**：**17/17 编译通过；16/17 运行通过；1 个（e12）因环境缺少视频服务按预期失败；CTest 6/6 通过**

## 1. 范围

共 17 个 C++ example：

| 分组 | 文件 |
|---|---|
| 基础能力 | `app_walk_sequence`、`app_follow_trajectory`、`app_balance_monitor`、`app_estop` |
| gRPC 示例 | `e1`–`e12`（12 个） |
| 运维 | `kill_robot` |

## 2. 验证环境

| 项 | 值 |
|---|---|
| Host | macOS arm64 |
| 容器 | Docker 29.10.0 / colima，镜像 `robot-controller-dev:humble-arm64` |
| 容器系统 | Ubuntu 22.04 |
| gRPC | 1.30.2（`pkg-config grpc++`） |
| protobuf | 3.12.4 |
| 机器人 | **无真实机器人**；host 上运行 Python mock gRPC server |
| mock 地址 | `host.docker.internal:50051`（容器内解析为 `192.168.5.2`） |

mock 实现 7 个 RPC：

```text
GetAvailableMotions / ExecuteSequence / GetRobotState /
SetSpeedRatio / SetObstacleAvoidance / SetLeds / ResetLeds
```

mock 行为：

- `ExecuteSequence` 返回一个 `is_final=true, success=true` 的 progress；
- `GetRobotState` 返回 roll≈8.6° 的 IMU、12 个关节零位、state=`walk`；
- `switch_to_*` 更新 mock 的 FSM state，保证 `set_target_state()` 能返回；
- `balance` / `pose` 不改 FSM state，保持 `balance_stand`；
- 不模拟真实动力学、延迟、丢包和失败码。

## 3. 构建

```bash
docker run --rm \
  --add-host=host.docker.internal:host-gateway \
  -v "$PWD/high_level/cpp":/src -w /src \
  robot-controller-dev:humble-arm64 bash -lc '
    cmake -S . -B /tmp/build \
      -DDOBOT_QUAD_WITH_GRPC=ON -DCMAKE_BUILD_TYPE=Release &&
    cmake --build /tmp/build -j2 &&
    ctest --test-dir /tmp/build --output-on-failure
  '
```

结果：

```text
[100%] Built target app_balance_monitor
...
100% tests passed, 0 tests failed out of 6
```

17 个 example 全部生成可执行文件；6 个 CTest 全部通过。

## 4. 运行结果

所有 example 均以 mock 地址运行：

```bash
./<example> host.docker.internal:50051
```

| # | Example | 退出码 | 观察结果 | 判定 |
|---|---|---:|---|---|
| 1 | `app_walk_sequence` | 0 | walk / rotate / walk / rotate / stand 均返回 `succeeded` | PASS |
| 2 | `app_follow_trajectory` | 0 | 8 点 → 7 段速度，`vx` 0.1→0.5，submit state=2 | PASS |
| 3 | `app_balance_monitor` | 0 | roll≈8.6° → `balance_roll -6.88`，连续 5 次 | PASS |
| 4 | `app_estop` | 0 | walk 后 estop，`busy=0` | PASS |
| 5 | `e1_get_available_motions` | 0 | 打印 1 个 motion 及 `distance` 参数 | PASS |
| 6 | `e2_get_current_state` | 0 | `Current state: walk` | PASS |
| 7 | `e3_auto_state_switch` | 0 | `Switching to: walk`，执行成功 | PASS |
| 8 | `e4_velocity_sequence` | 0 | Walk velocity sequence 完成 | PASS |
| 9 | `e5_robot_state` | 0 | 打印 state / speed / OA / 12 关节 / rpy | PASS |
| 10 | `e6_balance_motions` | 0 | pitch/yaw/roll/height 序列完成（93 行输出） | PASS |
| 11 | `e7_line_walk` | 0 | line walk + rotate_walk 完成 | PASS |
| 12 | `e8_rotation` | 0 | rotate + circle 完成 | PASS |
| 13 | `e9_combo_sequence` | 0 | 完整 combo；约 42s（示例内置 dance/wave 延时） | PASS |
| 14 | `e10_config_demo` | 0 | 速度比 50→10、OA 开关查询正常 | PASS |
| 15 | `e11_led_control` | 0 | 单腿/批量/全腿/亮度/关闭/reset 均 accepted | PASS |
| 16 | `e12_video_stream` | 1 | `port_unreachable`：mock 没有视频服务 | **环境失败，非代码错误** |
| 17 | `kill_robot` | 0 | 输入 y 后执行 kill 序列 | PASS |

`e12` 的失败信息是预期行为：

```text
[state] StreamError FRONT_RGB: ... (port_unreachable)
[error] Front RGB: stream is not ready: Cannot reach the robot's streaming service.
```

它验证了客户端在视频服务不可达时的错误处理，但没有验证成功拉流。

## 5. 本次发现并修复的问题

### 5.1 编译错误：example 把 `GrpcActionClient` 当成 `MotionBackend`

`GrpcActionClient` 实现的是 `ActionClient`，而 `Robot` 需要 `MotionBackend`。修复为：

```cpp
auto action = std::make_shared<adapters::GrpcActionClient<robot::Client>>(client);
auto backend = std::make_shared<motion::ActionBackend>(action);
Robot robot(Io{}, backend);
```

### 5.2 链接错误：capability examples 缺少 `proto_lib`

`GrpcActionClient` 实例化 `robot::Client`，需要 `proto_lib` 和 gRPC 符号。CMake 已改为：

```cmake
target_link_libraries(app_${name} PRIVATE dobot_quad_capabilities proto_lib)
```

### 5.3 非代码问题

- `e9_combo_sequence` 初次用 40s 超时被判超时；实际是示例内置 `dance(13s)`、`wave(5s)`、`stand_down(2s)` 等延时，放到 120s 后 exit 0，约 42s。
- `e12` 需要真实视频服务；mock 只实现 gRPC，无法验证拉流成功。

## 6. 已验证的链路

- `Robot` / `MotionFacade` → `ActionBackend` → `GrpcActionClient` → `robot::Client` → gRPC；
- `Trajectory` → `WaypointFollower` → `velocity_sequence`；
- `PollingStateSource` → `get_state()` → `BalanceController` → `balance_roll`；
- `Robot::estop` → `backend->stop()`；
- e1–e11 的 7 类 RPC、状态切换、平衡序列、LED 批量控制；
- 错误路径：`e12` 视频服务不可达。

## 7. 未验证 / 限制

1. **真实机器人**：mock 不模拟动力学、真实 FSM、安全策略、网络抖动。
2. **DDS**：没有验证 camera / audio / IMU DDS 链路。
3. **视频成功路径**：`e12` 只验证了 `open()` 失败路径；没有 RTSP/HTTP 流。
4. **真实时延**：mock 的 `ExecuteSequence` 立即返回，不能反映真实运动耗时。
5. **arbiter**：这一版已移除，不涉及优先级/抢占/急停粘滞。

## 8. 建议

1. 在真实机器人上重跑同一张表，记录每个 example 的实际运动结果。
2. 把 mock gRPC server 固化到测试工具目录，接入 CI，避免每次临时写。
3. 给 `e12` 增加一个 mock HTTP/RTSP 服务，覆盖成功拉流路径。
4. 基础能力稳定后再设计 arbiter；不要直接把当前 mock 结果当成安全验证。

## 9. 提交

```text
5cc128f fix(cpp): wire examples through ActionBackend and proto_lib
232ee29 docs(examples): add brief usage comments
b993021 test(cpp): make polling callback counter atomic
5e1870a refactor(cpp): remove arbiter from basic capability SDK
```
