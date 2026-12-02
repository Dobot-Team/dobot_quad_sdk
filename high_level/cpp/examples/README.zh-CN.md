# C++ 示例

[English](README.md) | 简体中文

所有示例都用同一套公开 API（`dobot_quad::Robot`）和同一个编译 client 库，
按领域分组，不再分 `capabilities/` 和 `grpc/`。

```text
examples/
├── state/
│   ├── list_motions.cpp      # motions + 参数
│   ├── current_state.cpp     # 当前 FSM 状态
│   ├── switch_state.cpp      # 状态切换 / 原子动作
│   ├── telemetry.cpp         # 关节、body、接触力
│   └── config.cpp            # 速度比 / 避障
├── motion/
│   ├── walk_sequence.cpp     # 走 / 转 / 站
│   ├── follow_trajectory.cpp # waypoint -> 速度段
│   ├── velocity_sequence.cpp # 原始速度序列
│   ├── line_walk.cpp         # 只走直线
│   ├── rotation.cpp          # 旋转 / 转圈
│   ├── combo_sequence.cpp    # 组合动作
│   ├── balance_sequence.cpp  # 批量平衡动作
│   └── balance_monitor.cpp   # 轮询 IMU，修倾角
├── io/
│   ├── led.cpp               # 腿灯
│   └── video.cpp             # RTSP 地址
├── system/
│   ├── estop.cpp             # 软件 estop + clear_estop
│   └── kill_robot.cpp        # kill 序列
└── common/progress.h         # 共享 ExecuteSequence 进度打印
```

## 编译运行

```bash
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=ON
cmake --build build/cpp-sdk -j

./build/cpp-sdk/list_motions <robot-ip:port>
./build/cpp-sdk/current_state <robot-ip:port>
./build/cpp-sdk/walk_sequence <robot-ip:port>
./build/cpp-sdk/balance_monitor <robot-ip:port>
```

旧 `e*` / `app_*` 名字已去掉，对应关系：

| 旧 | 新 |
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

`line_walk` 不会转弯；`rotation` 之后还会执行 `circle`。`io/video` 需要视频服务；其余需要 gRPC + 机器人/mock。
