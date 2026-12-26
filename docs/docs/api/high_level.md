# High-Level API Reference

High-level robot client library public interface reference and example programs.

| Language | File                                           | Class           |
| -------- | ---------------------------------------------- | --------------- |
| Python   | `high_level/python/dobot_quad/robot_client.py` | `RobotClient`   |
| C++      | `high_level/cpp/robot_client.h`                | `robot::Client` |

!!! info "Transport Protocol"
`grpc_service.proto` (`grpc_comm` package), all calls via gRPC.

## 1. Quick Start

=== "Python"

    ```python
    from dobot_quad import RobotClient

    robot = RobotClient("192.168.5.2:50051")

    robot.balance_stand()            # Switch to balance stand
    robot.walk_forward(2.0)          # Walk forward 2 meters
    robot.move_left(1.0)             # Move left 1 meter
    robot.rotate("left", 90)         # Rotate left 90°
    robot.change_mode()              # Switch leg configuration
    robot.dance()                    # Dance
    robot.stand_down()               # Stand down
    ```

=== "C++"

    ```cpp
    #include "robot_client.h"

    robot::Client client("192.168.5.2:50051");

    client.balance_stand();           // Switch to balance stand
    client.walk_forward(2.0);         // Walk forward 2 meters
    client.move_left(1.0);            // Move left 1 meter
    client.rotate("left", 90);        // Rotate left 90°
    client.change_mode();             // Switch leg configuration
    client.dance();                   // Dance
    client.stand_down();              // Stand down
    ```

### Wheeled Robot Quick Start

!!! info "Automatic Robot Type Detection"
The SDK uses `get_robot_type()` to automatically detect the connected robot type (legged `miniQuad` or wheeled `miniQuadW`).
Interfaces like `line_walk`, `rotate`, and `velocity_sequence` work on both robot types — the server automatically selects the appropriate motion controller.

=== "Python"

    ```python
    from dobot_quad import RobotClient

    robot = RobotClient("192.168.5.2:50051")

    print(robot.get_robot_type())     # "miniQuadW"
    print(robot.is_quad_wheel())      # True

    robot.wheel_loco()                # Switch to wheel locomotion
    robot.walk_forward(2.0)           # Walk forward 2 meters
    robot.move_left(1.0)              # Move left 1 meter
    robot.rotate("left", 90)          # Rotate left 90°
    robot.drift()                     # Switch to drift mode
    robot.change_mode()               # Switch leg configuration
    robot.handstand()                 # Handstand
    robot.stand_down()                # Stand down
    ```

=== "C++"

    ```cpp
    #include "robot_client.h"

    robot::Client client("192.168.5.2:50051");

    std::cout << client.get_robot_type();  // "miniQuadW"
    std::cout << client.is_quad_wheel();   // true

    client.wheel_loco();                // Switch to wheel locomotion
    client.walk_forward(2.0);           // Walk forward 2 meters
    client.move_left(1.0);              // Move left 1 meter
    client.rotate("left", 90);          // Rotate left 90°
    client.drift();                     // Switch to drift mode
    client.change_mode();               // Switch leg configuration
    client.handstand();                 // Handstand
    client.stand_down();                // Stand down
    ```

## 2. Interface Reference

## 2.1 Constructor / Connection

=== "Python"

    ```python
    RobotClient(addr="192.168.5.2:50051")
    ```

=== "C++"

    ```cpp
    Client(addr="192.168.5.2:50051")
    ```

| Parameter | Type   | Default               | Description          |
| --------- | ------ | --------------------- | -------------------- |
| `addr`    | string | `"192.168.5.2:50051"` | gRPC service address |

**Constructor Behavior:**

1. Opens gRPC channel to `addr`.
2. Queries current speed ratio via `get_state()` and stores locally.
3. Enables obstacle avoidance (`set_obstacle_avoidance(true)`) and stores result locally.

=== "Python"

    ```python
    # Context manager (recommended)
    with RobotClient("192.168.5.2:50051") as robot:
        robot.balance_stand()
    # Channel auto-closes on exit
    ```

=== "C++"

    ```cpp
    robot::Client client("192.168.5.2:50051");
    client.balance_stand();
    // Auto-cleanup on destruction
    ```

## 2.2 Query Interfaces

### 2.2.1 get_state()

Returns complete robot telemetry state snapshot.

| Return Field                 | Type       | Description                          |
| ---------------------------- | ---------- | ------------------------------------ |
| `success`                    | bool       | RPC success                          |
| `current_state`              | string     | Current FSM state name               |
| `current_speed_ratio`        | int32      | Current speed ratio [10–100]         |
| `obstacle_avoidance_enabled` | bool       | Obstacle avoidance active            |
| `robot_state`                | RobotState | Joint, body, contact force telemetry |

`RobotState` Message Body:

| Field                     | Type     | Description                               |
| ------------------------- | -------- | ----------------------------------------- |
| `jpos_leg / jpos_leg_des` | float[]  | Leg joint position / desired (rad)        |
| `jvel_leg / jvel_leg_des` | float[]  | Leg joint velocity / desired (rad/s)      |
| `jtau_leg / jtau_leg_des` | float[]  | Leg joint torque / desired (Nm)           |
| `pos_body`                | float[3] | Body position [x, y, z] (m)               |
| `vel_body`                | float[3] | Body linear velocity (m/s)                |
| `acc_body`                | float[3] | Body linear acceleration (m/s²)           |
| `omega_body`              | float[3] | Body angular velocity (rad/s)             |
| `ori_body`                | float[3] | Body orientation [roll, pitch, yaw] (rad) |
| `grf_left / grf_right`    | float[3] | Left/right foot ground reaction force (N) |
| `grf_vertical_filtered`   | float[2] | Filtered vertical contact force (N)       |

### 2.2.2 get_motions()

Returns list of server-registered motion library.

### 2.2.3 get_current_state_name() → string

Gets current FSM state name. Returns empty string on failure.

### 2.2.4 get_speed_ratio() → int

Returns locally tracked speed ratio. Updated from RPC response on each `set_speed_ratio()` call.

### 2.2.5 get_obstacle_avoidance() → bool

Returns locally tracked obstacle avoidance state. Updated from RPC response on each `set_obstacle_avoidance()` call.

### 2.2.6 get_robot_type() → string

Returns robot type identifier string. Legged returns `"miniQuad"`, wheeled returns `"miniQuadW"`. Cached after first call.

### 2.2.7 is_quad() → bool

