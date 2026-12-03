"""Unified Python client facade over RobotClient.

One Robot with State / Motion / Config / Led / Video. This mirrors the C++
public API; `RobotClient` remains the transport implementation.
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import Callable

from dobot_quad.robot_client import Color, Leg, RobotClient


@dataclass(frozen=True, slots=True)
class Progress:
    current_index: int
    total_motions: int
    motion_id: str
    state: str
    is_final: bool
    success: bool
    message: str


class State:
    def __init__(self, client: RobotClient) -> None:
        self._client = client

    def motions(self):
        return self._client.get_motions()

    def name(self) -> str:
        return self._client.get_current_state_name()

    def telemetry(self):
        return self._client.get_state()

    def robot_type(self) -> str:
        return self._client.get_robot_type()

    def is_quad(self) -> bool:
        return self._client.is_quad()

    def is_quad_wheel(self) -> bool:
        return self._client.is_quad_wheel()


class Motion:
    def __init__(self, client: RobotClient) -> None:
        self._client = client

    def set_state(self, state: str) -> bool:
        return bool(self._client.set_target_state(state))

    def ready(self) -> bool:
        return bool(self._client.ready())

    def walk(self) -> bool:
        return bool(self._client.walk())

    def rl(self) -> bool:
        return bool(self._client.rl())

    def flying_trot(self) -> bool:
        return bool(self._client.flying_trot())

    def gongxi(self) -> bool:
        return bool(self._client.gongxi())

    def dance(self, duration: int = 10) -> bool:
        return bool(self._client.dance(duration))

    def wave(self, duration: int = 5) -> bool:
        return bool(self._client.wave(duration))

    def wave_hand(self, duration: int = 5) -> bool:
        return bool(self._client.wave_hand(duration))

    def jump(self) -> bool:
        return bool(self._client.jump())

    def recovery(self) -> bool:
        return bool(self._client.recovery())

    def change_mode(self) -> bool:
        return bool(self._client.change_mode())

    def set_progress_callback(self, callback: Callable[[Progress], None] | None) -> None:
        if callback is None:
            self._client.set_progress_callback(None)
            return

        def forward(raw) -> None:
            callback(Progress(raw.current_index, raw.total_motions, raw.current_motion_id,
                              raw.current_state, raw.is_final, raw.success, raw.message))

        self._client.set_progress_callback(forward)

    def walk_forward(self, distance: float = 0.5) -> bool:
        return bool(self._client.walk_forward(distance))

    def walk_backward(self, distance: float = 0.5) -> bool:
        return bool(self._client.walk_backward(distance))

    def move_left(self, distance: float = 0.5) -> bool:
        return bool(self._client.move_left(distance))

    def move_right(self, distance: float = 0.5) -> bool:
        return bool(self._client.move_right(distance))

    def rotate_left(self, angle: float = 90.0) -> bool:
        return bool(self._client.rotate_left(angle))

    def rotate_right(self, angle: float = 90.0) -> bool:
        return bool(self._client.rotate_right(angle))

    def rotate(self, direction: str, angle: float = 90.0) -> bool:
        return self._client.rotate(direction, angle)

    def circle(self, direction: str = "left", turns: int = 1) -> bool:
        return self._client.circle(direction, turns)

    def rotate_walk(self, angle: float = 0.0, distance: float = 0.0) -> bool:
        return bool(self._client.rotate_walk(angle, distance))

    def dynamic_pose(self, duration: float, roll: float, pitch: float, yaw: float, height: float) -> bool:
        return bool(self._client.dynamic_pose(duration, roll, pitch, yaw, height))

    def static_pose(self, duration: float, roll: float, pitch: float, yaw: float, height: float) -> bool:
        return bool(self._client.static_pose(duration, roll, pitch, yaw, height))

    def wheel_loco(self) -> bool:
        return bool(self._client.wheel_loco())

    def drift(self) -> bool:
        return bool(self._client.drift())

    def climb(self) -> bool:
        return bool(self._client.climb())

    def line_walk(self, direction: int, distance: float) -> bool:
        return bool(self._client.line_walk(direction, distance))

    def velocity_sequence(self, steps: str, gait: str = "walk") -> bool:
        return bool(self._client.velocity_sequence(steps, gait=gait))

    def balance_roll(self, value: float, duration: float = 2.0) -> bool:
        return bool(self._client.balance_roll(value, duration))

    def balance_pitch(self, value: float, duration: float = 2.0) -> bool:
        return bool(self._client.balance_pitch(value, duration))

    def balance_yaw(self, value: float, duration: float = 2.0) -> bool:
        return bool(self._client.balance_yaw(value, duration))

    def balance_height(self, value: float, duration: float = 2.0) -> bool:
        return bool(self._client.balance_height(value, duration))

    def balance_neutral(self, duration: float = 0.5) -> bool:
        return bool(self._client.balance_neutral(duration))

    def balance_sequence(self, motions) -> bool:
        return bool(self._client.balance_sequence(motions))

    def atomic(self, action: str) -> bool:
        return bool(self._client.atomic_action(action))

    def stand_down(self) -> bool:
        return bool(self._client.stand_down())

    def passive(self) -> bool:
        return bool(self._client.passive())

    def kill(self) -> bool:
        progress = self._client.execute("kill_robot")
        return bool(progress and progress.success)


class Config:
    def __init__(self, client: RobotClient) -> None:
        self._client = client

    def speed_ratio(self) -> int:
        return self._client.get_speed_ratio()

    def set_speed_ratio(self, ratio: int) -> bool:
        return bool(self._client.set_speed_ratio(ratio).success)

    def obstacle_avoidance(self) -> bool:
        return self._client.get_obstacle_avoidance()

    def set_obstacle_avoidance(self, enabled: bool) -> bool:
        return bool(self._client.set_obstacle_avoidance(enabled).success)


class Led:
    def __init__(self, client: RobotClient) -> None:
        self._client = client

    def set_leg(self, leg: Leg, r: int, g: int, b: int, brightness: int = 255) -> bool:
        return self._client.set_leg_rgb(leg, r, g, b, brightness)

    def set_all(self, color: Color, brightness: int = 255) -> bool:
        return self._client.set_all_legs_color(color, brightness)

    def reset(self, legs=None) -> bool:
        return self._client.reset_legs(legs or [])


class Video:
    def __init__(self, client: RobotClient) -> None:
        self._client = client

    def open(self, camera):
        return self._client.video.open(camera)

    def close_all(self) -> None:
        self._client.video.close_all()


class Robot:
    def __init__(self, address: str = "192.168.5.2:50051") -> None:
        self._client = RobotClient(address, fail_fast=True)
        self._state = State(self._client)
        self._motion = Motion(self._client)
        self._config = Config(self._client)
        self._led = Led(self._client)
        self._video = Video(self._client)

    @property
    def state(self) -> State:
        return self._state

    @property
    def motion(self) -> Motion:
        return self._motion

    @property
    def config(self) -> Config:
        return self._config

    @property
    def led(self) -> Led:
        return self._led

    @property
    def video(self) -> Video:
        return self._video

    @property
    def last_error(self):
        return self._client.last_error

    def on_progress(self, callback: Callable[[Progress], None] | None) -> None:
        self._motion.set_progress_callback(callback)

    def estop(self) -> bool:
        """Software emergency stop: one passive call -> PASSIVE.

        This is not a hardware e-stop. Use the physical e-stop for safety.
        """
        return self._motion.passive()

    def clear_estop(self) -> bool:
        """Second passive call leaves PASSIVE and returns to READY."""
        if self.state.name() != "PASSIVE":
            return False
        return self._motion.passive()

    def close(self) -> None:
        self._client.close()

    def __enter__(self) -> "Robot":
        return self

    def __exit__(self, *exc) -> None:
        self.close()
