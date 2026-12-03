# Python 示例

先在仓库根目录安装一次，再运行：

```bash
bash high_level/python/install.sh
```

下文的 `<ip>` 替换成机器人地址，例如 `192.168.5.2:50051`。

## 命令

### 状态

```bash
python high_level/python/examples/state/list_motions.py <ip>
python high_level/python/examples/state/current_state.py <ip>
python high_level/python/examples/state/switch_state.py <ip> [状态|动作]
python high_level/python/examples/state/telemetry.py <ip>
python high_level/python/examples/state/config.py <ip>
```

`switch_state.py --help` 会列出可用目标，默认 `balance_stand`。

### 运动

```bash
python high_level/python/examples/motion/walk_sequence.py <ip>
python high_level/python/examples/motion/follow_trajectory.py <ip>
python high_level/python/examples/motion/velocity_sequence.py <ip>
python high_level/python/examples/motion/motion_sequence.py <ip>
python high_level/python/examples/motion/line_walk.py <ip> [方向] [距离]
python high_level/python/examples/motion/rotation.py <ip> [方向] [角度]
python high_level/python/examples/motion/combo_sequence.py <ip>
python high_level/python/examples/motion/balance_sequence.py <ip>
python high_level/python/examples/motion/balance_monitor.py <ip>
```

- `line_walk` 方向：`0` 前、`1` 后、`2` 左、`3` 右；默认 `0.5m`。
- `rotation` 方向：`0` 左、`1` 右；默认 `90°`。
- `combo_sequence` 会连续执行多个动作，确保场地开阔。

### IO

```bash
python high_level/python/examples/io/led.py <ip>
python high_level/python/examples/io/video.py <ip>
```

`led.py` 会让四条腿灯按多彩颜色循环闪烁 4 轮。

`video.py` 会启动 RTSP 流并保持到按 Enter。观看：

```bash
ffplay -rtsp_transport tcp 'rtsp://<robot-ip>:8554/camera1'
# 或用 VLC 打开打印出来的 URI
```

如果报 `port_unreachable`，检查：

```bash
nc -vz <robot-ip> 8554
curl http://<robot-ip>:1984/api/streams
```

### 系统

```bash
python high_level/python/examples/system/estop.py <ip>
python high_level/python/examples/system/kill_robot.py <ip>
```

`estop.py` 执行软件 passive、`clear_estop`，再回 READY；不是硬件急停。
`kill_robot.py` 会终止 controller 进程。

## 文件

```text
state/    motions / state / switch / telemetry / config
motion/   walk / trajectory / velocity / line / rotation / motion-sequence / combo / balance
io/       LED / video
system/   estop / kill_robot
```