Returns whether the robot is legged (`robot_type == "miniQuad"`).

### 2.2.8 is_quad_wheel() → bool

Returns whether the robot is wheeled (`robot_type == "miniQuadW"`).

## 2.3 Configuration Interfaces

### 2.3.1 set_speed_ratio(ratio)

Sets speed ratio, auto-clamped to **[10, 100]**.

=== "Python"

    ```python
    set_speed_ratio(ratio: int)
    ```

=== "C++"

    ```cpp
    set_speed_ratio(int ratio)
    ```

### 2.3.2 set_obstacle_avoidance(enable)

Enables/disables obstacle avoidance. Accepts `bool` or `"on"/"off"` string.

When client toggles obstacle avoidance via RPC, server triggers voice prompt: `avoid_obstacle_on.wav` / `avoid_obstacle_off.wav`.

## 2.4 Motion Execution Interface

### 2.4.1 execute(\*motions, loop=False)

Executes motion sequence with real-time streaming progress output. Each parameter can be:

- `str` — Motion ID
- `(str, dict)` — Motion ID + parameter dict

Press **Ctrl+C** to cancel anytime.

## 2.5 State Switching Interface

### 2.5.1 set_target_state(state_name)

Switches state by name (case-insensitive). Invalid names throw `ValueError`.

**Valid States / Function List:**

| #   | Function                  | Description                    | Note                   |
| --- | ------------------------- | ------------------------------ | ---------------------- |
| 1   | `passive()`               | Passive mode (motor power off) |                        |
| 2   | `emergency()`             | Emergency stop                 | Alias for `passive()`  |
| 3   | `ready()`                 | Slow stand down (safe stop)    | :material-new-box: New |
| 4   | `stand_down()`            | Stand down                     |                        |
| 5   | `balance_stand()`         | Balance stand                  |                        |
| 6   | `walk()`                  | Switch to walk mode            |                        |
| 7   | `rl()`                    | Switch to RL mode              |                        |
| 8   | `flying_trot()`           | Switch to running mode         |                        |
| 9   | `gongxi()`                | Switch to gongxi (congratulations gesture) state | Formerly `choreo()`    |
| 10  | `change_mode()`           | Walk ⇄ Run smooth switch       | :material-new-box: New |
| 11  | `dance()`                 | Dance (alias: dance0)          |                        |
| 12  | `jump()`                  | Jump                           |                        |
| 13  | `wave_hand(duration=5.0)` | Wave hand (alias: wave)        |                        |
| 14  | `backflip()`              | Backflip                       |                        |
| 15  | `recovery()`              | Recovery/self-rescue           |                        |

**Wheeled Robot (miniQuadW) Valid States / Function List:**

| #   | Function        | Description                    | Note                            |
| --- | --------------- | ------------------------------ | ------------------------------- |
| 1   | `passive()`     | Passive mode (motor power off) | Shared                          |
| 2   | `emergency()`   | Emergency stop                 | Alias for `passive()`           |
| 3   | `ready()`       | Slow stand down (safe stop)    | Shared                          |
| 4   | `stand_down()`  | Stand down                     | Shared                          |
| 5   | `wheel_loco()`  | Wheel locomotion               | :material-new-box: Wheeled only |
| 6   | `drift()`       | Drift mode                     | :material-new-box: Wheeled only |
| 7   | `handstand()`   | Handstand                      | :material-new-box: Wheeled only |
| 8   | `change_mode()` | Switch leg configuration       | Shared                          |

!!! warning "Note"
All state switching methods have removed `set_` prefix. Use `robot.balance_stand()` instead of `robot.set_balance_stand()`.

!!! note "Renamed: `choreo()` → `gongxi()`"
    The `choreo` state was renamed to `gongxi` in v1.3.0. Old code keeps working:

    - Python `robot.choreo()` and C++ `client.choreo()` / `client.set_choreo()`
      forward to `gongxi()` and emit a deprecation warning.
    - `robot.set_target_state("choreo")` is accepted and mapped to `gongxi`.

    Please migrate to `gongxi()`; the deprecated names will be removed in a future release.

### 2.5.2 change_mode()

Switches leg configuration (parallel ↔ X-shape). No parameters, toggles between two configurations.

=== "Python"

    ```python
    robot.change_mode()    # Switch leg configuration
    robot.change_mode()    # Call again to switch back
    ```

=== "C++"

    ```cpp
    client.change_mode();    // Switch leg configuration
    client.change_mode();    // Call again to switch back
    ```

## 2.6 Velocity Sequence Interface

### 2.6.1 velocity_sequence(vel_seq, gait, speed_ratio, stand_down_after)

Executes velocity sequence. When `speed_ratio` is explicitly provided, temporarily sets and restores after execution; when omitted, uses current base speed ratio.

| Parameter          | Type          | Default   | Description                                                          |
| ------------------ | ------------- | --------- | -------------------------------------------------------------------- |
| `vel_seq`          | string / list | —         | `"vx,vy,vyaw,dur;..."` or tuple list                                 |
| `gait`             | string        | `"walk"`  | Legged: `"walk"` / `"flying_trot"` / `"rl"`; Wheeled: `"wheel_loco"` |
| `speed_ratio`      | int           | `None/-1` | Optional [10, 100], uses current base value when omitted             |
| `stand_down_after` | bool          | `true`    | Whether to stand down after sequence                                 |

=== "Python"

    ```python
    steps = [
        (0.8, 0, 0, 2),   # forward 2s
        (0, 0, 0, 1),     # stop 1s
        (-0.8, 0, 0, 2),  # backward 2s
    ]
    robot.velocity_sequence(steps, gait="walk", speed_ratio=60)
    ```

=== "C++"

    ```cpp
    std::vector<robot::VelocityStep> steps = {
        {0.8f, 0, 0, 2},   // forward 2s
        {0, 0, 0, 1},      // stop 1s
        {-0.8f, 0, 0, 2},  // backward 2s
    };
    client.velocity_sequence(steps, "walk", 60);
    ```

## 2.7 Line Walk Interface

### 2.7.1 line_walk(direction, distance, speed_ratio)

When `speed_ratio` is explicitly provided, temporarily sets and restores after execution; when omitted, uses current base speed ratio.

!!! info "Wheeled Robot Support"
The wheeled robot supports line walk in both **WHEEL_LOCO** (`knee_mode=0`) and **DRIFT** (`knee_mode=1`) states. The server automatically selects the target state based on the current `knee_mode`.
Note: DRIFT mode does **not** support lateral movement (`move_left` / `move_right`), only forward and backward.

