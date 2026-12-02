"""Fake motion backends used by demos and unit tests."""

from __future__ import annotations

import time

from dobot_quad.contracts.command import MotionCommand, TaskInfo, TaskState
from dobot_quad.motion.backend import BackendStatus


class FakeRobotClient:
    """Records calls instead of talking to gRPC."""

    def __init__(self) -> None:
        self.calls: list[tuple[str, tuple, dict]] = []

    def _record(self, name: str, *args: object, **kwargs: object) -> bool:
        self.calls.append((name, args, dict(kwargs)))
        return True

    def walk_forward(self, distance: float = 0.5) -> bool:
        return self._record("walk_forward", distance)

    def walk_backward(self, distance: float = 0.5) -> bool:
        return self._record("walk_backward", distance)

    def move_left(self, distance: float = 0.5) -> bool:
        return self._record("move_left", distance)

    def move_right(self, distance: float = 0.5) -> bool:
        return self._record("move_right", distance)

    def rotate_left(self, angle: float = 90.0) -> bool:
        return self._record("rotate_left", angle)

    def rotate_right(self, angle: float = 90.0) -> bool:
        return self._record("rotate_right", angle)

    def balance_stand(self) -> bool:
        return self._record("balance_stand")

    def passive(self) -> bool:
        return self._record("passive")

    def wave(self) -> bool:
        return self._record("wave")

    def velocity_sequence(self, steps: str, stand_down_after: bool = False) -> bool:
        return self._record("velocity_sequence", steps, stand_down_after=stand_down_after)

    def balance_roll(self, value: float, duration: float = 1.0) -> bool:
        return self._record("balance_roll", value, duration)

    def balance_pitch(self, value: float, duration: float = 1.0) -> bool:
        return self._record("balance_pitch", value, duration)

    def atomic_action(self, action: str) -> bool:
        return self._record("atomic_action", action)


class FakeActionBackend:
    """Immediate, thread-free backend for arbiter/facade tests."""

    name = "fake"

    def __init__(self, hold: bool = False) -> None:
        self._hold = hold
        self.started: list[MotionCommand] = []
        self.stopped: list[str] = []
        self._busy = False
        self._closed = False
        self._current: str | None = None

    def start(self, command: MotionCommand) -> TaskInfo:
        if self._closed:
            raise RuntimeError("closed")
        if self._busy:
            raise RuntimeError("busy")
        self.started.append(command)
        self._busy = self._hold
        self._current = command.id
        return TaskInfo(command.id, TaskState.RUNNING, "", time.time_ns())

    def finish(self, task_id: str | None = None) -> None:
        self._busy = False
        self._current = None

    def cancel(self, task_id: str) -> TaskInfo | None:
        if task_id != self._current:
            return None
        self.finish()
        return TaskInfo(task_id, TaskState.CANCELLED, "", time.time_ns())

    def stop(self, reason: str) -> None:
        self.stopped.append(reason)
        self.finish()

    def status(self) -> BackendStatus:
        return BackendStatus(self.name, not self._closed, self._busy, self._current)

    def close(self) -> None:
        self._closed = True
        self.stop("closed")
