# Dobot Quad Java SDK

High-level gRPC client for Dobot quadruped (`miniQuad`) and wheel-legged (`miniQuadW`) robots.
Same contract and same wire protocol as [`../cpp`](../cpp) and [`../python`](../python): state
machine switching, locomotion, balance/pose, LED, software e-stop and camera video control.

**Scope:** high-level gRPC only. The low-level DDS layer needs JNI bindings to CycloneDDS and is not
part of this module — use [`../python`](../python) or [`../cpp`](../cpp) for that.

## 0. What you need

| | Requirement | Notes |
|---|---|---|
| Java | **JDK 17+** | Java 11 fails at run time (`UnsupportedClassVersionError`, class file 61) |
| Build | **Maven 3.8+** | only to build; running the jar needs just a JRE 17 |
| Robot | `miniQuad` / `miniQuadW` reachable at `<ip>:50051` | or the `robot_controller` simulator |
| Network | Maven Central for the first build | ~70 MB, about 2 minutes |

No robot at hand? `mvn test` validates the whole client against an in-process gRPC server.

## 1. Install the toolchain

### macOS

```bash
brew install openjdk@17 maven
export JAVA_HOME="$(brew --prefix openjdk@17)"
export PATH="$JAVA_HOME/bin:$PATH"
```

`openjdk@17` is keg-only, so the two `export` lines are required — without them Maven reports
`JAVA_HOME ... not defined correctly`.

### Ubuntu 22.04

```bash
sudo apt-get update && sudo apt-get install -y openjdk-17-jdk maven
```

### Portable (no root, offline-friendly, verified on macOS arm64 + Ubuntu x86_64)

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

Add the two `export` lines to `~/.bashrc` / `~/.zshrc` to keep them.

Check both:

```bash
java -version   # openjdk 17.x
mvn -v          # Apache Maven 3.9.x, Java version: 17.x
```

## 2. Build and test

The build must run **inside this repository** — `pom.xml` compiles
[`../cpp/proto/grpc_service.proto`](../cpp/proto/grpc_service.proto), so copying `high_level/java`
alone will fail.

```bash
cd high_level/java
mvn -q -DskipTests package   # first run ~2 min, then a few seconds
mvn test                     # 28 tests, ~10 s, no robot needed
```

Expected:

```text
target/dobot-quad-sdk-2.0.0.jar
Tests run: 28, Failures: 0, Errors: 0, Skipped: 0
BUILD SUCCESS
```

If the first build is slow, configure a Maven mirror — see [Troubleshooting](#7-troubleshooting).

## 3. Connect to a robot

Network (same as the C++/Python SDKs):

| Link | Robot IP | Transport |
|---|---|---|
| Wired (recommended) | `192.168.5.2` | gRPC :50051, RTSP :8554, HTTP :22000/:1984 |
| Wi-Fi (`Rover-*`, password `12345678`) | `192.168.1.6` | gRPC only in practice |

```bash
./run.sh CurrentState 192.168.5.2:50051
```

Expected output:

```text
state      : READY
robot type : miniQuad
speed ratio: 10
rpy        : roll=0.000 pitch=-0.000 yaw=1.590
joint pos  : [0.66, 1.01, -2.56, ...]
```

`run.sh` builds the module, resolves the classpath and starts
`com.dobot.quad.examples.<Name>` — no need to copy dependency jars around.

## 4. Use it in your own project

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
    robot.config().setSpeedRatio(10);                 // always verify before walking
    robot.motion().walkForward(0.2f);
}
```

Progress callback (runs on the thread that started the motion):

```java
robot.onProgress(p -> System.out.println(p.currentIndex() + "/" + p.totalMotions() + " " + p.motionId()));
```

Software e-stop:

```java
robot.estop();        // -> PASSIVE
robot.clearEstop();   // -> READY, only valid in PASSIVE
```

This is a software passive stop, **not** the hardware e-stop. Keep the physical e-stop within reach.

## 5. Deploy to an offline / robot-mounted PC

The target only needs a JRE 17 — no Maven, no network:

```bash
# build machine
mvn -q -DskipTests package dependency:copy-dependencies -DoutputDirectory=target/lib
scp -r target/classes target/lib user@robot-pc:/opt/dobot-java/

