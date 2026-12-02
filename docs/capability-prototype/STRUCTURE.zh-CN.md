# 代码结构与依赖（能力原型）

> 分支：`feat/sdk_capabilities` · 基于 `main` @ `0740016`
> 生成方式：`ast` 扫描 `dobot_quad` 内部 import + 人工整理
> 结论：**新模块无第三方运行时依赖，模块之间无环**

## 1. 文件树

```text
high_level/
├── python/dobot_quad/
│   ├── contracts/                 # 纯数据 / 协议，零 I/O
│   │   ├── command.py             # MotionCommand / Source / Decision / TaskInfo
│   │   ├── trajectory.py          # Waypoint / Trajectory / validate
│   │   ├── state.py               # Imu / Joints / Battery / RobotState
│   │   ├── sensor.py              # Frame / CameraId / Utterance / ObstacleState
│   │   ├── skill.py               # SkillDescriptor / SkillTask
│   │   ├── errors.py              # ErrorCode / SdkError
│   │   └── version.py             # CONTRACT_VERSION
│   ├── io/
│   │   ├── state/source.py        # StateSource 协议 + Subscription
│   │   ├── camera/source.py       # CameraSource 协议
│   │   ├── audio/source.py        # Microphone / Speaker 协议
│   │   ├── video/adapter.py       # 复用现有 RobotClient.video
│   │   ├── led/control.py         # 复用现有 LED API
│   │   └── fakes.py               # FakeState/Camera/Mic/Speaker/Video/Led
│   ├── motion/
│   │   ├── backend.py             # MotionBackend 协议 + BackendStatus
│   │   ├── behavior.py            # Behavior 协议（50 Hz tick）
│   │   ├── action.py              # ActionBackend：封装 RobotClient
│   │   ├── trajectory.py          # WaypointFollower + MotionLimits
│   │   ├── balance.py             # BalanceController（P/PID）
│   │   ├── lease.py               # MotionLease
│   │   └── fakes.py               # FakeRobotClient / FakeActionBackend
│   ├── robot.py                   # Robot / IoFacade / MotionFacade
│   └── __init__.py                # 新增导出
└── test/python/
    └── test_{contracts_capabilities,io_fakes,motion_trajectory,
             motion_balance,motion_action,robot_facade}.py
```

应用案例：`high_level/python/examples/apps/`（4 个脚本）。

C++ 部分：

```text
high_level/cpp/
├── client/ + proto/ + video/          # 新 client / 协议 / 视频
├── CMakeLists.txt
├── README.md / README.zh-CN.md
├── include/dobot_quad/
│   ├── contracts/                 # command / trajectory / state / sensor / version
│   ├── io/                        # state / camera / audio / video / led + polling source
│   ├── motion/                    # action / trajectory / balance
│   ├── adapters/                  # gRPC action adapter
│   ├── clock.h
│   └── robot.h
├── src/                           # action_backend / trajectory / balance
├── tests/                         # 5 个 CTest；support/ 里是 test-only fake
└── examples/
    ├── capabilities/              # 4 个 gRPC demo（需机器人）
    └── grpc/                      # e1..e13 + kill_robot（需 gRPC + 机器人）
```

> C++ 这一版没有 `arbiter/`；下面 Python 依赖图里的 arbiter 只代表 Python 原型。

报告：`docs/capability-prototype/REPORT.zh-CN.md`。

## 2. 分层依赖

```text
                    ┌──────────────┐
                    │  contracts   │  纯数据/协议，无依赖
                    └──────┬───────┘
                           │
        ┌──────────────────┼──────────────────┐
        │                  │                  │
   ┌────▼────┐        ┌────▼────┐        ┌────▼────┐
   │   io    │        │ motion  │        │ arbiter │
   └────┬────┘        └────┬────┘        └────┬────┘
        │                  │                  │
        └──────────────────┼──────────────────┘
                           │
                    ┌──────▼───────┐
                    │    robot     │  门面：io + motion + arbiter
                    └──────────────┘
```

