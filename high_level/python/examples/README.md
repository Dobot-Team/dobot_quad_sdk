# Python examples

Install once, then run from the repository root:

```bash
bash high_level/python/install.sh
```

Replace `<ip>` with the robot address, for example `192.168.5.2:50051`.

## Commands

### State

```bash
python high_level/python/examples/state/list_motions.py <ip>
python high_level/python/examples/state/current_state.py <ip>
python high_level/python/examples/state/switch_state.py <ip> [state|action]
python high_level/python/examples/state/telemetry.py <ip>
python high_level/python/examples/state/config.py <ip>
```

`switch_state.py --help` lists valid targets. Default is `balance_stand`.

### Motion

```bash
python high_level/python/examples/motion/walk_sequence.py <ip>
python high_level/python/examples/motion/follow_trajectory.py <ip>
python high_level/python/examples/motion/velocity_sequence.py <ip>
python high_level/python/examples/motion/motion_sequence.py <ip>
python high_level/python/examples/motion/line_walk.py <ip> [direction] [distance]
python high_level/python/examples/motion/rotation.py <ip> [direction] [angle]
python high_level/python/examples/motion/combo_sequence.py <ip>
python high_level/python/examples/motion/balance_sequence.py <ip>
python high_level/python/examples/motion/balance_monitor.py <ip>
```

- `line_walk` direction: `0` front, `1` back, `2` left, `3` right; default `0.5m`.
- `rotation` direction: `0` left, `1` right; default `90°`.
- `combo_sequence` runs several motions; use an open area.

### IO

```bash
python high_level/python/examples/io/led.py <ip>
python high_level/python/examples/io/video.py <ip>
```

`led.py` blinks all leg LEDs through multiple colors, four cycles.

`video.py` starts the stream and keeps it open until Enter. Watch it with:

```bash
ffplay -rtsp_transport tcp 'rtsp://<robot-ip>:8554/camera1'
# or open the printed URI in VLC
```

If it reports `port_unreachable`, check:

```bash
nc -vz <robot-ip> 8554
curl http://<robot-ip>:1984/api/streams
```

### System

```bash
python high_level/python/examples/system/estop.py <ip>
python high_level/python/examples/system/kill_robot.py <ip>
```

`estop.py` does a software passive stop, `clear_estop`, then READY. It is not
the hardware e-stop. `kill_robot.py` terminates the controller process.

## Files

```text
state/    list_motions, current_state, switch_state, telemetry, config
motion/   walk_sequence, follow_trajectory, velocity_sequence, line_walk,
          rotation, motion_sequence, combo_sequence, balance_sequence, balance_monitor
io/       led, video
system/   estop, kill_robot
```
