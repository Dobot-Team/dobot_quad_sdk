# Dobot Quad Java SDK

Dobot 四足（`miniQuad`）/ 轮足（`miniQuadW`）机器人的高层 gRPC 客户端。契约与协议和
[`../cpp`](../cpp)、[`../python`](../python) 一致：状态机切换、步态运动、平衡/姿态、LED、软件急停、
相机视频控制。

**范围**：只做高层 gRPC。低层 DDS 需要 CycloneDDS 的 JNI 绑定，不在本模块内——低层请用
[`../python`](../python) 或 [`../cpp`](../cpp)。

## 0. 你需要什么

| | 要求 | 说明 |
|---|---|---|
| Java | **JDK 17+** | Java 11 运行会报 `UnsupportedClassVersionError`（class file 61） |
| 构建 | **Maven 3.8+** | 只在构建时需要；跑 jar 只要有 JRE 17 |
| 机器人 | 能连到 `<ip>:50051` 的 `miniQuad` / `miniQuadW` | 或用 `robot_controller` 仿真 |
| 网络 | 首次构建要能访问 Maven Central | 约 70 MB，2 分钟左右 |

手边没有机器人？`mvn test` 会用进程内 gRPC 服务端把整个客户端验证一遍。

## 1. 装工具链

### macOS

```bash
brew install openjdk@17 maven
export JAVA_HOME="$(brew --prefix openjdk@17)"
export PATH="$JAVA_HOME/bin:$PATH"
```

`openjdk@17` 是 keg-only，这两行 `export` 不能省，否则 Maven 报
`JAVA_HOME ... not defined correctly`。

### Ubuntu 22.04

```bash
sudo apt-get update && sudo apt-get install -y openjdk-17-jdk maven
```

### 免 root / 可离线（macOS arm64 与 Ubuntu x86_64 已验证）

```bash
# 其他平台把 linux/x64 换成 mac/aarch64 或 mac/x64
curl -fL -o /tmp/jdk17.tar.gz \
  "https://api.adoptium.net/v3/binary/latest/17/ga/linux/x64/jdk/hotspot/normal/eclipse"
mkdir -p ~/tools/jdk17 && tar xzf /tmp/jdk17.tar.gz -C ~/tools/jdk17 --strip-components=1

curl -fL -o /tmp/maven.tar.gz \
  "https://repo1.maven.org/maven2/org/apache/maven/apache-maven/3.9.9/apache-maven-3.9.9-bin.tar.gz"
tar xzf /tmp/maven.tar.gz -C ~/tools

export JAVA_HOME="$HOME/tools/jdk17"
export PATH="$JAVA_HOME/bin:$HOME/tools/apache-maven-3.9.9/bin:$PATH"
```

把两条 `export` 写进 `~/.bashrc` / `~/.zshrc` 长期生效。确认：

```bash
java -version   # openjdk 17.x
mvn -v          # Apache Maven 3.9.x, Java version: 17.x
```

## 2. 构建与测试

必须在**仓库内**构建：`pom.xml` 直接编译
[`../cpp/proto/grpc_service.proto`](../cpp/proto/grpc_service.proto)，只拷 `high_level/java`
会失败。

```bash
cd high_level/java
mvn -q -DskipTests package   # 首次约 2 分钟，之后几秒
mvn test                     # 28 个用例，约 10 秒，不需要机器人
```

预期输出：

```text
target/dobot-quad-sdk-2.0.0.jar
Tests run: 28, Failures: 0, Errors: 0, Skipped: 0
BUILD SUCCESS
```

