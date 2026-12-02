# 能力原型验证报告

[English](REPORT.md) | 简体中文

> **分支**：`feat/sdk_capabilities`（基于 `main` @ `0740016`）
> **日期**：2026-11-26
> **目的**：在不动 `main` 的前提下，验证 IO / Motion 分层。
> C++ 基础能力版**不含 arbiter / 安全策略**：先移除，等基础能力测试后再加回。
> Python 原型暂时保留 arbiter 作参考。
> **状态**：原型，仅本地提交，**未 push**

---

## 1. 范围

本分支实现了 `dobot-sdk-arch/docs/integration/QUAD-CAPABILITY-INTEGRATION.md`
中"契约先行"的骨架：

- `contracts/`：不可变数据 + 协议，只依赖标准库
- `io/`：state / camera / audio / video / LED 协议、内存 fake、对 `RobotClient` 的薄适配
- `motion/`：action backend、轨迹跟随、平衡控制、运动权
- `arbiter/`：gateway、scheduler、interlock、watchdog、急停、事件
- `robot.py`：`Robot` / `io` / `motion` 门面
- 6 个应用案例 + 44 个新单测

本分支**不改** `main`、gRPC 协议和现有 `RobotClient`；原有 e1–e13 示例继续可用。

## 2. 新增内容

| 模块 | 文件 | 说明 |
|---|---|---|
| Contracts | `contracts/{command,trajectory,state,sensor,skill,errors,version}.py` | 冻结 dataclass、SI 单位、`seq` + `stamp_ns` |
| IO | `io/state`、`io/camera`、`io/audio`、`io/video`、`io/led`、`io/fakes.py` | 协议 + 内存实现；video/LED 复用 `RobotClient` |
| Motion | `motion/{backend,behavior,action,trajectory,balance,lease,fakes}.py` | action backend 封装 `RobotClient`；跟随/平衡是纯数学 |
| Arbiter | `arbiter/{gateway,scheduler,interlock,watchdog,estop,events,state}.py` | 优先级、抢占、安全门、TTL、急停 |
| 门面 | `robot.py`、`dobot_quad/__init__.py` | `Robot`、`robot.io`、`robot.motion`、`estop()` |
| 应用 | `examples/apps/app_*.py` | 4 个端到端演示 |
| C++ capabilities | `high_level/cpp/` | contracts、motion、robot；gRPC examples；6 个测试；无 arbiter；fake 在 `tests/support` |
| 测试 | `test_*.py`（7 个文件） | 44 个新用例 |

## 3. 验证结果（本机 macOS arm64）

环境：Python 3.12.16、grpcio 1.78.0、pytest 9.2.0，venv 在 `dobot_quad_sdk/.venv`。

```bash
cd dobot_quad_sdk
.venv/bin/python -m pytest high_level/test/python -q
```

结果：

```text
404 passed, 1 skipped in 64.20s
```

- 新增能力测试：**37 passed**
- 原有测试：367 passed + 1 skipped（此前有一次 `test_video_stream.py`
  在 macOS 上时序偶发失败，重跑通过，与本分支无关）

C++ 库 + 测试（无 gRPC）：

```bash
cmake -S high_level/cpp -B /tmp/dq_cpp_build -DDOBOT_QUAD_WITH_GRPC=OFF
cmake --build /tmp/dq_cpp_build -j
ctest --test-dir /tmp/dq_cpp_build --output-on-failure
```

结果：`6/6 tests passed`。gRPC examples 在这个模式下不构建，需要机器人；本机没有 `grpc++`，未实际运行。

## 4. 应用案例（全部离机运行）

| 应用 | 实际结果 |
|---|---|
| `app_camera_snapshot.py` | `1x1 jpeg 633 bytes`，文件可打开，state `ok` |
| `app_walk_sequence.py` | walk / rotate / walk / rotate / stand 全部 `accepted`；`tick()` 后回 `ready` |
| `app_follow_trajectory.py` | 8 点 → 7 段速度，`vx` 0.1→0.5 受加速度限幅；`accepted` |
| `app_safety_estop.py` | 前方障碍拒绝前进、允许转向；急停 → `safe_stop`，reset → `ready` |
| `app_balance_monitor.py` | 6° roll → `balance_roll -4.806`；冷却期内不重复触发 |
| `app_voice_command.py` | voice(40) 接受、demo(20) 拒绝、safety(80) 抢占 |

