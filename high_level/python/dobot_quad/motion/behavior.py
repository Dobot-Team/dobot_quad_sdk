"""Behavior protocol: periodic producers of commands (balance, trajectory)."""

from __future__ import annotations

from typing import Protocol, runtime_checkable

from dobot_quad.contracts.command import MotionCommand
from dobot_quad.contracts.state import RobotState


@runtime_checkable
class Behavior(Protocol):
    name: str
    priority: int

    def tick(self, state: RobotState, now_ns: int) -> MotionCommand | None: ...
