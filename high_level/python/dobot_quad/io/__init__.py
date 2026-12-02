"""IO facade: sensors, video, audio, state, LED.

Applications should go through this package instead of importing
``dds_middleware_python`` or DDS messages directly.
"""

from __future__ import annotations

from dobot_quad.io.audio.source import Microphone, Speaker
from dobot_quad.io.camera.source import CameraSource
from dobot_quad.io.led.control import LedControl
from dobot_quad.io.state.source import StateSource, Subscription
from dobot_quad.io.video.adapter import VideoAdapter

__all__ = [
    "CameraSource",
    "LedControl",
    "Microphone",
    "Speaker",
    "StateSource",
    "Subscription",
    "VideoAdapter",
]
