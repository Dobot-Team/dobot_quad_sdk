"""Robot state contracts (IMU, joints, battery).

Units are SI and carried in field names.  Every sample has a monotonic
``seq`` and a source ``stamp_ns`` so history consumers can align frames.
"""

from __future__ import annotations

import math
from dataclasses import dataclass
from enum import Enum


@dataclass(frozen=True, slots=True)
class Imu:
    seq: int
    stamp_ns: int
    quat_wxyz: tuple[float, float, float, float]
    gyro_rad_s: tuple[float, float, float]
    accel_m_s2: tuple[float, float, float]
    rpy_rad: tuple[float, float, float]

    def __post_init__(self) -> None:
        if len(self.quat_wxyz) != 4 or len(self.gyro_rad_s) != 3:
            raise ValueError("bad IMU vector length")
        if len(self.accel_m_s2) != 3 or len(self.rpy_rad) != 3:
            raise ValueError("bad IMU vector length")
        for value in (*self.quat_wxyz, *self.gyro_rad_s, *self.accel_m_s2, *self.rpy_rad):
            if not math.isfinite(value):
                raise ValueError("IMU values must be finite")


@dataclass(frozen=True, slots=True)
class Joints:
    seq: int
    stamp_ns: int
    q_rad: tuple[float, ...]
    dq_rad_s: tuple[float, ...]
    tau_nm: tuple[float, ...]

    def __post_init__(self) -> None:
        if not (len(self.q_rad) == len(self.dq_rad_s) == len(self.tau_nm)):
            raise ValueError("joint vectors must have the same length")
        if len(self.q_rad) not in (12, 16):
            raise ValueError(f"expected 12 or 16 joints, got {len(self.q_rad)}")


@dataclass(frozen=True, slots=True)
class Battery:
    seq: int
    stamp_ns: int
    percent: float
    voltage_v: float = 0.0
    current_a: float = 0.0
    temperature_c: float = 0.0


@dataclass(frozen=True, slots=True)
class RobotState:
    seq: int
    stamp_ns: int
    imu: Imu
    joints: Joints
    battery: Battery


class HealthState(str, Enum):
    OK = "ok"
    STALE = "stale"
    LOST = "lost"


@dataclass(frozen=True, slots=True)
class StateHealth:
    state: HealthState
    rate_hz: float
    jitter_ms: float
    dropped: int
    last_stamp_ns: int

    @property
    def ok(self) -> bool:
        return self.state is HealthState.OK
