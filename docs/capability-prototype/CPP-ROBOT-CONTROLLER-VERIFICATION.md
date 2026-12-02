# C++ Examples 用 robot_controller 验证报告

- **日期**：2026-11-27
- **分支**：`feat/sdk_capabilities`
- **代码版本**：`f4972c6 fix(cpp): propagate backend action failures`
- **验证对象**：`robot_controller`（真实控制器，非 mock）+ 全部 17 个 C++ example
- **结论**：**控制器 gRPC 服务可用，state/config/LED 链路通过；运动链路因容器没有 RK3588 NPU 无法执行；发现并修复了“RPC 失败仍报成功”的问题**

## 1. 环境

| 项 | 值 |
|---|---|
| Host | macOS arm64 + Docker/colima |
| 控制器容器 | `robot-controller-dev:humble-arm64`（Ubuntu 22.04） |
| 控制器源码 | 当前 `robot_controller` 工作区，aarch64 构建 |
| gRPC | 1.30.2 |
| ROS | Humble |
| DDS | `dds-middleware-with-thirdparty 0.25.11`（arm64） |
| 机器人模型 | `miniQuad`，`sim` bridge |
| NPU | **无**（容器内没有 RK3588 NPU 驱动） |

控制器构建：

```bash
# 1) ROS2 nodes / custom_msg
source /opt/ros/humble/setup.bash
cd /src/modules/ros2_nodes
colcon build --symlink-install --parallel-workers 2

# 2) robot_controller (aarch64 -> USE_RL=OFF)
source /src/modules/ros2_nodes/install/setup.bash
export CPLUS_INCLUDE_PATH=/dobot_algs/middleware/include
cmake -S /src -B /src/build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="/src/modules/ros2_nodes/install;/dobot_algs/middleware"
cmake --build /src/build -j2
```

运行：

```bash
export LD_LIBRARY_PATH=/src/modules/third_party/ARM/build/install/lib:/dobot_algs/middleware/lib:$LD_LIBRARY_PATH
export CYCLONEDDS_URI=file:///tmp/cyclone.xml
cd /src/build/modules/runtime
./main miniQuad sim
```

启动后 gRPC `:50051` 正常监听。

## 2. 控制器本身验证

`GetRobotState` 返回：

```text
success=True  state=READY  robot=miniQuad
speed_ratio=50  obstacle_avoidance=enabled
jpos_leg=[0.67, 1.02, -2.56, ...]   # 12 个关节
rpy=[0.00, -0.00, 1.59]
```

对应示例：

| 示例 | 结果 |
|---|---|
| `e2_get_current_state` | `Current state: READY` |
| `e5_robot_state` | 12 关节、body pose/rpy 正常打印 |
| `e10_config_demo` | 速度比 50→10、OA 开关查询正常 |
| `e11_led_control` | SetLeds / ResetLeds accepted |

说明 **gRPC 控制面、状态面、配置、LED 都是通的**，不是 mock。

## 3. 全部 example 运行结果

| # | Example | 退出码 | 实际结果 |
|---|---|---:|---|
| 1 | `app_walk_sequence` | 0 | 每个动作 `failed`（RPC stream closed），修复后不再误报成功 |
| 2 | `app_follow_trajectory` | 0 | `state=3 (backend action failed)` |
| 3 | `app_balance_monitor` | 0 | 状态读取正常；balance 动作 `failed` |
| 4 | `app_estop` | 0 | walk `failed`；estop 后 `busy=0` |
| 5 | `e1_get_available_motions` | 0 | 返回 motion 列表 |
| 6 | `e2_get_current_state` | 0 | `READY` |
| 7 | `e3_auto_state_switch` | **1** | `switch_to_walk` 失败（Socket closed） |
| 8 | `e4_velocity_sequence` | **1** | 速度序列失败 |
| 9 | `e5_robot_state` | 0 | 遥测正常 |
| 10 | `e6_balance_motions` | 0 | 内部 RPC 失败，但示例未检查返回值 |
| 11 | `e7_line_walk` | **1** | line walk 失败 |
| 12 | `e8_rotation` | 0 | 内部 RPC 失败，但示例未检查返回值 |
| 13 | `e9_combo_sequence` | 0 | 内部多次 RPC 失败，但示例未检查返回值 |
| 14 | `e10_config_demo` | 0 | 配置链路通过 |
| 15 | `e11_led_control` | 0 | LED 链路通过 |
| 16 | `e12_video_stream` | **1** | 无视频服务，`port_unreachable` |
| 17 | `kill_robot` | 0 | kill 序列发送成功 |

> 退出码 0 不代表运动成功：`e6` / `e8` / `e9` 的旧代码没有检查 `robot::Client` 的 bool 返回值。`e3` / `e4` / `e7` 检查了，所以正确返回 1。

## 4. 根因

控制器日志：

```text
E RKNN: failed to open rknpu module, need to insmod rknpu dirver!
Error: rknn_init failed for model 'policy_walk_all_elbow', ret=-1
...
[MotionsControl] Playback started
[MotionsControl] 1/1: line_walk (state: READY)
```

arm64 构建使用 `USE_RL=OFF`，运动策略是 `.rknn`，需要 RK3588 NPU。当前容器没有 `/dev/rknpu`，所有策略初始化失败；`ExecuteSequence` 启动后流被关闭，客户端看到：

```text
RPC error: Socket closed
```

所以这不是 SDK 的 gRPC 地址/协议问题，而是**控制器缺少 NPU**。

## 5. 本次修复

### 5.1 RPC 失败不再被 `ActionBackend` 吞掉

`ActionClient` 的方法从 `void` 改为返回 `bool`：

```cpp
virtual bool walk_forward(double distance) = 0;
```

`ActionBackend::dispatch()` 返回 bool；`start()` 在 false 时生成：

```text
TaskInfo{state=kFailed, message="backend action failed"}
```

`GrpcActionClient` 直接返回 `robot::Client` 的 bool。修复后 capability apps 会打印 `failed` / `state=3`，不再把 socket closed 报成 succeeded。

### 5.2 剩余问题

`e6` / `e8` / `e9` 仍然忽略 `robot::Client` 的返回值，因此退出码是 0。它们不是本次新增的 capability 示例，暂未改动；建议后续统一改为“任一动作失败即返回 1”。

## 6. 结论与下一步

**已用真实 `robot_controller` 验证：**

- gRPC 服务、`GetRobotState`、配置、LED：通过；
- 运动 `ExecuteSequence`：控制器侧因无 RKNN NPU 失败；
- C++ 客户端错误传播：已修复，不再误报成功。

**要验证真实运动，需要以下任一环境：**

1. RK3588 实机/开发板（有 `/dev/rknpu`），用 arm64 控制器；
2. x86_64 + libtorch + MuJoCo 仿真（本机尝试过，但需要 Xvfb/显示和完整的 Torch/ROS 依赖）；
3. 真实机器人 + `hw` bridge。

建议下一步在 RK3588 或 x86 仿真上重跑同一张表，重点看 `app_walk_sequence`、`e7_line_walk`、`e8_rotation` 是否真正改变关节/body 状态，而不仅是 gRPC 返回。

## 7. 提交

```text
f4972c6 fix(cpp): propagate backend action failures
0a6bd24 docs(cpp): add example verification report
5cc128f fix(cpp): wire examples through ActionBackend and proto_lib
```
