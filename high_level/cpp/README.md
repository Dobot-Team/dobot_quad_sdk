# Dobot Quad C++ SDK

[English](README.md) | [简体中文](README.zh-CN.md)

C++17 high-level SDK for `MINI_QUAD` / `MINI_QUAD_WHEEL`.

- `dobot_quad_client`: compiled client (transport + state / motion / config / LED / video)
- `dobot_quad_capabilities`: contracts, IO protocols, motion algorithms
- `dobot_quad::Robot`: one public facade over the client
- No arbiter / safety policy in this version

## Build

Library + tests only (no gRPC, works on macOS/Linux):

```bash
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=OFF
cmake --build build/cpp-sdk -j
ctest --test-dir build/cpp-sdk --output-on-failure
```

With gRPC client + examples:

```bash
cmake -S high_level/cpp -B build/cpp-sdk -DDOBOT_QUAD_WITH_GRPC=ON
cmake --build build/cpp-sdk -j
```

Linux dependencies:

```bash
sudo apt-get install -y libgrpc++-dev protobuf-compiler-grpc libprotobuf-dev pkg-config
```

macOS dependencies:

```bash
brew install grpc protobuf
export PKG_CONFIG_PATH="$(brew --prefix grpc)/lib/pkgconfig:$(brew --prefix protobuf)/lib/pkgconfig:$PKG_CONFIG_PATH"
```

## Run

```bash
./build/cpp-sdk/list_motions <robot-ip:port>
./build/cpp-sdk/current_state <robot-ip:port>
./build/cpp-sdk/line_walk <robot-ip:port> 0 0.5
./build/cpp-sdk/balance_sequence <robot-ip:port>
./build/cpp-sdk/estop <robot-ip:port>
```

See [examples/README.md](examples/README.md) for all examples.

## Targets

| Target | Contents |
|---|---|
| `dobot_quad_client` | transport + state / motion / config / LED / video |
| `dobot_quad_capabilities` | contracts, IO protocols, motion algorithms |
| `list_motions` ... `kill_robot` | 17 gRPC examples |
| `test_contracts` ... `test_polling_state` | 5 CTest executables |

## Layout

```text
high_level/cpp/
├── client/
│   ├── include/dobot_quad/client/   # Robot + domains + error codes
│   └── src/                         # transport + domain implementations
├── include/dobot_quad/
│   ├── contracts/                   # command / trajectory / state / sensor
│   ├── io/                          # state / camera / audio / video / LED
│   ├── motion/                      # backend / follower / balance
│   ├── clock.h
│   └── robot.h                      # unified public facade
├── src/                             # action_backend / trajectory / balance
├── tests/                           # capability tests
├── examples/                        # state / motion / io / system
└── proto/                           # gRPC definitions
```

## Notes

- Only `client::Transport` talks protobuf/gRPC.
- `on_progress()` reports `ExecuteSequence` progress.
- `estop()` is a software passive stop; `clear_estop()` is required to return to READY.
- `video` returns an RTSP URI; the media stream is not carried over gRPC.
- Arbiter / safety interlock and DDS camera/audio adapters are not part of this version.
