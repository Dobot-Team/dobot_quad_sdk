# Capability Prototype Report

[English](REPORT.md) | [简体中文](REPORT.zh-CN.md)

> **Branch**: `feat/sdk_capabilities` (from `main` @ `0740016`)
> **Date**: 2026-11-26
> **Purpose**: validate the proposed IO / Motion layering on the SDK before touching `main`.
> The C++ basic-capability version has **no arbiter/safety policy**; it was removed
> pending review and will return after the basic capabilities are tested. The
> Python prototype still keeps its arbiter for reference.
> **Status**: prototype, local commits only, **not pushed**

---

## 1. Scope

This branch implements the contract-first skeleton discussed in
`dobot-sdk-arch/docs/integration/QUAD-CAPABILITY-INTEGRATION.md`:

- `contracts/` — immutable data + protocols, standard library only
- `io/` — state / camera / audio / video / LED protocols, in-memory fakes and
  thin adapters over the existing `RobotClient`
- `motion/` — action backend, waypoint follower, balance controller, lease
- `arbiter/` — gateway, scheduler, interlock, watchdog, e-stop, events
- `robot.py` — `Robot` / `io` / `motion` facade
- six application examples + 44 new unit tests

It deliberately does **not** change `main`, the gRPC protocol, or the existing
`RobotClient`; the old examples (e1–e13) keep working.

## 2. What was added

| Area | Files | Notes |
|---|---|---|
| Contracts | `contracts/{command,trajectory,state,sensor,skill,errors,version}.py` | frozen dataclasses, SI units, `seq` + `stamp_ns` |
| IO | `io/state`, `io/camera`, `io/audio`, `io/video`, `io/led`, `io/fakes.py` | protocols + in-memory implementations; video/LED adapters reuse `RobotClient` |
| Motion | `motion/{backend,behavior,action,trajectory,balance,lease,fakes}.py` | action backend wraps `RobotClient`; follower/balance are pure math |
| Arbiter | `arbiter/{gateway,scheduler,interlock,watchdog,estop,events,state}.py` | priority, preemption, safety gate, TTL, e-stop |
| Facade | `robot.py`, `dobot_quad/__init__.py` | `Robot`, `robot.io`, `robot.motion`, `estop()` |
| Apps | `examples/apps/app_*.py` | four end-to-end demos |
| C++ capabilities | `high_level/cpp/` | contracts, motion, robot; gRPC examples; 6 tests; no arbiter; fakes in `tests/support` |
| Tests | `test_*.py` (7 files) | 44 new cases |

## 3. Verification (local, macOS arm64)

Environment: Python 3.12.16, grpcio 1.78.0, pytest 9.2.0, venv at `dobot_quad_sdk/.venv`.

```bash
cd dobot_quad_sdk
.venv/bin/python -m pytest high_level/test/python -q
```

Result:

```text
404 passed, 1 skipped in 62.98s
```

- New capability tests: **37 passed**
- Existing suite: 367 passed + 1 skipped (the earlier run had one flaky
  `test_video_stream.py` timing failure; it passed on rerun and is unrelated
  to this branch)

C++ library + tests (no gRPC):

```bash
cmake -S high_level/cpp -B /tmp/dq_cpp_build -DDOBOT_QUAD_WITH_GRPC=OFF
cmake --build /tmp/dq_cpp_build -j
ctest --test-dir /tmp/dq_cpp_build --output-on-failure
```

Result: `6/6 tests passed`. The gRPC examples are not built in this mode and need a robot; they were not run locally (no `grpc++` on macOS).

## 4. Application cases (all run off-robot)

| App | Observed result |
|---|---|
| `app_camera_snapshot.py` | `1x1 jpeg 633 bytes`, file written, state `ok` |
| `app_walk_sequence.py` | walk / rotate / walk / rotate / stand all `accepted`; state returns to `ready` after `tick()` |
| `app_follow_trajectory.py` | 8 points → 7 velocity steps, `vx` ramps 0.1→0.5 with acceleration limit; `accepted` |
| `app_safety_estop.py` | forward rejected (`front obstacle`), turn accepted, e-stop → `safe_stop`, forward rejected, reset → `ready` |
| `app_balance_monitor.py` | 6° roll → `balance_roll -4.806`, second tilt inside cooldown → no command |
| `app_voice_command.py` | voice (40) accepted, demo (20) rejected, safety stop (80) preempted |

