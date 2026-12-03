# C++ examples

All examples use `dobot_quad::Robot` and the compiled `dobot_quad_client`
library. They need gRPC and a robot/mock. Build first:

```bash
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=ON
cmake --build build/cpp-sdk -j
```

Replace `<ip>` with the robot address, for example `192.168.5.2:50051`.

## Commands

### State

```bash
./build/cpp-sdk/list_motions <ip>
./build/cpp-sdk/current_state <ip>
./build/cpp-sdk/switch_state <ip> [state|action]
./build/cpp-sdk/telemetry <ip>
./build/cpp-sdk/config <ip>
```

`switch_state --help` lists valid states and atomic actions. Default target is
`balance_stand`.

### Motion

```bash
./build/cpp-sdk/walk_sequence <ip>
./build/cpp-sdk/follow_trajectory <ip>
./build/cpp-sdk/velocity_sequence <ip>
./build/cpp-sdk/line_walk <ip> [direction] [distance]
./build/cpp-sdk/rotation <ip> [direction] [angle]
./build/cpp-sdk/combo_sequence <ip>
./build/cpp-sdk/balance_sequence <ip>
./build/cpp-sdk/balance_monitor <ip>
```

- `line_walk` direction: `0` front, `1` back, `2` left, `3` right; default distance `0.5m`.
- `rotation` direction: `0` left, `1` right; default angle `90°`. It also runs a circle after the rotation.
- `follow_trajectory`/`velocity_sequence` send gRPC velocity chunks.
- `combo_sequence` runs several motions; test it in an open area.

### IO

```bash
./build/cpp-sdk/led <ip>
./build/cpp-sdk/video <ip>
```

`led` blinks all leg LEDs five times. `video` starts the RTSP stream and keeps it
open until you press Enter; it prints the URI and an `ffplay` command.

To watch the stream:

```bash
ffplay -rtsp_transport tcp 'rtsp://<robot-ip>:8554/camera1'
# or open the printed URI in VLC
```

If `open()` reports `port_unreachable`, check ports `8554` and `1984`:

```bash
nc -vz <robot-ip> 8554
curl http://<robot-ip>:1984/api/streams
```

Video media is RTSP, not gRPC.

### System

```bash
./build/cpp-sdk/estop <ip>
./build/cpp-sdk/kill_robot <ip>
```

`estop` performs a software passive stop, then `clear_estop`, then returns to
READY. It is not the hardware e-stop.

`kill_robot` switches to PASSIVE and terminates the controller process. Use it
only when you intentionally want to shut down the robot controller.

## Files

```text
state/    list_motions, current_state, switch_state, telemetry, config
motion/   walk_sequence, follow_trajectory, velocity_sequence, line_walk,
          rotation, combo_sequence, balance_sequence, balance_monitor
io/       led, video
system/   estop, kill_robot
common/   progress.h
```