| Parameter     | Type         | Range             | Description                                    |
| ------------- | ------------ | ----------------- | ---------------------------------------------- |
| `direction`   | int / string | 0-3               | 0="forward", 1="backward", 2="left", 3="right" |
| `distance`    | float        | **[0, 3] m**      | Walking distance (meters)                      |
| `speed_ratio` | int / None   | None or [10, 100] | Optional speed ratio override                  |

### 2.7.2 Direction Shortcut Functions

| Function                  | Equivalent Call          | Description   |
| ------------------------- | ------------------------ | ------------- |
| `walk_forward(distance)`  | `line_walk(0, distance)` | Walk forward  |
| `walk_backward(distance)` | `line_walk(1, distance)` | Walk backward |
| `move_left(distance)`     | `line_walk(2, distance)` | Move left     |
| `move_right(distance)`    | `line_walk(3, distance)` | Move right    |

!!! warning "Breaking Change"
`walk_left` → `move_left`, `walk_right` → `move_right`. Distance limit changed from 10m to **3m**.

## 2.8 Rotation Control Interface

!!! info "Wheeled Robot Support"
Rotation interfaces are only available in the **WHEEL_LOCO** state on the wheeled robot (DRIFT mode does not support in-place rotation).
`rotate_walk` combines rotation + line walk, and is subject to the same limitation.

### 2.8.1 rotate(direction, angle)

| Parameter   | Type         | Range                 | Description        |
| ----------- | ------------ | --------------------- | ------------------ |
| `direction` | string / int | "left"/"right" or 0/1 | Rotation direction |
| `angle`     | float        | [0, 3600]°             | Rotation angle     |

Shortcut functions: `rotate_left(angle)`, `rotate_right(angle)`

### 2.8.2 circle(direction, turns)

Rotates specified number of turns.

| Parameter   | Range          | Description        |
| ----------- | -------------- | ------------------ |
| `direction` | "left"/"right" | Rotation direction |
| `turns`     | **[1, 10]**    | Number of turns    |

### 2.8.3 rotate_walk(angle, distance)

Walks toward specified direction angle.

| Parameter  | Range            | Description                                            |
| ---------- | ---------------- | ------------------------------------------------------ |
| `angle`    | **[-180, 180]°** | Target direction angle (positive=right, negative=left) |
| `distance` | **[0, 3] m**     | Walking distance                                       |

### 2.8.4 rotate_rad / rotate_deg / rotate_to — higher-precision in-place rotation

| Method | Input | Notes |
| --- | --- | --- |
| `rotate_rad(angle_rad, ...)` | radians | positive = right/CW, negative = left; angles beyond 2π run in steps of ≤170° |
| `rotate_deg(angle_deg, ...)` | degrees | convenience wrapper over `rotate_rad` |
| `rotate_to(target_rad, ...)` | radians | absolute heading, shortest path |
| `get_yaw_rad(samples=5)` | — | current yaw (median of N samples), `None` if telemetry is unavailable |

| Parameter | Default | Description |
| --- | --- | --- |
| `tol` | `0.1` rad | required accuracy; `ok` is True only when `|error_rad| <= tol` |
| `speed_ratio` | `None` | speed ratio [10, 100] for this rotation; `None` keeps the current one |
| `settle` | `0.35` s | settle time after each motion before measuring; raise it when a payload is mounted |
| `max_attempts` | auto | maximum number of commands; auto = one per 170° plus two corrections (never below 4). Large / multi-turn angles need more |
| `timeout` | auto | overall timeout; auto = at least 30 s, scaled with the angle |
| `show_progress` | `False` | print every command and measurement |

Returns `RotateResult`: `ok`, `target_rad`, `achieved_rad`, `error_rad`,
`error_deg`, `delta_rad` (how far it really turned), `attempts`, `elapsed_s`,
`message`.

=== "Python"

    ```python
    from dobot_quad import RobotClient

    robot = RobotClient("192.168.5.2:50051")
    robot.balance_stand()

    r = robot.rotate_deg(90, tol=0.1, speed_ratio=15)   # +90° = turn right
    print(r)   # OK: target=90.00°, achieved=89.62°, error=-0.38° (-0.0066 rad), ...
    if not r.ok:
        print("missed tolerance:", r.message)

    robot.rotate_rad(-1.5708)          # -90° = turn left
    robot.rotate_to(0.0)               # face the heading 0 rad (shortest path)
    ```

=== "C++"

    ```cpp
    robot::Client client("192.168.5.2:50051");
    robot::enable_safety_ready(client);
    client.balance_stand();

    robot::RotateResult r = client.rotate_deg(90.0f, 0.1f, 15);   // +90 = right
    if (!r.ok)
        std::cout << "missed tolerance: " << r.message << std::endl;

    client.rotate_rad(-1.5708f);       // -90 = left
    client.rotate_to(0.0f);            // face heading 0 rad (shortest path)
    ```

Examples: `high_level/python/examples/e8b_rotate_feedback.py` and
`high_level/cpp/e13_rotate_closed_loop.cpp` show the API usage.

#### Error messages

| `message` contains | Cause | Fix |
| --- | --- | --- |
| `no yaw feedback` | `GetRobotState` failed or `ori_body` is empty | check the connection and the robot state |
| `did not rotate` | yaw did not change at all | robot in a non-walking state, e-stop active, or blocked |
| `rotation command rejected` | the server rejected the motion | switch to an allowed state (`balance_stand`/`walk`; wheeled: `wheel_loco`, not `drift`) |
| `no progress` | slipping or kinematic limit reached | lower `speed_ratio`, check floor and payload |
| `not converged after` | not converged within `max_attempts` | raise `max_attempts`, lower speed, check slip |
| `timeout after` | robot slow or unresponsive | check state/network, raise `timeout` |
| `yaw jumped` | measured yaw changed far more than commanded (odometry reset / slip); the loop re-reads once and then aborts | retry; check the floor and the robot state |
| `rotation exceeded the request` | accumulated turn passed the target by more than 90°; safety guard aborted | retry; check for external pushing |

## 2.9 Balance Actions Interface

!!! warning "Legged Robot Only"
Balance action interfaces (balance_pitch / balance_yaw / balance_roll / balance_height / balance_neutral / balance_sequence) and composite pose interfaces (dynamic_pose / static_pose) are only available on the legged robot (miniQuad) in BALANCE_STAND state. The wheeled robot does not support these interfaces.

