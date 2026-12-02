"""Robot facade: IO + motion, with motion going straight to MotionBackend."""

from __future__ import annotations

import time
import uuid
from dataclasses import dataclass
from typing import Any, Callable

from dobot_quad.contracts.command import CommandKind, MotionCommand, Source, TaskInfo, TaskState
from dobot_quad.contracts.trajectory import Trajectory
from dobot_quad.io.audio.source import Microphone, Speaker
from dobot_quad.io.camera.source import CameraSource
from dobot_quad.io.led.control import LedControl
from dobot_quad.io.state.source import StateSource
from dobot_quad.io.video.adapter import VideoAdapter
from dobot_quad.motion.backend import BackendStatus, MotionBackend
from dobot_quad.motion.trajectory import MotionLimits, WaypointFollower


@dataclass(frozen=True, slots=True)
class IoFacade:
    state: StateSource
    camera: CameraSource
    microphone: Microphone
    speaker: Speaker
    video: VideoAdapter | Any
    led: LedControl | Any


class MotionFacade:
    """Build MotionCommand objects and hand them to the backend."""

    def __init__(
        self,
        backend: MotionBackend,
        follower: WaypointFollower | None = None,
        clock_ns: Callable[[], int] = time.time_ns,
    ) -> None:
        self._backend = backend
        self._follower = follower or WaypointFollower()
        self._clock_ns = clock_ns

    def _submit(self, action: str, params: dict[str, Any] | None = None,
                *, source: Source = Source.DEMO,
                kind: CommandKind = CommandKind.ACTION) -> TaskInfo:
        command = MotionCommand(
            id=uuid.uuid4().hex,
            source=source,
            kind=kind,
            action=action,
            params=tuple((params or {}).items()),
            created_ns=self._clock_ns(),
        )
        try:
            return self._backend.start(command)
        except Exception as exc:  # noqa: BLE001 - reported through TaskInfo
            return TaskInfo(command.id, TaskState.FAILED, f"{type(exc).__name__}: {exc}")

    def walk_forward(self, distance: float = 0.5, source: Source = Source.DEMO) -> TaskInfo:
        return self._submit("walk_forward", {"distance": float(distance)}, source=source)

    def walk_backward(self, distance: float = 0.5, source: Source = Source.DEMO) -> TaskInfo:
        return self._submit("walk_backward", {"distance": float(distance)}, source=source)

    def move_left(self, distance: float = 0.5, source: Source = Source.DEMO) -> TaskInfo:
        return self._submit("move_left", {"distance": float(distance)}, source=source)

    def move_right(self, distance: float = 0.5, source: Source = Source.DEMO) -> TaskInfo:
        return self._submit("move_right", {"distance": float(distance)}, source=source)

    def rotate_left(self, angle: float = 90.0, source: Source = Source.DEMO) -> TaskInfo:
        return self._submit("rotate_left", {"angle": float(angle)}, source=source)

    def rotate_right(self, angle: float = 90.0, source: Source = Source.DEMO) -> TaskInfo:
        return self._submit("rotate_right", {"angle": float(angle)}, source=source)

    def stand(self, source: Source = Source.DEMO) -> TaskInfo:
        return self._submit("stand", {}, source=source)

    def stop(self, source: Source = Source.SAFETY) -> TaskInfo:
        return self._submit("passive", {}, source=source, kind=CommandKind.STOP)

    def submit(self, command: MotionCommand) -> TaskInfo:
        try:
            return self._backend.start(command)
        except Exception as exc:  # noqa: BLE001 - reported through TaskInfo
            return TaskInfo(command.id, TaskState.FAILED, f"{type(exc).__name__}: {exc}")

    def submit_trajectory(self, trajectory: Trajectory, limits: MotionLimits | None = None,
                          source: Source = Source.SKILL) -> TaskInfo:
        command = self._follower.to_command(trajectory, limits, source=source)
        if command is None:
            return TaskInfo("", TaskState.FAILED, "trajectory has no executable steps")
        return self.submit(command)


class Robot:
    def __init__(self, io: IoFacade, backend: MotionBackend) -> None:
        self._io = io
        self._backend = backend
        self._motion = MotionFacade(backend)

    @property
    def io(self) -> IoFacade:
        return self._io

    @property
    def motion(self) -> MotionFacade:
        return self._motion

    def estop(self, reason: str = "operator") -> None:
        self._backend.stop(reason)

    def status(self) -> BackendStatus:
        return self._backend.status()

    def close(self) -> None:
        self._backend.close()
        for source in (self._io.camera, self._io.microphone, self._io.speaker, self._io.state):
            try:
                source.close()
            except Exception:  # noqa: BLE001 - close must be best effort
                pass