Run any of them with:

```bash
cd high_level/python
python examples/apps/app_walk_sequence.py
```

C++ examples (`high_level/cpp/examples/capabilities/`) mirror the motion flows but
drive the real `robot::Client` over gRPC: walk sequence, trajectory follow,
e-stop, and `get_state()`-driven balance. They require a robot and were not run
locally; the equivalent logic is covered by the 6 tests with test fakes.

## 5. Fidelity: what is real vs simulated

| Item | Status |
|---|---|
| contracts, arbiter, scheduler, interlock, watchdog | real logic, unit-tested |
| waypoint follower, balance controller | real math, unit-tested |
| action backend | real `RobotClient` mapping; tested with a recording fake client |
| IO state / camera / audio | **fake only**; DDS adapters not implemented |
| video / LED | adapter over `RobotClient`, fake tested |
| real robot / DDS / RTSP | **not tested** |
| C++ capabilities | contracts + motion + robot; gRPC action/state adapters; tests use test-only fakes; no arbiter |
| C++ examples | gRPC to `robot::Client`; not run locally (no gRPC) |
| DDS camera / audio / LED adapters | not implemented |
| Orin skill / cross-process | not started |

## 6. Known limitations

1. `ActionBackend.cancel()` relies on `RobotClient.passive()`; the blocking
   `ExecuteSequence` stream cannot be interrupted mid-motion otherwise.
2. `BalanceController` is a simplified P/PID; the integrated demo's full
   filter/cooldown loop is not wired.
3. Interlock only models forward/backward danger; lateral motion is not gated.
4. No DDS / RTSP adapters and no 500 Hz state path yet.
5. One arbiter per process; no cross-process `ArbiterClient`.
6. C++ arbiter/safety policy is intentionally absent in this version; DDS camera / audio / LED adapters are not implemented; gRPC examples need a robot and were not compiled locally (no `grpc++`).

## 7. Next steps

1. Implement `io/state/dds.py`, `io/camera/dds.py`, `io/audio/dds.py` on Ubuntu
   and measure actual rates/jitter.
2. Real-robot smoke: state → stand → walk 0.2 m → e-stop; verify `passive` on
   cancel.
3. Re-add the C++ arbiter only after the basic capabilities have been tested.
4. Add `StreamVelocity` only if the controller team accepts it; otherwise keep
   the `velocity_sequence` compatibility mode.
5. Add an Orin `ArbiterClient` for trajectory submission.

## 8. Reproduce

```bash
cd dobot_quad_sdk
python3.12 -m venv .venv
.venv/bin/pip install -e high_level/python pytest
.venv/bin/python -m pytest high_level/test/python -q
cd high_level/python && python examples/apps/app_walk_sequence.py
```

## 9. Commits on this branch

```text
feat(contracts): add capability contracts
feat(io): add IO protocols, fakes and adapters
feat(motion): add action backend, trajectory and balance
feat(arbiter): add gateway, scheduler, interlock and watchdog
feat(robot): wire IO and motion through the arbiter
test(capabilities): cover contracts, IO, motion and arbiter
docs(capabilities): add prototype report
feat(cpp): add contract headers and standalone test
docs(capabilities): add Chinese README
docs(capabilities): add structure and dependency map
feat(cpp): extend contracts for decisions and sensors
feat(cpp): implement C++ IO, motion, arbiter and robot
docs(cpp): document C++ SDK and update reports
refactor(cpp): merge contracts and sdk into capabilities
refactor(cpp): flatten capability files into cpp root
refactor(cpp): move fakes to tests and use gRPC adapters
refactor(cpp): remove arbiter from basic capability SDK
```
