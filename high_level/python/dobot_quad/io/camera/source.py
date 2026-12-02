"""Camera source protocol: latest frame + on-demand snapshot."""

from __future__ import annotations

from typing import Protocol, Sequence, runtime_checkable

from dobot_quad.contracts.sensor import CameraId, Frame


@runtime_checkable
class CameraSource(Protocol):
    def latest(self, camera: CameraId) -> Frame | None: ...

    def snapshot(self, camera: CameraId, timeout_s: float = 1.0) -> Frame | None: ...

    def list_cameras(self) -> Sequence[CameraId]: ...

    def close(self) -> None: ...
