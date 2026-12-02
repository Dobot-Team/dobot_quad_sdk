"""Ego-frame waypoint trajectories.

``x`` is forward, ``y`` is left, ``yaw`` is counter-clockwise, all in metres /
radians.  ``t_s`` is the time offset from the trajectory stamp, so roam
(0.3 s spacing) and track (0.1 s spacing) share one type.
"""

from __future__ import annotations

import math
from dataclasses import dataclass
from typing import Iterable


@dataclass(frozen=True, slots=True)
class Waypoint:
    t_s: float
    x_m: float
    y_m: float
    yaw_rad: float

    def __post_init__(self) -> None:
        for name, value in (
            ("t_s", self.t_s),
            ("x_m", self.x_m),
            ("y_m", self.y_m),
            ("yaw_rad", self.yaw_rad),
        ):
            if not math.isfinite(value):
                raise ValueError(f"{name} must be finite")


@dataclass(frozen=True, slots=True)
class Trajectory:
    seq: int
    stamp_ns: int
    points: tuple[Waypoint, ...]
    frame_id: str = "base_link"
    valid: bool = True
    confidence: float = 1.0

    def __post_init__(self) -> None:
        if self.seq < 0:
            raise ValueError("seq must be >= 0")
        if self.stamp_ns < 0:
            raise ValueError("stamp_ns must be >= 0")
        if not 0.0 <= self.confidence <= 1.0:
            raise ValueError("confidence must be in [0, 1]")
        object.__setattr__(self, "points", tuple(self.points))

    def validate(self, *, max_points: int = 64) -> None:
        """Raise ``ValueError`` when the trajectory cannot be executed."""
        if not self.points:
            raise ValueError("trajectory has no points")
        if len(self.points) > max_points:
            raise ValueError(f"too many points: {len(self.points)} > {max_points}")
        last_t = -math.inf
        for i, p in enumerate(self.points):
            if p.t_s < 0:
                raise ValueError(f"point[{i}].t_s must be >= 0")
            if p.t_s <= last_t:
                raise ValueError(f"point[{i}].t_s must be strictly increasing")
            last_t = p.t_s

    @property
    def duration_s(self) -> float:
        return self.points[-1].t_s if self.points else 0.0

    @classmethod
    def from_tuples(
        cls,
        seq: int,
        stamp_ns: int,
        points: Iterable[tuple[float, float, float, float]],
        **kwargs: object,
    ) -> "Trajectory":
        return cls(
            seq=seq,
            stamp_ns=stamp_ns,
            points=tuple(Waypoint(t, x, y, yaw) for t, x, y, yaw in points),
            **kwargs,  # type: ignore[arg-type]
        )