- `contracts` 不依赖任何模块。
- `io`、`motion` 只依赖 `contracts`；两者互不依赖。
- `arbiter` 依赖 `contracts` + `motion`，不依赖 `io`（安全态由调用方 `update_safety` 传入）。
- `robot` 是唯一同时依赖 io / motion / arbiter 的模块。
- `io.video` 额外依赖现有 `dobot_quad.video`；`motion.action` 通过注入的对象使用 `RobotClient`，不直接 import gRPC。

## 3. 模块依赖表

| 模块 | 依赖 | 被谁依赖 | 第三方 |
|---|---|---|---|
| `contracts` | 无（stdlib） | io / motion / arbiter / robot | 无 |
| `io` | contracts；`io.video` → 现有 `video` | robot | 无 |
| `motion` | contracts；action 通过对象使用 RobotClient | arbiter / robot | 无 |
| `arbiter` | contracts / motion | robot | 无 |
| `robot` | io / motion / arbiter / contracts | `dobot_quad.__init__` | 无 |

环检测：DFS 结果为 **none**。

C++ target 依赖：

| target | 依赖 | 内容 |
|---|---|---|
| `dobot_quad_capabilities` | 无（C++17 标准库） | 整个能力库 |
| `test_*` | `dobot_quad_capabilities` | 6 个测试 |
| `app_*` | `dobot_quad_capabilities` | 4 个 demo |

## 4. 外部依赖

| 场景 | 依赖 | 说明 |
|---|---|---|
| 新模块运行时 | Python 标准库 | `time` / `uuid` / `dataclasses` / `typing` / `threading` / `enum` / `math` / `base64` / `collections` |
| 现有 SDK | `grpcio==1.78.0`、`protobuf>=4.25` | 由现有 `robot_client` 引入，本分支未新增 |
| 测试 | `pytest` | 仅测试 |
| C++ SDK | C++17 标准库 | 无 gRPC / DDS |
| 未来 DDS 适配 | `dds_middleware_python`（Linux） | 本分支未实现 |
| 未来 RTSP 解码 | OpenCV / ffmpeg | 由调用方自备，SDK 不解码 |

> 注意：`contracts` 代码本身零第三方依赖，但 `import dobot_quad.contracts`
> 仍会执行包 `__init__.py`，当前会连带加载 `robot_client` → `grpcio`。
> 如果要把 contracts 做成真正可独立导入（例如给 Orin 的纯数据进程用），
> 需要把 `__init__.py` 改成延迟导入，或拆成独立发行包。

## 5. 复现

列出内部依赖边：

```bash
cd dobot_quad_sdk
.venv/bin/python - <<'PY'
import ast, pathlib

root = pathlib.Path("high_level/python/dobot_quad")
for path in sorted(root.rglob("*.py")):
    tree = ast.parse(path.read_text(encoding="utf-8"))
    for node in ast.walk(tree):
        if isinstance(node, ast.ImportFrom) and node.module and node.module.startswith("dobot_quad"):
            print(f"{path.relative_to(root)} -> {node.module}")
        elif isinstance(node, ast.Import):
            for alias in node.names:
                if alias.name.startswith("dobot_quad"):
                    print(f"{path.relative_to(root)} -> {alias.name}")
PY
```

环检测：对上面的边做 DFS；本次结果 **none**（无环）。

跑测试：

```bash
.venv/bin/python -m pytest high_level/test/python -q
```

C++：

```bash
cmake -S high_level/cpp -B /tmp/dq_cpp_build -DDOBOT_QUAD_WITH_GRPC=OFF
cmake --build /tmp/dq_cpp_build -j
ctest --test-dir /tmp/dq_cpp_build --output-on-failure
# examples 需要 gRPC + 机器人：去掉 -DDOBOT_QUAD_WITH_GRPC=OFF 再构建
```
