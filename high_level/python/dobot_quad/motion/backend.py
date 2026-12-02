"""Motion backend protocol: the only objects allowed to command the robot."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Protocol, runtime_checkable

from dobot_quad.contracts.command import MotionCommand, TaskInfo


@dataclass(frozen=True, slots=True)
class BackendStatus:
    name: str
    ready: bool
    busy: bool
    current_task: str | None = None
    detail: str = ""


@runtime_checkable
class MotionBackend(Protocol):
    name: str

    def start(self, command: MotionCommand) -> TaskInfo: ...

    def cancel(self, task_id: str) -> TaskInfo | None: ...

    def stop(self, reason: str) -> None: ...

    def status(self) -> BackendStatus: ...

    def close(self) -> None: ...
