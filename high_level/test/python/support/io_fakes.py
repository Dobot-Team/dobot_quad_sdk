"""In-memory IO implementations.

They are intentionally first-class (not test-only): applications can run the
whole SDK off-robot with ``--demo``, and unit tests get deterministic feeds.
"""

from __future__ import annotations

import base64
import time
from collections import deque
from typing import Sequence

from dobot_quad.contracts.sensor import CameraId, Frame, Utterance
from dobot_quad.contracts.state import HealthState, RobotState, StateHealth
from dobot_quad.io.state.source import StateCallback


class _FakeSubscription:
    def __init__(self, owner: "FakeStateSource", callback: StateCallback) -> None:
        self._owner = owner
        self._callback = callback
        self._closed = False

    def close(self) -> None:
        if not self._closed:
            self._closed = True
            self._owner._unsubscribe(self._callback)


class FakeStateSource:
    """Latest-value + ring buffer + downsampled callbacks."""

    def __init__(self, capacity: int = 2000, stale_after_ms: float = 200.0) -> None:
        self._samples: deque[RobotState] = deque(maxlen=capacity)
        self._subs: dict[int, tuple[float, StateCallback, int]] = {}
        self._next_sub = 1
        self._stale_after_ns = int(stale_after_ms * 1_000_000)
        self._forced_stale = False
        self._closed = False

    # -- producer ---------------------------------------------------------
    def push(self, state: RobotState) -> None:
        if self._closed:
            return
        self._samples.append(state)
        for key, (hz, callback, last_ns) in list(self._subs.items()):
            if hz <= 0:
                continue
            period = int(1_000_000_000 / hz)
            if state.stamp_ns - last_ns >= period:
                self._subs[key] = (hz, callback, state.stamp_ns)
                callback(state)

    def mark_stale(self, stale: bool = True) -> None:
        self._forced_stale = stale

    # -- StateSource ------------------------------------------------------
    def latest(self) -> RobotState | None:
        return self._samples[-1] if self._samples else None

    def history(self, n: int) -> Sequence[RobotState]:
        if n <= 0:
            return ()
        return tuple(list(self._samples)[-n:])

    def subscribe(self, hz: float, callback: StateCallback) -> _FakeSubscription:
        key = self._next_sub
        self._next_sub += 1
        self._subs[key] = (float(hz), callback, -1)
        return _FakeSubscription(self, callback)

    def _unsubscribe(self, callback: StateCallback) -> None:
        for key, (_, cb, _) in list(self._subs.items()):
            if cb is callback:
                del self._subs[key]

    def health(self) -> StateHealth:
        if self._closed or not self._samples:
            return StateHealth(HealthState.LOST, 0.0, 0.0, 0, 0)
        last = self._samples[-1]
        window = list(self._samples)[-20:]
        rate = 0.0
        jitter = 0.0
        if len(window) >= 2:
            span = window[-1].stamp_ns - window[0].stamp_ns
            if span > 0:
                rate = (len(window) - 1) * 1e9 / span
                deltas = [
                    window[i + 1].stamp_ns - window[i].stamp_ns
                    for i in range(len(window) - 1)
                ]
                mean = sum(deltas) / len(deltas)
                jitter = (sum((d - mean) ** 2 for d in deltas) / len(deltas)) ** 0.5 / 1e6
        age = time.time_ns() - last.stamp_ns
        stale = self._forced_stale or (last.stamp_ns > 0 and age > self._stale_after_ns)
        return StateHealth(
            HealthState.STALE if stale else HealthState.OK,
            rate,
            jitter,
            0,
            last.stamp_ns,
        )

    def close(self) -> None:
        self._closed = True
        self._subs.clear()


class FakeCameraSource:
    def __init__(self) -> None:
        self._frames: dict[CameraId, Frame] = {}
        self._closed = False

    def push(self, frame: Frame) -> None:
        self._frames[frame.camera] = frame

    def latest(self, camera: CameraId) -> Frame | None:
        return self._frames.get(camera)

    def snapshot(self, camera: CameraId, timeout_s: float = 1.0) -> Frame | None:
        return self.latest(camera)

    def list_cameras(self) -> Sequence[CameraId]:
        return tuple(self._frames)

    def close(self) -> None:
        self._closed = True
        self._frames.clear()


class FakeMicrophone:
    def __init__(self) -> None:
        self._queue: deque[Utterance] = deque()
        self._closed = False

    def push(self, utterance: Utterance) -> None:
        self._queue.append(utterance)

    def listen(self, timeout_s: float = 5.0) -> Utterance | None:
        if self._closed or not self._queue:
            return None
        return self._queue.popleft()

    def close(self) -> None:
        self._closed = True
        self._queue.clear()


