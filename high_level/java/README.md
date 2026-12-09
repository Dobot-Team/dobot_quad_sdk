# Dobot Quad Java SDK

[![Java](https://img.shields.io/badge/Java-17-orange?style=flat-square)](https://adoptium.net/)
[![Maven](https://img.shields.io/badge/Maven-3.8%2B-blue?style=flat-square)](https://maven.apache.org/)
[![gRPC](https://img.shields.io/badge/gRPC-1.60-2da44e?style=flat-square)](https://grpc.io/)
[![License](https://img.shields.io/badge/License-MIT-yellow?style=flat-square)](../../LICENSE)

High-level gRPC client for Dobot quadruped (`miniQuad`) and wheel-legged (`miniQuadW`) robots.
Same contract and wire protocol as [`../cpp`](../cpp) and [`../python`](../python): state-machine
switching, locomotion, balance/pose, LED, software e-stop and camera video control.

> **Scope:** high-level gRPC only. The low-level DDS layer requires JNI bindings to CycloneDDS and
> is not part of this module — use [`../python`](../python) or [`../cpp`](../cpp) for that.
>
> **Version:** 2.0.0 · **Tested with:** JDK 17 (Temurin 17.0.21), gRPC 1.60.0, protobuf 3.25.3

## Contents

1. [Features](#1-features)
2. [Requirements](#2-requirements)
3. [Installation](#3-installation)
4. [Build and test](#4-build-and-test)
5. [Quick start](#5-quick-start)
6. [Use it in your project](#6-use-it-in-your-project)
7. [Examples](#7-examples)
8. [API reference](#8-api-reference)
9. [Deploy to an offline machine](#9-deploy-to-an-offline-machine)
10. [Troubleshooting](#10-troubleshooting)
11. [FAQ](#11-faq)
12. [Platform and design notes](#12-platform-and-design-notes)
13. [Safety](#13-safety)
14. [Differences from C++ / Python](#14-differences-from-c--python)
15. [Layout](#15-layout)
16. [Version and verification](#16-version-and-verification)
17. [License](#17-license)

## 1. Features

- One `Robot` facade: `state() / motion() / config() / led() / video()`
- Full high-level surface: FSM switching, walking, balance/pose, LED, software e-stop, video control
- Argument rules identical to the C++ client: invalid enums throw, numeric ranges clamp
- No media decoding — `video().open()` returns an RTSP URI; your player pulls the stream
- Tests need no robot: in-process gRPC server plus local HTTP mock

## 2. Requirements

| Item | Requirement | Notes |
|---|---|---|
| Java | **JDK 17+** | Java 11 fails at run time with `UnsupportedClassVersionError` (class file 61) |
| Build | **Maven 3.8+** | build only; running the jar needs a JRE 17 only |
| Robot | `miniQuad` / `miniQuadW` at `<ip>:50051` | or the `robot_controller` simulator |
| Network | Maven Central for the first build | about 70 MB, roughly 2 minutes |

No robot at hand? `mvn test` exercises the whole client against an in-process server.

## 3. Installation

### 3.1 macOS

```bash
brew install openjdk@17 maven
export JAVA_HOME="$(brew --prefix openjdk@17)"
export PATH="$JAVA_HOME/bin:$PATH"
```

`openjdk@17` is keg-only, so the two `export` lines are required; without them Maven reports
`JAVA_HOME ... not defined correctly`.

### 3.2 Ubuntu 22.04

```bash
sudo apt-get update && sudo apt-get install -y openjdk-17-jdk maven
```

### 3.3 Portable, no root (verified)

```bash
# Replace linux/x64 with mac/aarch64 or mac/x64 for your machine.
curl -fL -o /tmp/jdk17.tar.gz \
  "https://api.adoptium.net/v3/binary/latest/17/ga/linux/x64/jdk/hotspot/normal/eclipse"
mkdir -p ~/tools/jdk17 && tar xzf /tmp/jdk17.tar.gz -C ~/tools/jdk17 --strip-components=1

curl -fL -o /tmp/maven.tar.gz \
  "https://repo1.maven.org/maven2/org/apache/maven/apache-maven/3.9.9/apache-maven-3.9.9-bin.tar.gz"
tar xzf /tmp/maven.tar.gz -C ~/tools

export JAVA_HOME="$HOME/tools/jdk17"
export PATH="$JAVA_HOME/bin:$HOME/tools/apache-maven-3.9.9/bin:$PATH"
```

Add both `export` lines to `~/.bashrc` or `~/.zshrc` to keep them.

### 3.4 Verify the toolchain

```bash
java -version   # openjdk 17.x
mvn -v          # Apache Maven 3.9.x, Java version: 17.x
```

## 4. Build and test

The build must run **inside this repository**: `pom.xml` compiles
[`../cpp/proto/grpc_service.proto`](../cpp/proto/grpc_service.proto), so a copy of
`high_level/java` alone cannot be built.

```bash
cd high_level/java
mvn -q -DskipTests package   # first run ~2 min, then a few seconds
mvn test                     # 28 tests, ~10 s, no robot required
```

Expected output:

```text
target/dobot-quad-sdk-2.0.0.jar
Tests run: 28, Failures: 0, Errors: 0, Skipped: 0
BUILD SUCCESS
```

If the first build is slow, configure a mirror — see [§10](#10-troubleshooting).

## 5. Quick start

### 5.1 Network

| Link | Robot IP | Transports |
|---|---|---|
| Wired (recommended) | `192.168.5.2` | gRPC :50051, RTSP :8554, HTTP :22000/:1984 |
| Wi-Fi (`Rover-*`, password `12345678`) | `192.168.1.6` | gRPC only in practice |

### 5.2 Run an example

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

`run.sh` builds the module, resolves the classpath and starts
`com.dobot.quad.examples.<Name>`; no dependency jars to copy around.

## 6. Use it in your project

```bash
mvn -q -DskipTests install     # installs com.dobot:dobot-quad-sdk:2.0.0 into ~/.m2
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
    robot.config().setSpeedRatio(10);                 // always set and read back before walking
    robot.motion().walkForward(0.2f);
}
```

Progress callback, on the thread that started the motion:

```java
robot.onProgress(p -> System.out.println(
    p.currentIndex() + "/" + p.totalMotions() + " " + p.motionId()));
```

Software e-stop:

```java
robot.estop();        // -> PASSIVE
robot.clearEstop();   // -> READY, only valid in PASSIVE
```

## 7. Examples

| Example | What it does |
|---|---|
| `ListMotions` | motions offered in the current state, with parameters |
| `CurrentState` | FSM state and telemetry |
| `WalkSequence` | `ready → walkForward(0.2) → standDown` with progress output |
| `LedDemo` | four leg lights, then reset |
| `VideoOpen` | open the front camera and print the RTSP URI |
| `Estop` | PASSIVE, then back to READY |

```bash
./run.sh <Example> [address]
```

| Parameter | Default | Description |
|---|---|---|
| `<Example>` | `ListMotions` | example class name from the table above |
| `[address]` | `192.168.5.2:50051` | robot address, `ip:port` |
| `MVN` (env) | `mvn` | path to the Maven executable |
| `JAVA_HOME` (env) | — | JDK 17+ used for compile and run |

Sources: [`src/main/java/com/dobot/quad/examples/`](src/main/java/com/dobot/quad/examples/).

## 8. API reference

| Facade | Methods |
|---|---|
| `Robot` | `state() motion() config() led() video() estop() clearEstop() lastError() onProgress()` |
| `State` | `motions() name() telemetry() robotType() isQuad() isQuadWheel()` |
| `Motion` | `setState() ready() walk() standDown() passive() walkForward() walkBackward() moveLeft() moveRight() rotate() rotateLeft() rotateRight() circle() rotateWalk() lineWalk() velocitySequence() balancePitch() balanceYaw() balanceRoll() balanceHeight() balanceNeutral() balanceSequence() dynamicPose() staticPose() atomic() dance() wave() jump() recovery() changeMode() wheelLoco() drift() climb() kill()` |
| `Config` | `speedRatio() setSpeedRatio() obstacleAvoidance() setObstacleAvoidance()` |
| `Led` | `setLeg() setLegs() setAll() setBrightness() turnOff() reset()` |
| `Video` | `open() close() closeAll() stopStream() isStreaming() streamInfo() uri()` |

Rules kept from the C++ client:

- invalid enum-like arguments (`setState("teleport")`, bad gait or action) throw
  `IllegalArgumentException`;
- numeric arguments are clamped (`distance` 0–3 m, `angle` 0–3600°, `speedRatio` 10–100);
- a `false` return means a transport or robot failure — read `robot.lastError()`.

`ErrorCode` values are identical to C++ (`NOT_CONNECTED`, `TIMEOUT`, `MOTION_FAILED`,
`VIDEO_UNAVAILABLE`, …).

## 9. Deploy to an offline machine

The target needs a JRE 17 only — no Maven, no network:

```bash
# build machine
mvn -q -DskipTests package dependency:copy-dependencies -DoutputDirectory=target/lib
scp -r target/classes target/lib user@robot-pc:/opt/dobot-java/

# robot PC
java -cp "/opt/dobot-java/classes:/opt/dobot-java/lib/*" com.your.app.Main
```

`target/lib` holds 30 runtime jars (~19 MB). For an offline *build* (not just a run), copy a
populated `~/.m2/repository` to the target, keep the same `settings.xml`, and build with `-o`.

## 10. Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| `mvn: command not found` | Maven missing or not on PATH | [§3](#3-installation) |
| `Unable to locate a Java Runtime` | no JRE on PATH | [§3](#3-installation) |
| `JAVA_HOME ... not defined correctly` | brew `openjdk@17` is keg-only | export `JAVA_HOME` and `PATH` as in [§3.1](#31-macos) |
| `UnsupportedClassVersionError ... class file version 61.0` | ran with Java 11 or 8 | use JDK 17+ (`java -version`) |
| `Not connected to robot at ... (3s timeout)` | wrong IP, cable, firewall, robot off | `ping <ip>`, check port 50051 |
| `TIMEOUT` | robot busy, or the motion stream stalled | retry; check the robot controller |
| `VIDEO_UNAVAILABLE` / `PORT_UNREACHABLE` | :22000 / :1984 / :8554 blocked (common on Wi-Fi) | use the wired network |
| First build very slow or timing out | Maven Central | add the mirror below |
| `../cpp/proto/grpc_service.proto` not found | built a copy of `high_level/java` only | build inside the repository |

Optional Maven mirror (`~/.m2/settings.xml`):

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

No robot? Start the `robot_controller` simulator (separate repository, `start_sim_pc.sh`); it
serves the same gRPC API on `:50051`, so every example works against `127.0.0.1:50051`.

## 11. FAQ

**Can I run it on Java 11?**
No. The artifact is compiled for Java 17 (class file 61).

**Can I use Gradle?**
Yes. The SDK is a plain Maven artifact; `mvn install` it once, then depend on
`com.dobot:dobot-quad-sdk:2.0.0` from any build tool.

**Does it work on Windows?**
Not verified. The Java code is platform-neutral, but `run.sh` and the documented flow are
bash-based; WSL2 is the safe option.

**Can I control several robots from one process?**
Create one `Robot` per address. The Java client keeps no global state, but concurrent use has not
been tested — keep one thread per `Robot`.

**Where is the low-level DDS API?**
Not in this module. Java would need JNI bindings to CycloneDDS; use the Python or C++ SDK.

**Why does the video API need extra ports?**
The SDK only switches streaming on and reads camera state over HTTP; media goes over RTSP. If
those ports are blocked (typically on Wi-Fi), `video().open()` fails with `PORT_UNREACHABLE`.

## 12. Platform and design notes

- **Shared proto:** the build compiles `../cpp/proto/grpc_service.proto`. Messages come from
  `protoc`; the 7 gRPC method descriptors are declared in `ServiceMethods.java`, because
  `protoc-gen-grpc-java` ships only an x86_64 binary for `osx-aarch_64` (it would require Rosetta
  on Apple silicon).
- **Video:** control plane only — the SDK returns an RTSP URI and never decodes media. Unlike
  C++/Python it does not auto-restart a dropped stream; losses are reported through
  `onStateChange`.
- **Threading:** one thread per `Robot`, like the C++ client. The progress callback runs on the
  thread that started the motion.
- **Ctrl+C:** Java cannot intercept SIGINT; `enableSafetyReady()` installs a JVM shutdown hook that
  runs on Ctrl+C and on a normal exit.
- **Platforms:** verified on macOS arm64 and Ubuntu 22.04 x86_64; other platforms are theoretically
  supported but untested.

## 13. Safety

- Run one client at a time; this SDK has no safety arbiter.
- Call `setSpeedRatio(10)` and read it back before walking.
- `estop()` is a software PASSIVE stop, not the hardware e-stop.
- `motion().kill()` stops the robot controller and is required before low-level DDS motor control.

## 14. Differences from C++ / Python

Naming, video recovery and a few defaults differ. Read [COMPAT.md](COMPAT.md) before porting code.

## 15. Layout

```text
high_level/java/
├── pom.xml                       # protoc for messages; gRPC methods declared in code
├── run.sh
└── src/main/java/com/dobot/quad/
    ├── Robot.java                # facade
    ├── Transport.java            # internal: channel, deadlines, error mapping
    ├── ServiceMethods.java       # the 7 gRPC method descriptors
    ├── State / Motion / Config / Led / Video
    ├── video/                    # control plane: probe, ref count, URIs
    └── examples/
```

## 16. Version and verification

| Date | Environment | Result |
|---|---|---|
| 2026-12-09 | macOS arm64, Temurin 17.0.21 | `mvn clean test`: 28/28 |
| 2026-12-09 | Ubuntu 22.04 x86_64, Temurin 17.0.21 | `mvn clean test`: 28/28 |
| 2026-12-09 | `robot_controller` sim, gRPC :50051 | `CurrentState` / `ListMotions` / `WalkSequence` end-to-end |
| 2026-12-09 | empty `~/.m2`, Maven Central | first build 2 min 11 s |
| 2026-12-09 | separate consumer project | `mvn install` + dependency: compiles and runs |

## 17. License

MIT — see [LICENSE](../../LICENSE).
