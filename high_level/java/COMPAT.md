# 与 C++ / Python 的对应关系与差异

Java 端以 `high_level/cpp/client`（`feat/motion-boundaries` 上的 C++ 参考实现）为基准，逐项对齐
请求结构、参数边界和错误码；与 Python 的分歧按「C++ 优先」取舍。本文列的都是**有意为之**的差异，
未列的按 C++ 行为理解。

## 1. 名称映射

| C++ | Python | Java |
|---|---|---|
| `dobot_quad::Robot` | `Robot` | `com.dobot.quad.Robot` |
| `state().motions()` | `state.motions()` | `state().motions()` |
| `motion().walk_forward(0.2f)` | `motion.walk_forward(0.2)` | `motion().walkForward(0.2f)` |
| `motion().balance_roll(v, d)` | `motion.balance_roll(v, d)` | `motion().balanceRoll(v, d)` |
| `led().set_leg(Leg::kFl, r, g, b)` | `led.set_leg(Leg.FL, r, g, b)` | `led().setLeg(Leg.FL, r, g, b)` |
| `Leg::kFl` | `Leg.FL` | `Leg.FL` |
| `Color::kOrange` = (255,128,0) | `Color.ORANGE` = (255,165,0) | `Color.ORANGE` = (255,128,0) |
| `video().manager().open(...)` | `video.open(...)` | `video().open(...)` / `video().manager()` |
| `Progress{current_index,…}` | `Progress.current_index` | `Progress.currentIndex()` |

`Color.ORANGE` / `PURPLE`：Python 用 (255,165,0)/(128,0,128)，C++ 用 (255,128,0)/(128,0,255)。
Java 跟 C++。

## 2. 行为差异

| 项 | C++ | Python | Java | 原因 |
|---|---|---|---|---|
| `setState` 校验 | 不校验，直接下发 | 校验（ValueError） | 校验（IllegalArgumentException） | 拼错状态名字不该发到机器人上 |
| `dance(duration)` 上限 | 1–14 s | 4–128 s，默认 126.5 s | 1–14 s | 跟 C++；Python 的默认值更像旧版残留 |
| `wave(duration)` | 一次 `set_state("wave")` + 睡 duration | 两段 + 固定尾巴 2 s | 同 C++ | 与 C++ 保持一致 |
| `speedRatio()` | 每次 `GetRobotState` 现读 | 读本地缓存 | 每次现读 | 缓存值在别的客户端改过之后会骗人 |
| 视频自愈 | L1 resume / L2 restart，最多 N 次 | 同 C++ | **不做自动重启**，只发 `LOST` 事件 | 自愈状态机 900+ 行，本轮不做；差异已在 `StreamState` 注释中标明 |
| 视频事件 | READY/LOST/RECONNECTED/CLOSED/ERROR | 同 | READY/LOST/CLOSED/ERROR（无 RECONNECTED） | 无自愈就没有重连事件 |
| Ctrl+C | SIGINT handler + watchdog 线程 | KeyboardInterrupt | JVM shutdown hook | Java 无法捕获 SIGINT；hook 在 Ctrl+C / 正常退出时执行，`kill -9` 不执行 |
| 线程模型 | 单线程，非线程安全 | 单线程 | 单线程；`VideoStreamManager` 另有一条 daemon 监督线程 | 与 C++ 相同 |
| 低层 DDS | 有（e1–e9） | 有 | 无 | 需要 CycloneDDS JNI，不在本轮范围 |

## 3. 构建差异

- **proto 复用**：`pom.xml` 的 `protoSourceRoot` 指向 `../cpp/proto`，不复制 `.proto` 文件。
- **方法描述符手写**：`protoc-gen-grpc-java` 对 `osx-aarch_64` 只发布 x86_64 二进制（1.60–1.70 都是），
  在未装 Rosetta 的 Apple Silicon 上 `protoc` 调用该插件会报 `program not found`。
  因此 `pom.xml` 只跑 `protoc`（消息），7 个方法在 `ServiceMethods.java` 里用
  `MethodDescriptor` 声明。消息类型和 wire 格式仍完全由 proto 生成。
  在 Linux x86_64 上如果更希望用生成式 stub，可把 `compile-custom` 目标加回来，二者协议等价。

## 4. 未覆盖（如需请另开任务）

- 低层 DDS：图像/IMU/电机/电池/语音/电机指令。
- 视频自愈（断流重启、退避、给其他观看者让路后的状态恢复）。
- `enableSafetyReady()` 的 C++ 语义（信号处理器 + 非 async-signal-safe 保护）；Java 只有 shutdown hook。
- 示例目前 6 个（C++/Python 各 18 个），覆盖查询、运动、LED、视频、急停；其余按需补。
