# Dobot Quad Java SDK

High-level gRPC client for Dobot quadruped (`miniQuad`) and wheel-legged (`miniQuadW`) robots.
Same contract and same wire protocol as [`../cpp`](../cpp) and [`../python`](../python): state
machine switching, locomotion, balance/pose, LED, software e-stop and camera video control.

- Java 17+, Maven 3.8+
- One `Robot` exposes `state() / motion() / config() / led() / video()`
- No media decoding: `video().open()` returns an RTSP address, your player pulls the stream
- Tests run without a robot (in-process gRPC server + local HTTP mock)

**Scope:** high-level gRPC only. The low-level DDS layer needs JNI bindings to CycloneDDS and is not
part of this module — use [`../python`](../python) or [`../cpp`](../cpp) for that.

## Build

```bash
cd high_level/java
mvn -q -DskipTests package     # -> target/dobot-quad-sdk-2.0.0.jar
mvn install                    # optional: install into the local Maven repository
```

First build downloads grpc-java/protobuf from Maven Central (network required).

## Quick start

```java
import com.dobot.quad.Robot;

try (Robot robot = new Robot("192.168.5.2:50051")) {
    robot.config().setSpeedRatio(10);
    robot.config().setObstacleAvoidance(true);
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

`ErrorCode` values are identical to C++ (`NOT_CONNECTED`, `TIMEOUT`, `MOTION_FAILED`, `VIDEO_UNAVAILABLE`, …).

## Examples

```bash
./run.sh ListMotions 192.168.5.2:50051
./run.sh CurrentState 192.168.5.2:50051
./run.sh WalkSequence 192.168.5.2:50051
./run.sh LedDemo     192.168.5.2:50051
./run.sh VideoOpen   192.168.5.2
./run.sh Estop       192.168.5.2:50051
```

`run.sh` builds the module, resolves the classpath and starts
`com.dobot.quad.examples.<Name>`. Sources are in
[`src/main/java/com/dobot/quad/examples/`](src/main/java/com/dobot/quad/examples/).

## Tests

```bash
mvn test
```

28 tests, no robot required:

| Suite | What it proves |
|---|---|
| `RequestsTest` | argument clamping / rejection, request shape |
| `RobotIntegrationTest` | all 7 RPCs over a real gRPC channel against an in-process server: state, telemetry, config, motion + progress stream, LED batch/padding, e-stop, failure paths |
| `VideoStreamManagerTest` | open waits for real data, ref counting, "leave it running for other watchers", force stop, no-data / unreachable errors |

## Layout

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

The proto is **not copied**: the build compiles
[`../cpp/proto/grpc_service.proto`](../cpp/proto/grpc_service.proto), so all three languages share one
IDL.

## Platform notes

- Verified on macOS arm64 (Temurin 17.0.21) and Ubuntu 22.04 x86_64 (Temurin 17.0.21):
  `mvn clean test` 28/28, plus an end-to-end run of `CurrentState`, `ListMotions` and
  `WalkSequence` against `robot_controller` sim (`./main miniQuad sim`, gRPC :50051).
- gRPC method descriptors are declared by hand in `ServiceMethods.java`. `protoc-gen-grpc-java` is
  published only as an x86_64 binary for `osx-aarch_64`, which breaks the Maven build on
  Apple-silicon Macs without Rosetta. Messages still come from `protoc`; only the 7 method
  descriptors are written out. See [COMPAT.md](COMPAT.md).

## Differences from C++ / Python

Naming, video recovery and a few defaults differ. Read [COMPAT.md](COMPAT.md) before porting code.
