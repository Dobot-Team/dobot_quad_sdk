"""Thin adapter over the existing ``RobotClient.video`` control plane.

The media plane is still RTSP: this module only starts/stops the stream and
returns the address, exactly like ``robot.video`` today.
"""

from __future__ import annotations

from dobot_quad.contracts.sensor import CameraId
from dobot_quad.video import CameraId as VideoCameraId

_MAP = {
    CameraId.FRONT_RGB: VideoCameraId.FRONT_RGB,
    CameraId.REAR_RGB: VideoCameraId.REAR_RGB,
    CameraId.FRONT_DEPTH: VideoCameraId.FRONT_RGB,   # depth cameras have no RTSP stream
    CameraId.REAR_DEPTH: VideoCameraId.REAR_RGB,
}


class VideoAdapter:
    def __init__(self, client: object) -> None:
        self._client = client

    def open(self, camera: CameraId) -> str:
        return self._client.video.open(_MAP[camera])  # type: ignore[attr-defined]

    def close(self, camera: CameraId) -> None:
        self._client.video.close(_MAP[camera])  # type: ignore[attr-defined]

    def is_streaming(self, camera: CameraId) -> bool:
        return bool(self._client.video.is_streaming(_MAP[camera]))  # type: ignore[attr-defined]

    def uri(self, camera: CameraId) -> str:
        return self._client.video.uri(_MAP[camera])  # type: ignore[attr-defined]
