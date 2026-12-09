# Dobot Quad Java SDK

[![Java](https://img.shields.io/badge/Java-17-orange?style=flat-square)](https://adoptium.net/)
[![Maven](https://img.shields.io/badge/Maven-3.8%2B-blue?style=flat-square)](https://maven.apache.org/)
[![gRPC](https://img.shields.io/badge/gRPC-1.60-2da44e?style=flat-square)](https://grpc.io/)
[![License](https://img.shields.io/badge/License-MIT-yellow?style=flat-square)](../../LICENSE)

Dobot 四足（`miniQuad`）/ 轮足（`miniQuadW`）机器人的高层 gRPC 客户端。契约与协议和
[`../cpp`](../cpp)、[`../python`](../python) 一致：状态机切换、步态运动、平衡/姿态、LED、软件急停、
相机视频控制。

> **范围**：只做高层 gRPC。低层 DDS 需要 CycloneDDS 的 JNI 绑定，不在本模块内——低层请用
> [`../python`](../python) 或 [`../cpp`](../cpp)。
>
> **版本**：2.0.0 ｜ **验证环境**：JDK 17（Temurin 17.0.21）、gRPC 1.60.0、protobuf 3.25.3

## 目录

1. [特性](#1-特性)
2. [环境要求](#2-环境要求)
3. [安装](#3-安装)
4. [构建与测试](#4-构建与测试)
5. [快速开始](#5-快速开始)
6. [在项目中使用](#6-在项目中使用)
7. [示例](#7-示例)
8. [API 参考](#8-api-参考)
9. [离线部署](#9-离线部署)
10. [故障排查](#10-故障排查)
11. [FAQ](#11-faq)
12. [平台与设计说明](#12-平台与设计说明)
13. [安全](#13-安全)
14. [与 C++ / Python 的差异](#14-与-c--python-的差异)
15. [目录结构](#15-目录结构)
16. [版本与验证](#16-版本与验证)
17. [许可证](#17-许可证)

## 1. 特性

- 一个 `Robot` 门面：`state() / motion() / config() / led() / video()`
- 覆盖完整高层能力：状态机切换、行走、平衡/姿态、LED、软件急停、视频控制
- 参数规则与 C++ 客户端一致：枚举非法抛异常，数值超限自动钳位
- 不解码媒体——`video().open()` 返回 RTSP 地址，由播放器拉流
- 测试不需要机器人：进程内 gRPC 服务端 + 本地 HTTP mock

## 2. 环境要求

| 项 | 要求 | 说明 |
|---|---|---|
| Java | **JDK 17+** | Java 11 运行会报 `UnsupportedClassVersionError`（class file 61） |
| 构建 | **Maven 3.8+** | 只在构建时需要；跑 jar 只要有 JRE 17 |
| 机器人 | `<ip>:50051` 可达的 `miniQuad` / `miniQuadW` | 或用 `robot_controller` 仿真 |
| 网络 | 首次构建能访问 Maven Central | 约 70 MB，2 分钟左右 |

手边没有机器人？`mvn test` 会用进程内服务端把整个客户端验证一遍。

## 3. 安装

### 3.1 macOS

```bash
brew install openjdk@17 maven
export JAVA_HOME="$(brew --prefix openjdk@17)"
export PATH="$JAVA_HOME/bin:$PATH"
```

`openjdk@17` 是 keg-only，这两行 `export` 不能省；否则 Maven 报
`JAVA_HOME ... not defined correctly`。

### 3.2 Ubuntu 22.04

```bash
sudo apt-get update && sudo apt-get install -y openjdk-17-jdk maven
```

### 3.3 免 root 安装（已验证）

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

把两条 `export` 写进 `~/.bashrc` 或 `~/.zshrc` 长期生效。

### 3.4 确认工具链

```bash
java -version   # openjdk 17.x
mvn -v          # Apache Maven 3.9.x, Java version: 17.x
```

## 4. 构建与测试

必须在**仓库内**构建：`pom.xml` 直接编译
[`../cpp/proto/grpc_service.proto`](../cpp/proto/grpc_service.proto)，只拷 `high_level/java`
无法构建。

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

首次构建慢就配 Maven 镜像，见 [§10](#10-故障排查)。

## 5. 快速开始

### 5.1 网络

| 链路 | 机器人 IP | 传输 |
|---|---|---|
| 有线（推荐） | `192.168.5.2` | gRPC :50051、RTSP :8554、HTTP :22000/:1984 |
| Wi-Fi（`Rover-*`，密码 `12345678`） | `192.168.1.6` | 实际只有 gRPC 好用 |

### 5.2 跑一个示例

```bash
./run.sh CurrentState 192.168.5.2:50051
```

```text
state      : READY
robot type : miniQuad
speed ratio: 10
rpy        : roll=0.000 pitch=-0.000 yaw=1.590
joint pos  : [0.66, 1.01, -2.56, ...]
```

`run.sh` 会自动构建、解析 classpath，再启动 `com.dobot.quad.examples.<Name>`，不用手工拷依赖包。

## 6. 在项目中使用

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

进度回调，在发起运动的那条线程上执行：

```java
robot.onProgress(p -> System.out.println(
    p.currentIndex() + "/" + p.totalMotions() + " " + p.motionId()));
```

软件急停：

```java
robot.estop();        // -> PASSIVE
robot.clearEstop();   // -> READY，仅在 PASSIVE 下有效
```

## 7. 示例

| 示例 | 作用 |
|---|---|
| `ListMotions` | 当前状态下的动作及参数 |
| `CurrentState` | 状态机状态与遥测 |
| `WalkSequence` | `ready → walkForward(0.2) → standDown`，带进度输出 |
| `LedDemo` | 四条腿灯依次点亮后复位 |
| `VideoOpen` | 打开前视相机，打印 RTSP 地址 |
| `Estop` | 进 PASSIVE，再回 READY |

```bash
./run.sh <Example> [address]
```

| 参数 | 默认值 | 说明 |
|---|---|---|
| `<Example>` | `ListMotions` | 上表中的示例类名 |
| `[address]` | `192.168.5.2:50051` | 机器人地址，`ip:port` |
| `MVN`（环境变量） | `mvn` | Maven 可执行文件路径 |
| `JAVA_HOME`（环境变量） | — | 编译与运行用的 JDK 17+ |

源码在 [`src/main/java/com/dobot/quad/examples/`](src/main/java/com/dobot/quad/examples/)。

## 8. API 参考

| 门面 | 方法 |
|---|---|
| `Robot` | `state() motion() config() led() video() estop() clearEstop() lastError() onProgress()` |
| `State` | `motions() name() telemetry() robotType() isQuad() isQuadWheel()` |
| `Motion` | `setState() ready() walk() standDown() passive() walkForward() walkBackward() moveLeft() moveRight() rotate() rotateLeft() rotateRight() circle() rotateWalk() lineWalk() velocitySequence() balancePitch() balanceYaw() balanceRoll() balanceHeight() balanceNeutral() balanceSequence() dynamicPose() staticPose() atomic() dance() wave() jump() recovery() changeMode() wheelLoco() drift() climb() kill()` |
| `Config` | `speedRatio() setSpeedRatio() obstacleAvoidance() setObstacleAvoidance()` |
| `Led` | `setLeg() setLegs() setAll() setBrightness() turnOff() reset()` |
| `Video` | `open() close() closeAll() stopStream() isStreaming() streamInfo() uri()` |

与 C++ 客户端相同的规则：

- 枚举类参数非法（`setState("teleport")`、错误步态或动作名）抛 `IllegalArgumentException`；
- 数值参数钳位（`distance` 0–3 m、`angle` 0–3600°、`speedRatio` 10–100）；
- 返回 `false` 表示传输或机器人失败，读 `robot.lastError()`。

`ErrorCode` 与 C++ 完全一致（`NOT_CONNECTED`、`TIMEOUT`、`MOTION_FAILED`、`VIDEO_UNAVAILABLE`…）。

## 9. 离线部署

目标机只要有 JRE 17，不需要 Maven、不需要外网：

```bash
# 构建机
mvn -q -DskipTests package dependency:copy-dependencies -DoutputDirectory=target/lib
scp -r target/classes target/lib user@robot-pc:/opt/dobot-java/

# 机器人工控机
java -cp "/opt/dobot-java/classes:/opt/dobot-java/lib/*" com.your.app.Main
```

`target/lib` 是 30 个运行时 jar，约 19 MB。如果要在目标机上**离线构建**（不只是运行），把装好的
`~/.m2/repository` 一起拷过去，保持同一份 `settings.xml`，加 `-o` 构建。

## 10. 故障排查

| 现象 | 原因 | 处理 |
|---|---|---|
| `mvn: command not found` | 没装 Maven 或不在 PATH | 见 [§3](#3-安装) |
| `Unable to locate a Java Runtime` | PATH 里没有 JRE | 见 [§3](#3-安装) |
| `JAVA_HOME ... not defined correctly` | brew 的 `openjdk@17` 是 keg-only | 按 [§3.1](#31-macos) export |
| `UnsupportedClassVersionError ... class file version 61.0` | 用了 Java 11/8 运行 | 换 JDK 17+（`java -version`） |
| `Not connected to robot at ... (3s timeout)` | IP 错、网线/防火墙、机器人没开机 | `ping <ip>`，确认 50051 可达 |
| `TIMEOUT` | 机器人忙，或动作流卡住 | 重试；检查机器人主控 |
| `VIDEO_UNAVAILABLE` / `PORT_UNREACHABLE` | :22000 / :1984 / :8554 不通（Wi-Fi 常见） | 改用有线 |
| 首次构建很慢或超时 | Maven Central 慢 | 加下面的镜像 |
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

没有机器人？启动 `robot_controller` 仿真（`start_sim_pc.sh`，gRPC 同样是 `:50051`），
上面所有示例都能对 `127.0.0.1:50051` 跑。

## 11. FAQ

**能用 Java 11 吗？**
不能。产物按 Java 17 编译（class file 61）。

**能用 Gradle 吗？**
可以。SDK 是普通 Maven 构件：先 `mvn install`，任何构建工具按
`com.dobot:dobot-quad-sdk:2.0.0` 引用即可。

**支持 Windows 吗？**
未验证。Java 代码本身跨平台，但 `run.sh` 与文档流程基于 bash，建议用 WSL2。

**一个进程能控制多台机器人吗？**
每个地址建一个 `Robot`。Java 客户端没有全局状态，但并发使用未验证——每个 `Robot` 保持单线程。

**低层 DDS 接口在哪？**
不在本模块。Java 需要 CycloneDDS 的 JNI 绑定，请用 Python 或 C++ SDK。

**视频为什么还要额外端口？**
SDK 只通过 HTTP 开推流、读状态，媒体走 RTSP；端口被挡（Wi-Fi 常见）时 `video().open()`
报 `PORT_UNREACHABLE`。

## 12. 平台与设计说明

- **proto 共用**：构建直接编译 `../cpp/proto/grpc_service.proto`。消息由 `protoc` 生成，
  7 个 gRPC 方法描述符写在 `ServiceMethods.java` 里——`protoc-gen-grpc-java` 对 `osx-aarch_64`
  只发 x86_64 二进制，在 Apple Silicon 上会要求安装 Rosetta。
- **视频**：只做控制面，返回 RTSP 地址、不解码媒体；与 C++/Python 不同，**不会自动重启**断掉的流，
  断流通过 `onStateChange` 上报。
- **线程**：每个 `Robot` 单线程使用，与 C++ 一致；进度回调在发起运动的线程上执行。
- **Ctrl+C**：Java 捕获不到 SIGINT；`enableSafetyReady()` 装的是 JVM shutdown hook，正常退出也会触发。
- **平台**：已在 macOS arm64 与 Ubuntu 22.04 x86_64 验证；其他平台理论可用但未验证。

## 13. 安全

- 同时只跑一个客户端；本 SDK 没有安全仲裁器。
- 走路前 `setSpeedRatio(10)` 并读回确认。
- `estop()` 是软件 PASSIVE，不是硬件急停。
- `motion().kill()` 会停机器人主控；低层 DDS 电机控制前必须调用。

## 14. 与 C++ / Python 的差异

命名、视频自愈和少量默认值不同，移植代码前先看 [COMPAT.md](COMPAT.md)。

## 15. 目录结构

```text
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

## 16. 版本与验证

| 日期 | 环境 | 结果 |
|---|---|---|
| 2026-12-09 | macOS arm64，Temurin 17.0.21 | `mvn clean test`：28/28 |
| 2026-12-09 | Ubuntu 22.04 x86_64，Temurin 17.0.21 | `mvn clean test`：28/28 |
| 2026-12-09 | `robot_controller` 仿真，gRPC :50051 | `CurrentState` / `ListMotions` / `WalkSequence` 端到端 |
| 2026-12-09 | 空 `~/.m2`，Maven Central | 首次构建 2 分 11 秒 |
| 2026-12-09 | 独立 consumer 工程 | `mvn install` + 依赖引用：编译、运行通过 |

## 17. 许可证

MIT，见 [LICENSE](../../LICENSE)。