# robot PC
java -cp "/opt/dobot-java/classes:/opt/dobot-java/lib/*" com.your.app.Main
```

`target/lib` holds the 30 runtime jars (~19 MB). For an offline *build* (not just run), copy a
populated `~/.m2/repository` to the target and build with the same `settings.xml` plus `-o`.

## 6. Examples

| Example | What it does |
|---|---|
| `ListMotions` | motions offered in the current state, with parameters |
| `CurrentState` | FSM state + telemetry |
| `WalkSequence` | `ready → walkForward(0.2) → standDown` with progress |
| `LedDemo` | four leg lights, then reset |
| `VideoOpen` | open the front camera and print the RTSP address |
| `Estop` | PASSIVE, then back to READY |

```bash
./run.sh ListMotions 192.168.5.2:50051
./run.sh WalkSequence 192.168.5.2:50051
./run.sh VideoOpen   192.168.5.2
```

Sources: [`src/main/java/com/dobot/quad/examples/`](src/main/java/com/dobot/quad/examples/).

## 7. Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| `mvn: command not found` | Maven not installed / not on PATH | §1 |
| `Unable to locate a Java Runtime` | no JRE on PATH | §1 |
| `JAVA_HOME environment variable is not defined correctly` | brew `openjdk@17` is keg-only | export `JAVA_HOME`/`PATH` as in §1 |
| `UnsupportedClassVersionError ... class file version 61.0` | ran with Java 11/8 | use JDK 17+ (`java -version`) |
| `Not connected to robot at ... (3s timeout)` | wrong IP, cable, firewall, robot off | `ping <ip>`, check port 50051 |
| `TIMEOUT` | robot busy or the motion stream stalled | retry; check the robot controller |
| `VIDEO_UNAVAILABLE` / `PORT_UNREACHABLE` | :22000 / :1984 / :8554 blocked (common on Wi-Fi) | use the wired network |
| First build very slow / timeouts | Maven Central | add the mirror block below |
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

No robot? Run the `robot_controller` simulator (see [`../robot_controller`](../robot_controller),
`start_sim_pc.sh`) — it serves the same gRPC API on `:50051`, so every example above works against
`127.0.0.1:50051`.

## 8. Design notes and limits

- **Proto is shared:** the build compiles `../cpp/proto/grpc_service.proto`; messages are generated,
  the 7 gRPC method descriptors are declared in `ServiceMethods.java`. `protoc-gen-grpc-java` only
  ships an x86_64 binary for `osx-aarch_64`, which would force Rosetta on Apple silicon.
- **Video:** the SDK only controls the stream and returns an RTSP URI; it never decodes media.
  Unlike C++/Python it does **not** auto-restart a dropped stream (reported via `onStateChange`).
- **Threading:** one thread at a time, like the C++ client. The progress callback runs on the
  thread that started the motion.
- **Ctrl+C:** Java cannot intercept SIGINT; `enableSafetyReady()` installs a JVM shutdown hook that
  runs on Ctrl+C **and** on a normal exit.
- Details and per-API differences: [COMPAT.md](COMPAT.md).

## 9. Safety

- One client at a time; this SDK has no safety arbiter.
- `setSpeedRatio(10)` and read it back before walking.
- `estop()` is a software PASSIVE stop, not the hardware e-stop.
- `motion().kill()` stops the robot controller; it is required before low-level DDS motor control.

## 10. Verified

- macOS arm64 and Ubuntu 22.04 x86_64, Temurin 17.0.21: `mvn clean test` 28/28.
- End-to-end against `robot_controller` sim (`./main miniQuad sim`, gRPC :50051):
  `CurrentState` / `ListMotions` / `WalkSequence` (`READY → STAND_DOWN → STAND_UP → WALK →
  STAND_DOWN`, all `completed successfully`).
- First build from an empty `~/.m2` over Maven Central: 2 min 11 s.
- `mvn install` + a separate consumer project: compiles and runs.

## API

| Facade | Methods |
|---|---|
| `Robot` | `state() motion() config() led() video() estop() clearEstop() lastError() onProgress()` |
| `State` | `motions() name() telemetry() robotType() isQuad() isQuadWheel()` |
| `Motion` | `setState() ready() walk() standDown() passive() walkForward() walkBackward() moveLeft() moveRight() rotate() rotateLeft() rotateRight() circle() rotateWalk() lineWalk() velocitySequence() balancePitch() balanceYaw() balanceRoll() balanceHeight() balanceNeutral() balanceSequence() dynamicPose() staticPose() atomic() dance() wave() jump() recovery() changeMode() wheelLoco() drift() climb() kill()` |
| `Config` | `speedRatio() setSpeedRatio() obstacleAvoidance() setObstacleAvoidance()` |
| `Led` | `setLeg() setLegs() setAll() setBrightness() turnOff() reset()` |
| `Video` | `open() close() closeAll() stopStream() isStreaming() streamInfo() uri()` |

Rules kept from the C++ client:

- invalid enum-like arguments (`setState("teleport")`, bad gait/action) throw `IllegalArgumentException`;
- numeric arguments are clamped (`distance` 0–3 m, `angle` 0–3600°, `speedRatio` 10–100);
- a `false` return means a transport or robot failure — read `robot.lastError()`.

`ErrorCode` values are identical to C++ (`NOT_CONNECTED`, `TIMEOUT`, `MOTION_FAILED`,
`VIDEO_UNAVAILABLE`, …).

## 11. Layout

```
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
