"""gRPC action backend.

Wraps the existing ``RobotClient`` (blocking, open-loop motion library) in a
small task object so the arbiter can return immediately and callers can wait.
"""

from __future__ import annotations

import threading
import time
from dataclasses import dataclass, field
from typing import Callable

from dobot_quad.contracts.command import MotionCommand, TaskInfo, TaskState
from dobot_quad.contracts.errors import ErrorCode, SdkError
from dobot_quad.motion.backend import BackendStatus


@dataclass
class _Task:
    task_id: str
    state: TaskState = TaskState.PENDING
    message: str = ""
    done: threading.Event = field(default_factory=threading.Event)

    def info(self, now_ns: int) -> TaskInfo:
        return TaskInfo(self.task_id, self.state, self.message, now_ns)


class ActionBackend:
    """Serial, task-oriented adapter over ``RobotClient``."""

    name = "action"

    def __init__(self, client: object, clock_ns: Callable[[], int] = time.time_ns) -> None:
        self._client = client
        self._clock_ns = clock_ns
        self._lock = threading.Lock()
        self._tasks: dict[str, _Task] = {}
        self._current: str | None = None
        self._closed = False

    # -- MotionBackend ----------------------------------------------------
    def start(self, command: MotionCommand) -> TaskInfo:
        if self._closed:
            raise SdkError(ErrorCode.NOT_READY, "backend is closed")
        with self._lock:
            if self._current is not None:
                raise SdkError(ErrorCode.REJECTED, f"backend busy with {self._current}")
            task = _Task(command.id)
            self._tasks[command.id] = task
            self._current = command.id
        threading.Thread(target=self._run, args=(command, task), daemon=True).start()
        return task.info(self._clock_ns())

    def _run(self, command: MotionCommand, task: _Task) -> None:
        with self._lock:
            task.state = TaskState.RUNNING
        try:
            self._dispatch(command)
            with self._lock:
                task.state = TaskState.SUCCEEDED
        except Exception as exc:  # noqa: BLE001 - reported through the task
            with self._lock:
                task.state = TaskState.FAILED
                task.message = f"{type(exc).__name__}: {exc}"
        finally:
            with self._lock:
                self._current = None
            task.done.set()

    def _dispatch(self, command: MotionCommand) -> None:
        action = command.action
        get = command.param
        client = self._client

        if action == "walk_forward":
            client.walk_forward(float(get("distance", 0.5)))
        elif action == "walk_backward":
            client.walk_backward(float(get("distance", 0.5)))
        elif action == "move_left":
            client.move_left(float(get("distance", 0.5)))
        elif action == "move_right":
            client.move_right(float(get("distance", 0.5)))
        elif action == "rotate_left":
            client.rotate_left(float(get("angle", 90.0)))
        elif action == "rotate_right":
            client.rotate_right(float(get("angle", 90.0)))
        elif action == "stand":
            client.balance_stand()
        elif action == "passive":
            client.passive()
        elif action == "wave":
            client.wave()
        elif action == "velocity_sequence":
            client.velocity_sequence(str(get("steps", "")), stand_down_after=False)
        elif action == "balance_roll":
            client.balance_roll(float(get("value", 0.0)), float(get("duration", 1.0)))
        elif action == "balance_pitch":
            client.balance_pitch(float(get("value", 0.0)), float(get("duration", 1.0)))
        else:
            client.atomic_action(action)

    def cancel(self, task_id: str) -> TaskInfo | None:
        with self._lock:
            task = self._tasks.get(task_id)
            if task is None or task.state.terminal:
                return None
            task.state = TaskState.CANCELLED
            self._current = None
        try:
            self._client.passive()
        except Exception:  # noqa: BLE001 - best effort
            pass
        task.done.set()
        return task.info(self._clock_ns())

    def stop(self, reason: str) -> None:
        with self._lock:
            current = self._current
            self._current = None
            if current is not None:
                task = self._tasks.get(current)
                if task is not None and not task.state.terminal:
                    task.state = TaskState.CANCELLED
                    task.message = reason
                    task.done.set()
        try:
            self._client.passive()
        except Exception:  # noqa: BLE001 - stop must not raise
            pass

    def status(self) -> BackendStatus:
        with self._lock:
            current = self._current
            return BackendStatus(
                name=self.name,
                ready=not self._closed,
                busy=current is not None,
                current_task=current,
            )

    def wait(self, task_id: str, timeout_s: float = 30.0) -> TaskInfo:
        with self._lock:
            task = self._tasks.get(task_id)
        if task is None:
            raise SdkError(ErrorCode.INVALID_ARGUMENT, f"unknown task {task_id}")
        task.done.wait(timeout_s)
        return task.info(self._clock_ns())

    def close(self) -> None:
        self._closed = True
        self.stop("backend closed")