!!! info "Modes"
`"dynamic"` — Sine sweep to target value → hold;
`"static"` — Ramp to target, hold, ramp back.

### 2.9.1 Single-Axis Control

| Function                                | value Range  | Description                              |
| --------------------------------------- | ------------ | ---------------------------------------- |
| `balance_pitch(value, duration, mode)`  | [-11.5, 11.5]°   | Pitch. >0 forward lean, <0 backward lean |
| `balance_yaw(value, duration, mode)`    | [-11.5, 11.5]°   | Yaw. >0 look right, <0 look left         |
| `balance_roll(value, duration, mode)`   | [-17.0, 17.0]°   | Roll. >0 left lean, <0 right lean        |
| `balance_height(value, duration, mode)` | [-0.08, 0] m     | Height. <0 squat                         |
| `balance_neutral(duration)`             | —            | Return to neutral                        |

| Parameter  | Type   | Range                | Description                                                                              |
| ---------- | ------ | -------------------- | ---------------------------------------------------------------------------------------- |
| `value`    | float  | See table above      | Target offset (from initial pose to target pose), unit: degrees (rpy) or meters (height) |
| `duration` | float  | [0.5, 5] s           | Duration (seconds), default 2.0                                                          |
| `mode`     | string | "dynamic" / "static" | Motion mode, default "dynamic"                                                           |

### 2.9.2 Batch Execution

`balance_sequence(motions)` — Batch executes multiple balance actions in single RPC. Motions format: `(motion_id, value, duration, mode)`

=== "Python"

    ```python
    robot.balance_sequence([
        ("balance_pitch",  11.5, 2.0, "dynamic"),   # Forward lean 11.5°
        ("balance_pitch", -11.5, 2.0, "dynamic"),   # Backward lean 11.5°
        ("balance_neutral", 0.0, 0.5, "dynamic"),   # Return to neutral
    ])
    ```

=== "C++"

    ```cpp
    client.balance_sequence({
        {"balance_pitch",   11.5f, 2.0f, "dynamic"},
        {"balance_pitch",  -11.5f, 2.0f, "dynamic"},
        {"balance_neutral",  0.0f, 0.5f, "dynamic"},
    });
    ```

## 2.10 Composite Pose Interface

Includes dynamic_pose / static_pose. Simultaneously controls roll, pitch, yaw, height — all axes synchronized in single server motion.

| Parameter   | Range        | Description                                 |
| ----------- | ------------ | ------------------------------------------- |
| `duration`  | [1, 5] s     | Duration (seconds)                          |
| `roll_deg`  | [-17.0, 17.0]°   | Roll angle, 0 = no change                   |
| `pitch_deg` | [-11.5, 11.5]°   | Pitch angle, 0 = no change                  |
| `yaw_deg`   | [-11.5, 11.5]°   | Yaw angle, >0 right, <0 left, 0 = no change |
| `height_m`  | [-0.08, 0] m     | Height increment, 0 = no change             |

!!! tip "Difference"
`dynamic_pose` — Sine sweep to target;
`static_pose` — Ramp to target, hold, ramp back.

=== "Python"

    ```python
    # Sine sweep: simultaneous multi-axis control
    robot.dynamic_pose(3.0, roll_deg=10, pitch_deg=10, yaw_deg=15, height_m=-0.05)

    # Hold pose: ramp to target for 5 seconds
    robot.static_pose(5.0, pitch_deg=15, height_m=-0.03)

    # Return to neutral
    robot.balance_neutral()
    ```

=== "C++"

    ```cpp
    // Sine sweep: simultaneous multi-axis control
    client.dynamic_pose(3.0f, 10.0f, 10.0f, 15.0f, -0.05f);

    // Hold pose: ramp to target for 5 seconds
    client.static_pose(5.0f, 15.0f, 0.0f, 0.0f, -0.03f);

    // Return to neutral
    client.balance_neutral();
    ```

## 2.11 Special Motions Interface

| Function                  | Description                         |
| ------------------------- | ----------------------------------- |
| `dance()`                 | Dance (internally calls `dance0`)   |
| `jump()`                  | Jump                                |
| `wave_hand(duration=5.0)` | Wave hand (internally calls `wave`) |
| `backflip()`              | Backflip                            |

## 2.12 Safety Handler Interface

### enable_safety_ready()

Registers **Ctrl+C** handler. When **Ctrl+C** is pressed, cancels current motion and switches to `ready` state before process exit.

=== "Python"

    ```python
    robot.enable_safety_ready()
    ```

=== "C++"

    ```cpp
    robot::enable_safety_ready(client)
    ```

!!! warning "Note"
    Handler only triggers on Ctrl+C (SIGINT). Normal program exit **will not** call `ready()`.

## 2.13 LED Control Interface

Control the robot's four leg RGB lights from the high-level API. Setting any leg light overrides the robot's built-in lighting logic; calling `reset_legs()` restores default lighting behavior.

### Leg Identifiers

| Identifier | Description |
|-----------|-------------|
| `Leg.FL` | Front-left leg |
| `Leg.FR` | Front-right leg |
| `Leg.RL` | Rear-left leg |
| `Leg.RR` | Rear-right leg |

### Color Constants

```python
Color.OFF, Color.RED, Color.ORANGE, Color.YELLOW, Color.GREEN,
Color.CYAN, Color.BLUE, Color.PURPLE, Color.WHITE
```

=== "Python"

    ```python
    from dobot_quad import Leg, Color

    # Set all legs to red
    robot.set_all_legs_color(Color.RED)

    # Set front legs to blue, rear legs to green
    robot.set_legs_rgb([Leg.FL, Leg.FR], Color.BLUE)
    robot.set_legs_rgb([Leg.RL, Leg.RR], Color.GREEN)

    # Set single leg with raw RGB
    robot.set_leg_rgb(Leg.FL, 255, 0, 128)

    # Brightness control
    robot.set_leg_brightness(Leg.RR, 128)  # 50%

    # Restore default lighting
    robot.reset_legs()
    ```

=== "C++"

    ```cpp
    #include "robot_client.h"
    using namespace robot;

    // Set all legs to red
    client.set_all_legs_color(Color::RED);

    // Set front legs to blue, rear legs to green
    client.set_legs_rgb({Leg::FL, Leg::FR}, Color::BLUE);
    client.set_legs_rgb({Leg::RL, Leg::RR}, Color::GREEN);

    // Set single leg with raw RGB
    client.set_leg_rgb(Leg::FL, 255, 0, 128);

    // Brightness control
    client.set_leg_brightness(Leg::RR, 128);  // 50%

    // Restore default lighting
    client.reset_legs();
    ```

