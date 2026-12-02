# C++ examples

[English](README.md) | [简体中文](README.zh-CN.md)

All examples use the same public API (`dobot_quad::Robot`) and the same compiled
client library. They are grouped by domain, not by transport.

```text
examples/
├── state/
│   ├── list_motions.cpp      # motions + parameters
│   ├── current_state.cpp     # current FSM state
│   ├── switch_state.cpp      # state switch / atomic action
│   ├── telemetry.cpp         # joints, body, contacts
│   └── config.cpp            # speed ratio / obstacle avoidance
├── motion/
│   ├── walk_sequence.cpp     # walk / turn / stand script
│   ├── follow_trajectory.cpp # waypoints -> velocity chunks
│   ├── velocity_sequence.cpp # raw velocity sequence
│   ├── line_walk.cpp         # straight line only
│   ├── rotation.cpp          # rotate / circle
│   ├── combo_sequence.cpp    # sequential combo
│   ├── balance_sequence.cpp  # batch balance motions
│   └── balance_monitor.cpp   # poll IMU, correct tilt
├── io/
│   ├── led.cpp               # leg LED
│   └── video.cpp             # RTSP address
├── system/
│   ├── estop.cpp             # software estop + clear_estop
│   └── kill_robot.cpp        # kill sequence
└── common/progress.h         # shared ExecuteSequence progress printer
```

## Build and run

```bash
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=ON
cmake --build build/cpp-sdk -j

./build/cpp-sdk/list_motions <robot-ip:port>
./build/cpp-sdk/current_state <robot-ip:port>
./build/cpp-sdk/walk_sequence <robot-ip:port>
./build/cpp-sdk/balance_monitor <robot-ip:port>
```

Old `e*` / `app_*` names are gone; the mapping is:

| Old | New |
|---|---|
| e1 | `state/list_motions` |
| e2 | `state/current_state` |
| e3 | `state/switch_state` |
| e4 | `motion/velocity_sequence` |
| e5 | `state/telemetry` |
| e6 | `motion/balance_sequence` |
| e7 | `motion/line_walk` |
| e8 | `motion/rotation` |
| e9 | `motion/combo_sequence` |
| e10 | `state/config` |
| e11 | `io/led` |
| e12 | `io/video` |
| app_walk_sequence | `motion/walk_sequence` |
| app_follow_trajectory | `motion/follow_trajectory` |
| app_balance_monitor | `motion/balance_monitor` |
| app_estop | `system/estop` |
| kill_robot | `system/kill_robot` |

`line_walk` does not turn. `rotation` also runs `circle`. `io/video` needs a working video service; the rest need gRPC + a robot/mock.
