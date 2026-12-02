# C++ 基础版最终 Review

- **日期**：2026-11-27
- **分支**：`feat/sdk_capabilities`
- **代码**：`b283211 refactor(cpp): group examples by domain`
- **范围**：client / capability / examples / tests

## 1. 构建与验证

| 项 | 结果 |
|---|---|
| host 构建（无 gRPC） | 通过 |
| CTest | 5/5 通过 |
| Ubuntu + gRPC 构建 | 17 个 example 全部通过 |
| mock gRPC 运行 | state / motion / io / system 示例通过 |
| 真实控制器运动 | 未通过：arm64 无 NPU；x86 仿真未完成 |

## 2. 结构检查

对外只有一层：

```text
dobot_quad::Robot
├── state()
├── motion()
├── config()
├── led()
└── video()
```

`client/` 是实现层，负责 transport + State/Motion/Led/Video；
`include/dobot_quad/{io,motion}` 保留接口和算法（StateSource、MotionBackend、BalanceController、WaypointFollower）。

依赖方向：

```text
examples → Robot → client::Transport → gRPC
```

没有循环依赖；examples 不再区分 cap/grpc，按 state/motion/io/system 分组。

## 3. 发现的问题

### P1：新 client 没有单元测试

`client::Motion`、`Led`、`State` 目前只靠 example + mock 验证；
`Transport` 没有 mock gRPC server 测试。建议加：

- mock `Transport` 或 gRPC server；
- 覆盖 `Motion` 参数映射、`Led` 缓存、`State` 降级；
- 覆盖 `ExecuteSequence` 失败/无 final/progress 回调。

### P1：client 与 capability 仍有内部重叠

`client::Motion` 自己实现了 locomotion/balance/choreo；
`motion::MotionBackend` / `io::Led` / `io::StateSource` 只用于测试/未来 DDS。
这不是对外重复，但内部还有两套领域概念。下一步可以把 client 的领域实现搬到
`motion`/`io`，client 只保留 transport/adapter。

### P1：真实运动未验证

arm64 控制器缺 RKNN NPU，`ExecuteSequence` 会 `Socket closed`；
x86 仿真构建未完成。基础能力目前只能算“gRPC 链路通过”。

### P2：Transport 没有超时

`Transport::execute` / `GetRobotState` 没有 deadline；网络半死时可能挂住。
建议加可配置 timeout 和 cancel。

### P2：`enable_safety_ready` 是单例

全局 `g_robot` 只能挂一个 Robot；多 Robot 进程会互相覆盖。当前示例单 Robot，可接受。

### P2：progress 回调异常未捕获

用户回调抛异常会中断 execute；建议 catch 或文档说明。

### P2：`io/video` 成功路径未测

只验证了无视频服务时的错误路径。

## 4. 结论

C++ 基础版的编译、测试、gRPC 链路和示例结构 **没有 blocking bug**；
可以继续 Python，但 Python 不应复制以下问题：

1. 不要保留 arbiter/priority/Decision 这套策略层；
2. fakes 只进 tests；
3. public Robot 只保留一套；
4. progress 用回调，不在库内打印；
5. 加 timeout 和失败路径测试。

## 5. Python 对齐计划

Python 侧有 66 个相关文件、411 个测试，不能和 C++ 一样一次性硬切。建议分三步：

### Phase 1：去掉 arbiter

- 删除 `dobot_quad/arbiter/`
- `Robot` 直接持有 `MotionBackend`
- `MotionFacade` 直接 `start()`，返回 `TaskInfo`
- 删除 priority / DecisionResult / safe_stop / tick
- 更新 `test_arbiter_core.py`、`test_robot_facade.py`、6 个 apps

### Phase 2：fakes 出生产包

- `io/fakes.py`、`motion/fakes.py` → `high_level/test/python/support/`
- 删除 `Robot.demo()`；apps 改为真实 `RobotClient`/地址参数
- 更新 io/motion/robot 测试 import

### Phase 3：Python client 门面

- 新增 `Robot` + `State` + `Motion` + `Config` + `Led` + `Video`
- 包装现有 `RobotClient`（先不重写 gRPC）
- 重写 Python `e1`–`e12` / `apps`
- 跑全量 411 测试

Phase 1 风险最低，Phase 3 改动最大。