## 2.14 Atomic Choreography Actions (MINI_QUAD only)

Eight single-motion choreography actions that automatically handle state transitions. Each action returns the robot to `WALK` mode when finished.

| Method | Description | Duration |
|--------|-------------|----------|
| `twirl_jump()` | Twirl jump | ~0.7s |
| `diag_step()` | Diagonal step | ~5.9s |
| `hop_step()` | Front-leg hop step | ~3s |
| `groove()` | Rhythmic sway | ~8s |
| `bounce()` | Nod and bounce | ~6s |
| `body_wave()` | Body wave motion | ~8s |
| `hip_circle()` | Hip circle | ~8s |
| `head_circle()` | Head circle | ~8s |

=== "Python"

    ```python
    robot.twirl_jump()
    robot.groove()
    robot.hip_circle()

    # Generic interface
    robot.atomic_action("body_wave")
    ```

=== "C++"

    ```cpp
    client.twirl_jump();
    client.groove();
    client.hip_circle();

    // Generic interface
    client.atomic_action("body_wave");
    ```

!!! info "Wheel-Legged (MINI_QUAD_WHEEL)"
    These actions are only available on the legged quadruped (`is_quad() == True`).

### enable_safety_ready()

Registers **Ctrl+C** handler. When **Ctrl+C** is pressed, cancels current motion and switches to `ready` state before process exit.

=== "Python"

    ```python
    robot.enable_safety_ready()
    ```

=== "C++"

    ```cpp
    robot::enable_safety_ready(client)
    ```

!!! warning "Note"
Handler only triggers on Ctrl+C (SIGINT). Normal program exit **will not** call `ready()`.

## 2.15 Camera Video Streaming

To watch the robot's cameras live, start the stream with `open()` - it returns an
**RTSP address you can play directly**. How you show or decode the picture is up to
you: OpenCV, ffmpeg, VLC and GStreamer all open that address as-is. The SDK never
decodes and never hands out frames.

Cameras: `CameraId.FRONT_RGB` (front) and `CameraId.REAR_RGB` (rear).

=== "Python"

    ```python
    from dobot_quad import CameraId, RobotClient

    robot = RobotClient("192.168.5.2:50051")
    uri = robot.video.open(CameraId.FRONT_RGB)   # starts the stream, returns once data flows
    print(uri)                                   # rtsp://192.168.5.2:8554/camera1

    # Hand the address to any player / decoder, for example
    #   cv2.VideoCapture(uri, cv2.CAP_FFMPEG)
    #   ffplay -rtsp_transport tcp -fflags nobuffer -flags low_delay <uri>

    robot.video.close(CameraId.FRONT_RGB)        # release this camera when done
    ```

=== "C++"

    ```cpp
    #include "robot_client.h"
    #include "video/video_client.h"     // the video API lives in this header

    robot::Client client("192.168.5.2:50051");
    std::string uri = client.video().open(robot::video::CameraId::FrontRgb);
    std::cout << uri << std::endl;              // rtsp://192.168.5.2:8554/camera1

    client.video().close(robot::video::CameraId::FrontRgb);
    ```

    Using the video API means one extra header (`video/video_client.h`) and one extra
    link entry (`Threads::Threads`); the module is header-only, so there is no other
    library and no gRPC involved. Python needs nothing extra - the API is on the
    existing client as `robot.video`.

!!! tip "OpenCV: set the low-latency options"
    OpenCV only takes decoder options through an environment variable, and it has to be set
    **before** the `VideoCapture` is created - otherwise the picture lags noticeably:

    ```python
    import os

    os.environ["OPENCV_FFMPEG_CAPTURE_OPTIONS"] = (
        "rtsp_transport;tcp|fflags;nobuffer|flags;low_delay|max_delay;0"
        "|reorder_queue_size;0|probesize;32|analyzeduration;0")
    ```

    In C++ the same variable (`setenv(...)`); with a player, the equivalent is
    `ffplay -rtsp_transport tcp -fflags nobuffer -flags low_delay <uri>`.

