# Python 示例

全部使用统一的 `dobot_quad.Robot` 门面，按领域分组：

```text
examples/
├── state/     # motions / state / telemetry / config
├── motion/    # walk / trajectory / velocity / balance
├── io/        # LED / video
└── system/    # estop / kill
```

先安装一次，再运行：

```bash
pip install -e high_level/python

python high_level/python/examples/state/list_motions.py <robot-ip:port>
python high_level/python/examples/motion/walk_sequence.py <robot-ip:port>
```

需要 gRPC + 机器人/mock。

`io/video` 需要视频服务；其余需要 gRPC + 机器人/mock。
