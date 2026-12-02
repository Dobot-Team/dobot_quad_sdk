"""Attitude balance behavior.

Reads ``RobotState.imu`` and produces a high-level ``balance_roll`` /
``balance_pitch`` command.  It never calls ``RobotClient`` itself: the arbiter
gates and dispatches the command.
"""

from __future__ import annotations

import math
import time
from dataclasses import dataclass

from dobot_quad.contracts.command import CommandKind, MotionCommand, PRIORITY, Source
from dobot_quad.contracts.state import RobotState


@dataclass(frozen=True, slots=True)
class BalanceConfig:
    target_roll_deg: float = 0.0
    target_pitch_deg: float = 0.0
    trigger_deg: float = 3.0
    settle_deg: float = 1.5
    max_deg: float = 10.0
    kp: float = 0.8
    ki: float = 0.05
    kd: float = 0.0
    duration_s: float = 1.0
    cooldown_s: float = 1.0
    dt_s: float = 0.02


class BalanceController:
    name = "balance"
    priority = PRIORITY[Source.SAFETY]

    def __init__(self, config: BalanceConfig | None = None, clock_ns=time.time_ns) -> None:
        self.config = config or BalanceConfig()
        self._clock_ns = clock_ns
        self._integral = 0.0
        self._last_error = 0.0
        self._last_trigger_ns = -10**18

    def update(self, state: RobotState, now_ns: int | None = None) -> MotionCommand | None:
        now_ns = self._clock_ns() if now_ns is None else now_ns
        cfg = self.config
        roll = math.degrees(state.imu.rpy_rad[0])
        pitch = math.degrees(state.imu.rpy_rad[1])
        err_roll = cfg.target_roll_deg - roll
        err_pitch = cfg.target_pitch_deg - pitch

        axis = "roll" if abs(err_roll) >= abs(err_pitch) else "pitch"
        error = err_roll if axis == "roll" else err_pitch
        if abs(error) < cfg.trigger_deg:
            self._integral = 0.0
            self._last_error = error
            return None
        if now_ns - self._last_trigger_ns < int(cfg.cooldown_s * 1e9):
            return None

        self._integral += error * cfg.dt_s
        derivative = (error - self._last_error) / max(cfg.dt_s, 1e-6)
        output = cfg.kp * error + cfg.ki * self._integral + cfg.kd * derivative
        output = max(-cfg.max_deg, min(cfg.max_deg, output))
        self._last_error = error
        self._last_trigger_ns = now_ns

        return MotionCommand(
            id=f"balance-{now_ns}",
            source=Source.SAFETY,
            kind=CommandKind.ACTION,
            action=f"balance_{axis}",
            params=(("value", round(output, 3)), ("duration", cfg.duration_s)),
            ttl_ms=int(cfg.duration_s * 1000 + 500),
            require_safety=False,
        )
