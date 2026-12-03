# 快速入门

本指南将帮助你运行第一个 Dobot Quad SDK 示例程序。

## 一、前提条件

确保你已完成 [安装指南](installation.zh.md)。

## 二、运行高层示例

### Python

```bash
# 高层控制 (Python)
python3 high_level/python/examples/state/list_motions.py <robot-ip:port>
python3 high_level/python/examples/state/current_state.py <robot-ip:port>
python3 high_level/python/examples/motion/walk_sequence.py <robot-ip:port>
```

### C++

```bash
# 高层控制 (C++)
./build/cpp-sdk/bin/state/list_motions <robot-ip:port>
./build/cpp-sdk/bin/state/current_state <robot-ip:port>
./build/cpp-sdk/bin/motion/walk_sequence <robot-ip:port>
```

高层示例需要 gRPC + 机器人/mock。视频控制只返回 RTSP 地址，详见
[高层 API](../api/high_level.zh.md#video)。

## 三、运行底层示例

**Note: 需要 DDS 环境**

运行底层示例前确保设置了 `CYCLONEDDS_URI` 环境变量。

```bash
export CYCLONEDDS_URI=file://$(pwd)/cyclonedds.xml
cd low_level/python
python3 e4_imu_state_sub.py
```

### 【重要】关闭机器人主控程序

在使用底层电机控制 (E9) 前，**必须**先停止机器人的主控程序：

```bash
# Python
python3 high_level/python/examples/system/kill_robot.py 192.168.5.2:50051

# C++
./build/cpp-sdk/bin/system/kill_robot 192.168.5.2:50051
```

执行流程：切换到 PASSIVE 状态 → 等待 5 秒 → 终止控制器进程。

**Warning: 重要提示**

底层电机控制 (E9) 前必须执行。请确保机器人处于安全位置。

## 下一步

- [高层 API 参考](../api/high_level.md) - 学习高层 API
- [底层 API 参考](../api/low_level.md) - 学习底层 API