class FakeSpeaker:
    def __init__(self) -> None:
        self.played: list[bytes] = []
        self._closed = False

    def play(self, pcm: bytes) -> None:
        if not self._closed:
            self.played.append(bytes(pcm))

    def close(self) -> None:
        self._closed = True


class FakeVideo:
    """Stand-in for ``RobotClient.video`` (RTSP control plane)."""

    def __init__(self) -> None:
        self._open: dict[CameraId, str] = {}
        self.closed: list[CameraId] = []

    def open(self, camera: CameraId) -> str:
        uri = f"rtsp://fake:8554/{camera.value}"
        self._open[camera] = uri
        return uri

    def close(self, camera: CameraId) -> None:
        self._open.pop(camera, None)
        self.closed.append(camera)

    def is_streaming(self, camera: CameraId) -> bool:
        return camera in self._open


class FakeLed:
    def __init__(self) -> None:
        self.calls: list[tuple[str, tuple[float, ...]]] = []

    def set_leg_rgb(self, leg: str, r: int, g: int, b: int, brightness: int = 100) -> None:
        self.calls.append(("leg", (float(r), float(g), float(b), float(brightness))))

    def set_all(self, color: str) -> None:
        self.calls.append(("all", (0.0, 0.0, 0.0, 0.0)))

    def off(self) -> None:
        self.calls.append(("off", ()))


# ---------------------------------------------------------------------------
# Builders for demos / tests
# ---------------------------------------------------------------------------
def make_robot_state(
    seq: int = 1,
    stamp_ns: int | None = None,
    *,
    roll_rad: float = 0.0,
    pitch_rad: float = 0.0,
    yaw_rad: float = 0.0,
    joints: int = 12,
) -> RobotState:
    from dobot_quad.contracts.state import Battery, Imu, Joints

    stamp = time.time_ns() if stamp_ns is None else stamp_ns
    return RobotState(
        seq=seq,
        stamp_ns=stamp,
        imu=Imu(
            seq=seq,
            stamp_ns=stamp,
            quat_wxyz=(1.0, 0.0, 0.0, 0.0),
            gyro_rad_s=(0.0, 0.0, 0.0),
            accel_m_s2=(0.0, 0.0, 9.81),
            rpy_rad=(roll_rad, pitch_rad, yaw_rad),
        ),
        joints=Joints(
            seq=seq,
            stamp_ns=stamp,
            q_rad=(0.0,) * joints,
            dq_rad_s=(0.0,) * joints,
            tau_nm=(0.0,) * joints,
        ),
        battery=Battery(seq=seq, stamp_ns=stamp, percent=80.0),
    )


_DEMO_JPEG = base64.b64decode(
    "/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAYEBQYFBAYGBQYHBwYIChAKCgkJChQODwwQFxQYGBcUFhYaHSUfGhsjHBYWICwgIyYnKSopGR8tMC0oMCUoKSj/2wBDAQcHBwoIChMKChMoGhYaKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCj/wAARCAABAAEDASIAAhEBAxEB/8QAHwAAAQUBAQEBAQEAAAAAAAAAAAECAwQFBgcICQoL/8QAtRAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6/8QAHwEAAwEBAQEBAQEBAQAAAAAAAAECAwQFBgcICQoL/8QAtREAAgECBAQDBAcFBAQAAQJ3AAECAxEEBSExBhJBUQdhcRMiMoEIFEKRobHBCSMzUvAVYnLRChYkNOEl8RcYGRomJygpKjU2Nzg5OkNERUZHSElKU1RVVldYWVpjZGVmZ2hpanN0dXZ3eHl6goOEhYaHiImKkpOUlZaXmJmaoqOkpaanqKmqsrO0tba3uLm6wsPExcbHyMnK0tPU1dbX2Nna4uPk5ebn6Onq8vP09fb3+Pn6/9oADAMBAAIRAxEAPwDnKKKK+/PhD//Z"
)


def make_frame(
    camera: CameraId = CameraId.FRONT_RGB,
    seq: int = 1,
    stamp_ns: int | None = None,
    payload: bytes = _DEMO_JPEG,
) -> Frame:
    """A valid 1x1 JPEG stub so demos write a file that opens."""
    return Frame(
        camera=camera,
        seq=seq,
        stamp_ns=time.time_ns() if stamp_ns is None else stamp_ns,
        format="jpeg",
        width=1,
        height=1,
        payload=payload,
    )