首次构建慢就配 Maven 镜像，见[故障排查](#7-故障排查)。

## 3. 连机器人

网络（与 C++/Python SDK 一致）：

| 链路 | 机器人 IP | 传输 |
|---|---|---|
| 有线（推荐） | `192.168.5.2` | gRPC :50051、RTSP :8554、HTTP :22000/:1984 |
| Wi-Fi（`Rover-*`，密码 `12345678`） | `192.168.1.6` | 实际只有 gRPC 好用 |

```bash
./run.sh CurrentState 192.168.5.2:50051
```

预期输出：

```text
state      : READY
robot type : miniQuad
speed ratio: 10
rpy        : roll=0.000 pitch=-0.000 yaw=1.590
joint pos  : [0.66, 1.01, -2.56, ...]
```

`run.sh` 会自动构建、解析 classpath，再启动 `com.dobot.quad.examples.<Name>`，不用手工拷依赖包。

## 4. 在自己的项目里用

```bash
mvn -q -DskipTests install     # 把 com.dobot:dobot-quad-sdk:2.0.0 装进 ~/.m2
```

```xml
<dependency>
  <groupId>com.dobot</groupId>
  <artifactId>dobot-quad-sdk</artifactId>
  <version>2.0.0</version>
</dependency>
```

```java
import com.dobot.quad.Robot;

try (Robot robot = new Robot("192.168.5.2:50051")) {
    robot.config().setSpeedRatio(10);                 // 走路前务必先设档并读回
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

## 5. 部署到离线机器 / 机载电脑

目标机只要有 JRE 17，不需要 Maven、不需要外网：

```bash
# 构建机
mvn -q -DskipTests package dependency:copy-dependencies -DoutputDirectory=target/lib
scp -r target/classes target/lib user@robot-pc:/opt/dobot-java/

# 机器人工控机
java -cp "/opt/dobot-java/classes:/opt/dobot-java/lib/*" com.your.app.Main
```

`target/lib` 是 30 个运行时 jar，约 19 MB。如果**离线构建**（不只是运行），把装好的
`~/.m2/repository` 一起拷过去，用同一份 `settings.xml` 加 `-o` 构建。

## 6. 示例

| 示例 | 作用 |
|---|---|
| `ListMotions` | 当前状态下的动作及参数 |
| `CurrentState` | 状态机状态 + 遥测 |
| `WalkSequence` | `ready → walkForward(0.2) → standDown`，带进度输出 |
| `LedDemo` | 四条腿灯依次点亮后复位 |
| `VideoOpen` | 打开前视相机，打印 RTSP 地址 |
| `Estop` | 进 PASSIVE，再回 READY |

```bash
./run.sh ListMotions 192.168.5.2:50051
./run.sh WalkSequence 192.168.5.2:50051
./run.sh VideoOpen   192.168.5.2
```

源码在 [`src/main/java/com/dobot/quad/examples/`](src/main/java/com/dobot/quad/examples/)。

## 7. 故障排查

| 现象 | 原因 | 处理 |
|---|---|---|
| `mvn: command not found` | 没装 Maven / 不在 PATH | 见 §1 |
| `Unable to locate a Java Runtime` | PATH 里没有 JRE | 见 §1 |
| `JAVA_HOME ... not defined correctly` | brew 的 `openjdk@17` 是 keg-only | 按 §1 export |
| `UnsupportedClassVersionError ... class file version 61.0` | 用了 Java 11/8 运行 | 换 JDK 17+（`java -version`） |
| `Not connected to robot at ... (3s timeout)` | IP 错、网线/防火墙、机器人没开机 | `ping <ip>`，确认 50051 可达 |
| `TIMEOUT` | 机器人忙或动作流卡住 | 重试；查机器人主控 |
| `VIDEO_UNAVAILABLE` / `PORT_UNREACHABLE` | :22000 / :1984 / :8554 不通（Wi-Fi 常见） | 改用有线 |
| 首次构建很慢/超时 | Maven Central 慢 | 加下面的镜像 |
| 报找不到 `../cpp/proto/grpc_service.proto` | 只拷了 `high_level/java` | 在仓库内构建 |

可选 Maven 镜像（`~/.m2/settings.xml`）：

```xml
<settings>
  <mirrors>
    <mirror>
      <id>aliyun</id>
      <mirrorOf>*</mirrorOf>
      <url>https://maven.aliyun.com/repository/public</url>
    </mirror>
  </mirrors>
</settings>
```

没有机器人？用 `robot_controller` 的仿真（见 [`../robot_controller`](../robot_controller) 的
`start_sim_pc.sh`），gRPC 同样是 `:50051`，上面所有示例都能对 `127.0.0.1:50051` 跑。

## 8. 设计说明与限制

- **proto 共用**：构建直接编译 `../cpp/proto/grpc_service.proto`；消息由 `protoc` 生成，7 个 gRPC
  方法描述符在 `ServiceMethods.java` 里手写。`protoc-gen-grpc-java` 对 `osx-aarch_64` 只发 x86_64
  二进制，否则 Apple Silicon 上必须装 Rosetta。
- **视频**：SDK 只控制推流并返回 RTSP 地址，不解码媒体；与 C++/Python 不同，**不会自动重启**断掉的流
  （通过 `onStateChange` 上报）。
- **线程**：单线程使用，与 C++ 一致；进度回调在发起运动的线程上执行。
- **Ctrl+C**：Java 捕获不到 SIGINT；`enableSafetyReady()` 装的是 JVM shutdown hook，正常退出也会触发。
- 逐项差异见 [COMPAT.md](COMPAT.md)。

## 9. 安全

- 同时只跑一个客户端；本 SDK 没有安全仲裁器。
- 走路前 `setSpeedRatio(10)` 并读回确认。
- `estop()` 是软件 PASSIVE，不是硬件急停。
- `motion().kill()` 会停机器人主控；低层 DDS 电机控制前必须调用。

## 10. 已验证

- macOS arm64 与 Ubuntu 22.04 x86_64（Temurin 17.0.21）：`mvn clean test` 28/28。
- 对 `robot_controller` 仿真（`./main miniQuad sim`，gRPC :50051）端到端跑通
  `CurrentState` / `ListMotions` / `WalkSequence`（`READY → STAND_DOWN → STAND_UP → WALK →
  STAND_DOWN`，全部 `completed successfully`）。
- 空 `~/.m2` 首次构建（Maven Central）：2 分 11 秒。
- `mvn install` + 独立 consumer 工程：能编译、能运行。

## API

| 门面 | 方法 |
|---|---|
| `Robot` | `state() motion() config() led() video() estop() clearEstop() lastError() onProgress()` |
| `State` | `motions() name() telemetry() robotType() isQuad() isQuadWheel()` |
| `Motion` | `setState() ready() walk() standDown() passive() walkForward() walkBackward() moveLeft() moveRight() rotate() rotateLeft() rotateRight() circle() rotateWalk() lineWalk() velocitySequence() balancePitch() balanceYaw() balanceRoll() balanceHeight() balanceNeutral() balanceSequence() dynamicPose() staticPose() atomic() dance() wave() jump() recovery() changeMode() wheelLoco() drift() climb() kill()` |
| `Config` | `speedRatio() setSpeedRatio() obstacleAvoidance() setObstacleAvoidance()` |
| `Led` | `setLeg() setLegs() setAll() setBrightness() turnOff() reset()` |
| `Video` | `open() close() closeAll() stopStream() isStreaming() streamInfo() uri()` |

与 C++ 相同的规则：

- 枚举类参数非法（`setState("teleport")`、错误步态/动作名）抛 `IllegalArgumentException`；
- 数值参数钳位（`distance` 0–3 m、`angle` 0–3600°、`speedRatio` 10–100）；
- 返回 `false` 表示传输或机器人失败，读 `robot.lastError()`。

`ErrorCode` 与 C++ 完全一致（`NOT_CONNECTED`、`TIMEOUT`、`MOTION_FAILED`、`VIDEO_UNAVAILABLE`…）。

## 11. 目录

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
