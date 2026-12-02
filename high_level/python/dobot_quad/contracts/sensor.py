"""Sensor-side contracts: camera frames, utterances, obstacle state."""

from __future__ import annotations

import math
from dataclasses import dataclass
from enum import Enum


class CameraId(str, Enum):
    FRONT_RGB = "front_rgb"
    REAR_RGB = "rear_rgb"
    FRONT_DEPTH = "front_depth"
    REAR_DEPTH = "rear_depth"


@dataclass(frozen=True, slots=True)
class Frame:
    camera: CameraId
    seq: int
    stamp_ns: int
    format: str
    width: int
    height: int
    payload: bytes

    def __post_init__(self) -> None:
        if self.width <= 0 or self.height <= 0:
            raise ValueError("frame size must be positive")
        if not self.format:
            raise ValueError("frame format must not be empty")


@dataclass(frozen=True, slots=True)
class Utterance:
    seq: int
    stamp_ns: int
    text: str
    duration_s: float = 0.0
    pcm: bytes | None = None


class SafetyState(str, Enum):
    SAFE = "safe"
    FRONT_DANGER = "front_danger"
    BACK_DANGER = "back_danger"
    BOTH_DANGER = "both_danger"
    SENSOR_STALE = "sensor_stale"


@dataclass(frozen=True, slots=True)
class ObstacleState:
    stamp_ns: int
    front_m: float
    back_m: float
    front_valid: bool
    back_valid: bool
    state: SafetyState = SafetyState.SAFE

    def __post_init__(self) -> None:
        for name, value in (("front_m", self.front_m), ("back_m", self.back_m)):
            if not math.isfinite(value):
                raise ValueError(f"{name} must be finite")
