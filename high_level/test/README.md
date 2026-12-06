# Test Suite

当前 SDK 的测试入口分两部分。

## C++

测试由 `high_level/cpp/CMakeLists.txt` 构建；不启用 gRPC 时 5 个，启用 gRPC 时再加 `test_motion_requests`，共 6 个：

```bash
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=OFF
cmake --build build/cpp-sdk -j
ctest --test-dir build/cpp-sdk --output-on-failure
```

覆盖：

```text
test_contracts
test_io
test_motion
test_grpc_adapter
test_polling_state
test_motion_requests   # 仅 gRPC 构建；请求构造与参数边界，不连网
```

测试专用 fake 在：

```text
high_level/cpp/tests/support/
```

## Python

```bash
bash high_level/python/install.sh
pip install pytest
python3 -m pytest high_level/test/python -q
```

当前测试覆盖：

- contracts / IO / motion
- caps 层与 `Robot` facade
- `RobotClient` 查询、配置、状态切换、locomotion、rotation、balance、LED、video
- mock gRPC / RTSP 工具

测试专用的内存 fake 和 demo factory 在：

```text
high_level/test/python/support/
```

## Legacy

`high_level/test/cpp/` 里的旧 gtest 不是当前 SDK 的构建入口，不要用它判断 SDK 状态。当前 C++ 测试以 `high_level/cpp` 的 CTest 为准。
