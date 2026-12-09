# Dobot Quad Java SDK

Dobot 四足（`miniQuad`）/ 轮足（`miniQuadW`）机器人的高层 gRPC 客户端。契约与协议和
[`../cpp`](../cpp)、[`../python`](../python) 一致：状态机切换、步态运动、平衡/姿态、LED、软件急停、
相机视频控制。

- Java 17+、Maven 3.8+
- 一个 `Robot` 暴露 `state() / motion() / config() / led() / video()`
- 不解码媒体：`video().open()` 返回 RTSP 地址，由你的播放器拉流
- 测试不需要机器人（进程内 gRPC 服务端 + 本地 HTTP mock）

**范围**：只做高层 gRPC。低层 DDS 需要 CycloneDDS 的 JNI 绑定，不在本模块内——低层请用
[`../python`](../python) 或 [`../cpp`](../cpp)。

## 构建

```bash
cd high_level/java
mvn -q -DskipTests package     # -> target/dobot-quad-sdk-2.0.0.jar
mvn install                    # 可选：装进本地 Maven 仓库
```

首次构建会从 Maven Central 拉 grpc-java / protobuf（需要联网）。

## 快速开始

```java
import com.dobot.quad.Robot;

try (Robot robot = new Robot("192.168.5.2:50051")) {
    robot.config().setSpeedRatio(10);
    robot.config().setObstacleAvoidance(true);
    robot.motion().walkForward(0.2f);
}
```

进度回调（在发起运动的那条线程上执行）：

```java
robot.onProgress(p -> System.out.println(p.currentIndex() + "/" + p.totalMotions() + " " + p.motionId()));
```

软件急停：

```java
robot.estop();        // -> PASSIVE
robot.clearEstop();   // -> READY，仅在 PASSIVE 下有效
```

这是软件被动停止，**不是**硬件急停；实机操作时请把手动急停放在手边。

## API

| 门面 | 方法 |
|---|---|
| `Robot` | `state() motion() config() led() video() estop() clearEstop() lastError() onProgress()` |
| `State` | `motions() name() telemetry() robotType() isQuad() isQuadWheel()` |
| `Motion` | `setState() ready() walk() standDown() passive() walkForward() walkBackward() moveLeft() moveRight() rotate() rotateLeft() rotateRight() circle() rotateWalk() lineWalk() velocitySequence() balancePitch() balanceYaw() balanceRoll() balanceHeight() balanceNeutral() balanceSequence() dynamicPose() staticPose() atomic() dance() wave() jump() recovery() changeMode() wheelLoco() drift() climb() kill()` |
| `Config` | `speedRatio() setSpeedRatio() obstacleAvoidance() setObstacleAvoidance()` |
| `Led` | `setLeg() setLegs() setAll() setBrightness() turnOff() reset()` |
| `Video` | `open() close() closeAll() stopStream() isStreaming() streamInfo() uri()` |

和 C++ 相同的规则：

- 枚举类参数非法（`setState("teleport")`、错误步态/动作名）抛 `IllegalArgumentException`；
- 数值参数钳位（`distance` 0–3 m、`angle` 0–3600°、`speedRatio` 10–100）；
- 返回 `false` 表示传输或机器人失败，读 `robot.lastError()`。

`ErrorCode` 与 C++ 完全一致（`NOT_CONNECTED`、`TIMEOUT`、`MOTION_FAILED`、`VIDEO_UNAVAILABLE`…）。

## 示例

```bash
./run.sh ListMotions 192.168.5.2:50051
./run.sh CurrentState 192.168.5.2:50051
./run.sh WalkSequence 192.168.5.2:50051
./run.sh LedDemo     192.168.5.2:50051
./run.sh VideoOpen   192.168.5.2
./run.sh Estop       192.168.5.2:50051
```

`run.sh` 会构建模块、解析 classpath，然后启动 `com.dobot.quad.examples.<Name>`。源码在
[`src/main/java/com/dobot/quad/examples/`](src/main/java/com/dobot/quad/examples/)。

## 测试

```bash
mvn test
```

28 个用例，不需要机器人：

| 套件 | 验证内容 |
|---|---|
| `RequestsTest` | 参数钳位/拒绝、请求结构 |
| `RobotIntegrationTest` | 真实 gRPC 通道打通 7 个 RPC：状态、遥测、配置、运动+进度流、LED 批量/缓存补位、急停、失败路径 |
| `VideoStreamManagerTest` | open 等到真有数据、引用计数、给别人让路、强制停流、无数据/不可达错误 |

## 目录

```
high_level/java/
├── pom.xml                       # protoc 生成消息；gRPC 方法在代码里声明
├── run.sh
└── src/main/java/com/dobot/quad/
    ├── Robot.java                # 门面
    ├── Transport.java            # 内部：channel、超时、错误映射
    ├── ServiceMethods.java       # 7 个 gRPC 方法描述符
    ├── State / Motion / Config / Led / Video
    ├── video/                    # 控制面：探测、引用计数、URI
    └── examples/
```

proto **不复制**：构建直接编译 [`../cpp/proto/grpc_service.proto`](../cpp/proto/grpc_service.proto)，
三种语言共用一份 IDL。

## 平台说明

- 已在 macOS arm64 与 Ubuntu 22.04 x86_64（Temurin 17.0.21）验证：`mvn clean test` 28/28；
  并用 `CurrentState`、`ListMotions`、`WalkSequence` 对 `robot_controller` 仿真
  （`./main miniQuad sim`，gRPC :50051）做过端到端验证。
- gRPC 方法描述符由 `ServiceMethods.java` 手写声明。`protoc-gen-grpc-java` 对 `osx-aarch_64`
  只发布 x86_64 二进制，没有 Rosetta 的 Apple Silicon 机器上 Maven 构建会失败；消息仍由 `protoc`
  生成，只有 7 个方法描述符是手写的。详见 [COMPAT.md](COMPAT.md)。

## 与 C++ / Python 的差异

命名、视频自愈和少量默认值不同，移植代码前先看 [COMPAT.md](COMPAT.md)。