运行方式：

```bash
cd high_level/python
python examples/apps/app_walk_sequence.py
```

C++ examples（`high_level/cpp/examples/capabilities/`）对应同样的动作流，但走真实
`robot::Client` gRPC：行走序列、轨迹跟随、急停、`get_state()` 驱动的平衡。
它们需要机器人，本机未运行；等价逻辑由 6 个测试用 test-only fake 覆盖。

## 5. 哪些是真的，哪些是模拟的

| 项目 | 状态 |
|---|---|
| contracts、arbiter、scheduler、interlock、watchdog | 真实逻辑，单测覆盖 |
| 轨迹跟随、平衡控制 | 真实数学，单测覆盖 |
| action backend | 真实 `RobotClient` 映射；用手写 fake client 测试 |
| IO state / camera / audio | **仅 fake**；DDS 适配器未实现 |
| video / LED | 基于 `RobotClient` 的适配器，fake 测试 |
| 真实机器人 / DDS / RTSP | **未测** |
| C++ capabilities | contracts + motion + robot；gRPC action/state 适配器；测试用 test-only fake；无 arbiter |
| C++ examples | gRPC 连 `robot::Client`；本机无 gRPC，未运行 |
| DDS camera / audio / LED 适配器 | 未实现 |
| Orin skill / 跨进程 | 未开始 |

## 6. 已知限制

1. `ActionBackend.cancel()` 依赖 `RobotClient.passive()`；阻塞的
   `ExecuteSequence` 流本身没有 mid-stream cancel。
2. `BalanceController` 是简化版 P/PID；integrated demo 的完整滤波/冷却环还没接。
3. Interlock 只建模前进/后退障碍，横向运动没做安全门。
4. 没有 DDS / RTSP 适配器，也没有 500 Hz 状态通路。
5. 一个进程一个 arbiter；没有跨进程 `ArbiterClient`。
6. C++ arbiter / 安全策略在这一版刻意移除；DDS camera / audio / LED 适配器未实现；gRPC examples 需要机器人，本机没有 `grpc++` 未编译。

## 7. 下一步

1. 在 Ubuntu 上实现 `io/state/dds.py`、`io/camera/dds.py`、`io/audio/dds.py`，实测速率和抖动。
2. 实机冒烟：状态 → 站立 → 走 0.2 m → 急停；验证 cancel 时回 `passive`。
3. 基础能力测试通过后，再把 C++ arbiter 加回来。
4. 只有控制器团队确认后才加 `StreamVelocity`；否则保留 `velocity_sequence` 兼容模式。
5. 加 Orin 侧 `ArbiterClient`，用于提交 `Trajectory`。

## 8. 复现

```bash
cd dobot_quad_sdk
python3.12 -m venv .venv
.venv/bin/pip install -e high_level/python pytest
.venv/bin/python -m pytest high_level/test/python -q
cd high_level/python && python examples/apps/app_walk_sequence.py
```

C++：

```bash
cmake -S high_level/cpp -B /tmp/dq_cpp_build -DDOBOT_QUAD_WITH_GRPC=OFF
cmake --build /tmp/dq_cpp_build -j
ctest --test-dir /tmp/dq_cpp_build --output-on-failure
```

## 9. 提交记录

```text
feat(contracts): add capability contracts
feat(io): add IO protocols, fakes and adapters
feat(motion): add action backend, trajectory and balance
feat(arbiter): add gateway, scheduler, interlock and watchdog
feat(robot): wire IO and motion through the arbiter
test(capabilities): cover contracts, IO, motion and arbiter
docs(capabilities): add prototype report
feat(cpp): add contract headers and standalone test
docs(capabilities): add Chinese README
docs(capabilities): add structure and dependency map
feat(cpp): extend contracts for decisions and sensors
feat(cpp): implement C++ IO, motion, arbiter and robot
docs(cpp): document C++ SDK and update reports
refactor(cpp): merge contracts and sdk into capabilities
refactor(cpp): flatten capability files into cpp root
refactor(cpp): move fakes to tests and use gRPC adapters
refactor(cpp): remove arbiter from basic capability SDK
```