Ready-to-run examples (two camera windows, and frame grabbing without a display) are
in [Typical Scenarios](../scenarios.md#1-watch-both-cameras-on-your-pc).

### 2.15.1 The complete API

`robot.video` has 8 methods; day to day you only need the first two. The methods that
take a camera use one `camera` argument (`CameraId.FRONT_RGB` / `CameraId.REAR_RGB`):

| Method | Purpose |
| ------ | ------- |
| `open()` | **Starts the stream and returns the RTSP address.** It returns once the camera is really sending data (usually instantly, at most ~8 s). Calling it again for the same camera is cheap (**it only raises a reference count**) and returns the same address. |
| `close()` | Releases this camera and **pairs one-to-one with `open()`**: the stream stops only when the count reaches zero and nobody else is watching. Always call it before you exit. |
| `close_all()` | Releases all local state (**it does not stop the robot's stream**). Recommended on the way out of your program. |
| `list_cameras()` | Lists the available cameras (`CameraId` values). |
| `is_streaming()` | Whether this camera is streaming right now. |
| <code style="white-space:nowrap">get_stream_info()</code> | Reads address, who started the stream, bitrate and the last error message. Still readable after `close()`. |
| <code style="white-space:nowrap">on_state_change()</code> | Registers a callback for stream events (lost, stopped elsewhere, recovered). Callbacks run on the SDK's own thread - do not call `open()` from one. |
| `stop_stream()` | Stops immediately, even while somebody else is watching. Use `close()` when in doubt. |

There are only two data objects: `CameraStreamInfo` (returned by `get_stream_info()`)
and `StreamEvent` (the callback argument). Errors raise `VideoError` and its subclasses.

### 2.15.2 Behaviours worth knowing

- **`open()` and `close()` pair one-to-one (reference count).** Opening the same camera twice
  means calling `close()` twice; a single `close()` leaves the stream running and emits no event -
  that is the counting, not a failure.
- **The first frame takes 1-2 seconds.** The address `open()` returns is ready to play, but your
  own decoder still has to do the RTSP handshake and buffering: expect 1-2 s before the first
  frame appears, then a steady ~30 fps and ~2.8 Mbps.
- **The stream may already be running.** If the camera is already pushing (for example
  the phone app is watching), `open()` adopts that stream instead of starting a new one -
  but only after `bytes_recv` has been seen to **grow** between two samples (typically
  ~0.3 s), so a stream that merely has a producer is not taken for granted.
- **A stuck stream is never adopted.** Right after `stop_stream()` the streaming service may
  still list a producer that is closing down (`bytes_recv` is a historical value and no longer
  grows). `open()` does not borrow it: it issues its own `start` (typically ~0.5 s) rather than
  handing your player an address that answers 404.
- **`close()` never cuts somebody else's picture.** It stops the stream only when no
  other watcher (phone app, player) is left; use `stop_stream()` to force it.
- **Dropped streams heal themselves.** Network hiccups or an external stop are resumed
  or restarted automatically, and reported through `on_state_change()`;
  `get_stream_info().message` says what happened.
- **Network.** The picture goes over RTSP on port 8554 and the on/off service on port
  22000, so the host running your program must be able to reach the robot (a quick
  `ping <ip>` settles it).
- **The exception type tells you what went wrong.** An unreachable robot
  (`port_unreachable`) raises `VideoConnectionError`, "no data arrived in time"
  (`no_data`) raises `VideoTimeoutError`, a bad camera id raises
  `UnsupportedCameraError`; everything else (stalled, stopped elsewhere, cancelled) stays
  the base `VideoError`. Catching `VideoError` still works - the subclasses are there so
  you can branch on them.

## 3. Example Programs

All examples provide both Python and C++ versions, located in `high_level/python/examples/` and `high_level/cpp/` directories.

### E1: Get Available Motions

Lists all server-available motions and their parameters.

=== "Python"

    ```python
    from dobot_quad import RobotClient

    robot = RobotClient("192.168.5.2:50051")
    res = robot.get_motions()

    for m in res.motions:
        print(f"  [{m.motion_id}]")
        for p in m.parameters:
            print(f"      {p.key}: {p.float_value or p.int_value or p.string_value}")
    ```

=== "C++"

    ```cpp
    #include "robot_client.h"

    robot::Client client("192.168.5.2:50051");
    auto res = client.get_motions();

    for (const auto& m : res.motions())
        std::cout << "  [" << m.motion_id() << "]" << std::endl;
    ```

### E2: Get Current State

=== "Python"

    ```python
    robot = RobotClient("192.168.5.2:50051")
    state = robot.get_current_state_name()
    print(f"Current state: {state}")
    ```

=== "C++"

    ```cpp
    robot::Client client("192.168.5.2:50051");
    auto state = client.get_current_state_name();
    std::cout << "Current state: " << state << std::endl;
    ```

### E3: State Switching

Supports command-line arguments or interactive selection. The program automatically displays the appropriate state list based on robot type.

=== "Python (Legged)"

    ```python
    robot.set_target_state("balance_stand")
    robot.walk()
    robot.flying_trot()
    robot.change_mode()
    ```

=== "Python (Wheeled)"

    ```python
    robot.wheel_loco()
    robot.drift()
    robot.handstand()
    robot.change_mode()
    ```

=== "C++ (Legged)"

    ```cpp
    client.balance_stand();
    client.walk();
    client.flying_trot();
    client.change_mode();
    ```

=== "C++ (Wheeled)"

    ```cpp
    client.wheel_loco();
    client.drift();
    client.handstand();
    client.change_mode();
    ```

### E4: Velocity Sequence

=== "Python (Legged)"

    ```python
    steps = [
        (0.8, 0, 0, 2),   # forward 2s
        (0, 0, 0, 1),     # stop 1s
        (-0.8, 0, 0, 2),  # backward 2s
        (0, 0, 0, 1),     # stop 1s
    ]
    robot.velocity_sequence(steps, gait="walk", speed_ratio=60)
    # Also supports flying_trot:
    robot.velocity_sequence(steps, gait="flying_trot")
    ```

=== "Python (Wheeled)"

    ```python
    steps = [
        (0.8, 0, 0, 2),    # forward 2s
        (0, 0.3, 0, 2),    # strafe left 2s
        (0, 0, 0.4, 2),    # turn left 2s
        (0, 0, 0, 1),      # stop 1s
    ]
    robot.velocity_sequence(steps, gait="wheel_loco", speed_ratio=60)
    ```

=== "C++ (Legged)"

    ```cpp
    std::vector<robot::VelocityStep> steps = {
        {0.8f, 0, 0, 2},   // forward 2s
        {0, 0, 0, 1},      // stop 1s
        {-0.8f, 0, 0, 2},  // backward 2s
        {0, 0, 0, 1},      // stop 1s
    };
    client.velocity_sequence(steps, "walk", 60);
    ```

=== "C++ (Wheeled)"

    ```cpp
    std::vector<robot::VelocityStep> steps = {
        {0.8f, 0, 0, 2},     // forward 2s
        {0, 0.3f, 0, 2},     // strafe left 2s
        {0, 0, 0.4f, 2},     // turn left 2s
        {0, 0, 0, 1},        // stop 1s
    };
    client.velocity_sequence(steps, "wheel_loco", 60);
    ```

### E5: Robot Telemetry

=== "Python"

    ```python
    res = robot.get_state()
    print(f"Current state: {res.current_state}")
    print(f"Speed ratio:   {res.current_speed_ratio}")

    s = res.robot_state
    print(f"Body pos: {list(s.pos_body)}")
    print(f"Leg torques: {list(s.jtau_leg)}")
    ```

=== "C++"

    ```cpp
    auto res = client.get_state();
    std::cout << "Current state: " << res.current_state() << std::endl;
    const auto& s = res.robot_state();
    // s.pos_body(), s.jtau_leg(), etc.
    ```

### E6: Balance Actions

!!! warning "Legged Robot Only"
Balance actions are only available on the legged robot (miniQuad). The wheeled robot will display an unsupported message and exit.

=== "Python"

    ```python
    # Single-axis functions (dynamic)
    robot.balance_pitch(15.0, 2.0, "dynamic")
    robot.balance_yaw(20.0, 2.0, "dynamic")
    robot.balance_roll(-15.0, 2.0, "dynamic")
    robot.balance_height(-0.05, 2.0, "dynamic")

    # Single-axis functions (static)
    robot.balance_pitch(-15.0, 2.5, "static")
    robot.balance_yaw(-20.0, 2.5, "static")
    robot.balance_roll(15.0, 2.5, "static")
    robot.balance_height(-0.08, 2.5, "static")

    # balance_sequence
    robot.balance_sequence([
        ("balance_pitch", 15.0, 2.0, "dynamic"),
        ("balance_yaw", 20.0, 2.0, "dynamic"),
        ("balance_roll", -15.0, 2.0, "dynamic"),
        ("balance_height", -0.05, 2.0, "dynamic"),
        ("balance_neutral", 0.0, 0.5, "dynamic"),
    ])

    # Two composite poses
    robot.dynamic_pose(3.0, roll_deg=10, pitch_deg=10, yaw_deg=15, height_m=-0.05)
    robot.static_pose(3.0, roll_deg=10, pitch_deg=10, yaw_deg=15, height_m=-0.05)
    robot.balance_neutral()
    ```

=== "C++"

    ```cpp
    // Single-axis functions (dynamic)
    client.balance_pitch(15.0f, 2.0f, "dynamic");
    client.balance_yaw(20.0f, 2.0f, "dynamic");
    client.balance_roll(-15.0f, 2.0f, "dynamic");
    client.balance_height(-0.05f, 2.0f, "dynamic");

    // Single-axis functions (static)
    client.balance_pitch(-15.0f, 2.5f, "static");
    client.balance_yaw(-20.0f, 2.5f, "static");
    client.balance_roll(15.0f, 2.5f, "static");
    client.balance_height(-0.08f, 2.5f, "static");

    // balance_sequence
    client.balance_sequence({
        {"balance_pitch", 15.0f, 2.0f, "dynamic"},
        {"balance_yaw", 20.0f, 2.0f, "dynamic"},
        {"balance_roll", -15.0f, 2.0f, "dynamic"},
        {"balance_height", -0.05f, 2.0f, "dynamic"},
        {"balance_neutral", 0.0f, 0.5f, "dynamic"},
    });

    // Two composite poses
    client.dynamic_pose(3.0f, 10.0f, 10.0f, 15.0f, -0.05f);
    client.static_pose(3.0f, 10.0f, 10.0f, 15.0f, -0.05f);
    client.balance_neutral();
    ```

### E7: Line Walk

=== "Python"

    ```python
    robot.walk_forward(2.0)       # Forward 2m (max 3m)
    robot.walk_backward(1.5)      # Backward 1.5m
    robot.move_left(1.0)          # Left 1m (formerly walk_left)
    robot.move_right(1.0)         # Right 1m (formerly walk_right)

    # Using generic interface:
    robot.line_walk("forward", 2.0)
    robot.line_walk(2, 1.0)       # direction=2 (left)
    ```

=== "C++"

    ```cpp
    client.walk_forward(2.0);       // Forward 2m (max 3m)
    client.walk_backward(1.5);      // Backward 1.5m
    client.move_left(1.0);          // Left 1m (formerly walk_left)
    client.move_right(1.0);         // Right 1m (formerly walk_right)

    // Using generic interface:
    client.line_walk(0, 2.0);       // direction=0 (forward)
    ```

### E8: Rotation

=== "Python"

    ```python
    robot.rotate("left", 90)         # Rotate left 90°
    robot.rotate_right(45)           # Rotate right 45°
    robot.circle("left", turns=3)    # Rotate left 3 turns (max 10)
    robot.rotate_walk(-45, 2.0)      # Walk 2m toward -45° direction (left)
    ```

=== "C++"

    ```cpp
    client.rotate("left", 90);       // Rotate left 90°
    client.rotate_right(45);         // Rotate right 45°
    client.circle("left", 3);        // Rotate left 3 turns (max 10)
    client.rotate_walk(-45, 2.0);    // Walk 2m toward -45° direction (left)
    ```

### E9: Combo Sequence

Arduino-style sequential blocking calls — each function blocks until motion completes. The program executes different flows based on robot type.

=== "Python (Legged)"

    ```python
    # Full flow: state switch + change_mode + motion + balance
    robot.passive(); robot.ready(); robot.balance_stand()
    robot.walk(); robot.change_mode(); robot.change_mode()

    robot.walk_forward(1.0); robot.walk_backward(1.0)
    robot.move_left(1.0); robot.move_right(1.0)

    robot.rotate_left(90); robot.rotate_left(180)
    robot.rotate_right(90); robot.rotate_right(180)
    robot.circle("left", 1)

    robot.balance_pitch(15.0, 2.0, "dynamic"); robot.balance_pitch(-15.0, 2.5, "static")
    robot.balance_yaw(20.0, 2.0, "dynamic");   robot.balance_yaw(-20.0, 2.5, "static")
    robot.balance_roll(15.0, 2.0, "dynamic");  robot.balance_roll(-15.0, 2.5, "static")
    robot.balance_height(-0.05, 2.0, "dynamic"); robot.balance_height(-0.08, 2.5, "static")

    robot.dynamic_pose(3.0, roll_deg=10, pitch_deg=10, yaw_deg=15, height_m=-0.05)
    robot.static_pose(3.0, roll_deg=10, pitch_deg=10, yaw_deg=15, height_m=-0.05)
    robot.balance_neutral()

    robot.wave_hand(); robot.dance(); robot.recovery()
    robot.stand_down()
    ```

=== "Python (Wheeled)"

    ```python
    # Wheeled full flow: state switch + motion
    robot.passive(); robot.ready()
    robot.wheel_loco()
    robot.change_mode(); robot.change_mode()

    robot.walk_forward(1.0); robot.walk_backward(1.0)
    robot.move_left(1.0); robot.move_right(1.0)

    robot.rotate_left(90); robot.rotate_right(90)
    robot.circle("left", 1)

    # Wheeled-specific state switching
    robot.drift()
    robot.wheel_loco()
    robot.handstand()

    robot.stand_down()
    ```

=== "C++ (Legged)"

    ```cpp
    // Full flow: state switch + change_mode + motion + balance
    client.passive(); client.ready(); client.balance_stand();
    client.walk(); client.change_mode(); client.change_mode();

    client.walk_forward(1.0f); client.walk_backward(1.0f);
    client.move_left(1.0f); client.move_right(1.0f);

    client.rotate_left(90.0f); client.rotate_left(180.0f);
    client.rotate_right(90.0f); client.rotate_right(180.0f);
    client.circle("left", 1);

    client.balance_pitch(15.0f, 2.0f, "dynamic"); client.balance_pitch(-15.0f, 2.5f, "static");
    client.balance_yaw(20.0f, 2.0f, "dynamic");   client.balance_yaw(-20.0f, 2.5f, "static");
    client.balance_roll(15.0f, 2.0f, "dynamic");  client.balance_roll(-15.0f, 2.5f, "static");
    client.balance_height(-0.05f, 2.0f, "dynamic"); client.balance_height(-0.08f, 2.5f, "static");

    client.dynamic_pose(3.0f, 10.0f, 10.0f, 15.0f, -0.05f);
    client.static_pose(3.0f, 10.0f, 10.0f, 15.0f, -0.05f);
    client.balance_neutral();

    client.wave_hand(); client.dance(); client.recovery();
    client.stand_down();
    ```

=== "C++ (Wheeled)"

    ```cpp
    // Wheeled full flow: state switch + motion
    client.passive(); client.ready();
    client.wheel_loco();
    client.change_mode(); client.change_mode();

    client.walk_forward(1.0f); client.walk_backward(1.0f);
    client.move_left(1.0f); client.move_right(1.0f);

    client.rotate_left(90.0f); client.rotate_right(90.0f);
    client.circle("left", 1);

    // Wheeled-specific state switching
    client.drift();
    client.wheel_loco();
    client.handstand();

    client.stand_down();
    ```

### E10: Configuration Demo

=== "Python"

    ```python
    # Query current speed ratio (returns local tracked value)
    sr = robot.get_speed_ratio()
    print(f"Speed ratio: {sr}")

    # Set base speed ratio
    robot.set_speed_ratio(30)

    # Without speed_ratio, uses current base value (30)
    robot.walk_forward(2.0)

    # Explicit speed_ratio=100, temporarily override, restores to 30 after execution
    robot.walk_forward(2.0, speed_ratio=100)

    # Obstacle avoidance switch
    robot.set_obstacle_avoidance(True)    # or "on"
    robot.set_obstacle_avoidance(False)   # or "off"
    ```

=== "C++"

    ```cpp
    // Query current speed ratio (returns local tracked value)
    int sr = client.get_speed_ratio();
    std::cout << "Speed ratio: " << sr << std::endl;

    // Set base speed ratio
    client.set_speed_ratio(30);

    // Without speed_ratio, uses current base value (30)
    client.walk_forward(2.0);

    // Explicit speed_ratio=100, temporarily override, restores to 30 after execution
    client.walk_forward(2.0, 100);

    // Obstacle avoidance switch
    client.set_obstacle_avoidance(true);
    client.set_obstacle_avoidance("off");
    ```

### E11: LED Control Demo

=== "Python"

    ```python
    from dobot_quad import Leg, Color

    # Set all legs green
    robot.set_all_legs_color(Color.GREEN)

    # Front legs white, rear legs blue
    robot.set_legs_rgb([Leg.FL, Leg.FR], Color.WHITE)
    robot.set_legs_rgb([Leg.RL, Leg.RR], Color.BLUE)

    # Restore default lighting
    robot.reset_legs()
    ```

=== "C++"

    ```cpp
    // Set all legs green
    client.set_all_legs_color(Color::GREEN);

    // Front legs white, rear legs blue
    client.set_legs_rgb({Leg::FL, Leg::FR}, Color::WHITE);
    client.set_legs_rgb({Leg::RL, Leg::RR}, Color::BLUE);

    // Restore default lighting
    client.reset_legs();
    ```

### E12: Camera Video Streaming

    ```bash
    # Python
    python examples/e12_video_stream.py 192.168.5.2:50051 --pull
    # C++
    ./e12_video_stream 192.168.5.2:50051 --camera front --pull
    ```

`--pull` opens the returned address with ffmpeg, which shows that the address can
be played by any standard player. The script itself is a few lines of API calls
(see [2.15](#215-camera-video-streaming)).

### E13: Closed-loop Rotation

    ```bash
    # Python (e8b)
    python examples/e8b_rotate_feedback.py 192.168.5.2:50051 90 --tol 0.1
    # C++ (e13)
    ./e13_rotate_closed_loop 192.168.5.2:50051 90 --tol 0.1
    ```

Turns in place with yaw feedback: reads `get_yaw_rad()`, calls `rotate_deg()`,
prints the `RotateResult` (`ok`, `error`, `delta`, `attempts`) and turns back with
`rotate_rad()`. Shows the difference from the open-loop `rotate()` (see [2.8.4](#284-rotate_rad-rotate_deg-rotate_to-higher-precision-in-place-rotation)).

## Parameter Quick Reference

| Parameter                           | Range                                                | Functions                                                                     |
| ----------------------------------- | ---------------------------------------------------- | ----------------------------------------------------------------------------- |
| speed_ratio                         | [10, 100]                                            | set_speed_ratio; optional override: line_walk, velocity_sequence, rotate_walk |
| distance                            | **[0, 3] m**                                         | walk_forward, walk_backward, move_left, move_right, rotate_walk               |
| angle (rotate)                      | [0, 3600]°                                            | rotate, rotate_left, rotate_right                                             |
| angle (rotate_rad / rotate_deg)     | any (multi-turn allowed)                              | rotate_rad, rotate_deg                                                        |
| tol (closed-loop rotation)          | ≥ 0, default 0.1 rad                                  | rotate_rad, rotate_deg, rotate_to                                             |
| angle (rotate_walk)                 | **[-180, 180]°**                                     | rotate_walk                                                                   |
| turns                               | **[1, 10]**                                          | circle                                                                        |
| balance value (rpy)                 | roll: [-17.0, 17.0]°, pitch: [-11.5, 11.5]°, yaw: [-11.5, 11.5]° | balance_pitch/yaw/roll, balance_sequence                                      |
| balance value (height)              | [-0.08, 0] m                                         | balance_height, balance_sequence                                              |
| balance duration                    | [0.5, 5] s                                           | All balance\_\* functions                                                     |
| dynamic_pose / static_pose angles   | roll: [-17.0, 17.0]°, pitch: [-11.5, 11.5]°, yaw: [-11.5, 11.5]° | dynamic_pose, static_pose                                                     |
| dynamic_pose / static_pose height   | [-0.08, 0] m                                         | dynamic_pose, static_pose                                                     |
| dynamic_pose / static_pose duration | [1, 5] s                                             | dynamic_pose, static_pose                                                     |
| obstacle_avoidance                  | bool / "on" / "off"                                  | set_obstacle_avoidance                                                        |
