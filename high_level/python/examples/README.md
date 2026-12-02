# Python examples

All examples use the unified `dobot_quad.Robot` facade and are grouped by domain.

```text
examples/
├── state/
│   ├── list_motions.py
│   ├── current_state.py
│   ├── switch_state.py
│   ├── telemetry.py
│   └── config.py
├── motion/
│   ├── walk_sequence.py
│   ├── follow_trajectory.py
│   ├── velocity_sequence.py
│   ├── line_walk.py
│   ├── rotation.py
│   ├── combo_sequence.py
│   ├── balance_sequence.py
│   └── balance_monitor.py
├── io/
│   ├── led.py
│   └── video.py
└── system/
    ├── estop.py
    └── kill_robot.py
```

Install the package once, then run with the robot address:

```bash
pip install -e high_level/python
```

```bash
python high_level/python/examples/state/list_motions.py <robot-ip:port>
python high_level/python/examples/motion/walk_sequence.py <robot-ip:port>
```

All examples need gRPC + a robot/mock.

`io/video` needs a working video service; the rest need gRPC + a robot/mock.
