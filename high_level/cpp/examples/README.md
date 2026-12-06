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
./build/cpp-sdk/bin/state/list_motions <ip>
./build/cpp-sdk/bin/state/current_state <ip>
./build/cpp-sdk/bin/state/switch_state <ip> [state|action]
./build/cpp-sdk/bin/state/telemetry <ip>
./build/cpp-sdk/bin/state/config <ip>
```

`switch_state --help` lists valid states and atomic actions. Default target is
`balance_stand`.

### Motion

```bash
./build/cpp-sdk/bin/motion/walk_sequence <ip>
./build/cpp-sdk/bin/motion/follow_trajectory <ip>
./build/cpp-sdk/bin/motion/velocity_sequence <ip>
./build/cpp-sdk/bin/motion/line_walk <ip> [direction] [distance]
./build/cpp-sdk/bin/motion/rotation <ip> [direction] [angle]
./build/cpp-sdk/bin/motion/combo_sequence <ip>
./build/cpp-sdk/bin/motion/balance_sequence <ip>
./build/cpp-sdk/bin/motion/balance_monitor <ip>
```

- `line_walk` direction: `0` front, `1` back, `2` left, `3` right; default distance `0.5m`.
- `rotation` direction: `0` left, `1` right; default angle `90°`. It also runs a circle after the rotation.
- `follow_trajectory`/`velocity_sequence` send gRPC velocity chunks.
- `combo_sequence` runs several motions; test it in an open area.
- Invalid direction/gait exits with code `2` and prints the accepted values; distances and angles are clamped.

### IO

```bash
./build/cpp-sdk/bin/io/led <ip>
./build/cpp-sdk/bin/io/video <ip>
```

`led` blinks all leg LEDs through red/green/blue/yellow/cyan/purple/white, four cycles. `video` starts the RTSP stream and keeps it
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

### Motion sequence (gRPC only)

```bash
./build/cpp-sdk/bin/motion/motion_sequence <ip>
```

It rotates 360°, walks forward 0.5m, plays `groove` and `bounce`, rotates 360° again, then returns to `READY`.
All commands use gRPC; no DDS dependency.

### System

```bash
./build/cpp-sdk/bin/system/estop <ip>
./build/cpp-sdk/bin/system/kill_robot <ip>
```

`estop` performs a software passive stop, then `clear_estop`, then returns to
READY. It is not the hardware e-stop.

`kill_robot` switches to PASSIVE and terminates the controller process. Use it
only when you intentionally want to shut down the robot controller.

## Files

```text
state/    list_motions, current_state, switch_state, telemetry, config
motion/   walk_sequence, follow_trajectory, velocity_sequence, line_walk,
          rotation, motion_sequence, combo_sequence, balance_sequence, balance_monitor
io/       led, video
system/   estop, kill_robot
common/   progress.h
```
