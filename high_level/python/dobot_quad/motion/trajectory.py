"""Way-point trajectory to velocity conversion.

Pure math: no backend, no clock, no arbitration.  The arbiter passes the
safety envelope in; this module only clamps and serialises.
"""

from __future__ import annotations

import math
from dataclasses import dataclass

from dobot_quad.contracts.command import CommandKind, MotionCommand, Source
from dobot_quad.contracts.trajectory import Trajectory


@dataclass(frozen=True, slots=True)
class MotionLimits:
    max_vx: float = 0.5
    max_vy: float = 0.3
    max_vyaw: float = 0.6
    max_accel: float = 1.0
    min_step_s: float = 0.02

    def clamp(self, vx: float, vy: float, vyaw: float) -> tuple[float, float, float]:
        return (
            max(-self.max_vx, min(self.max_vx, vx)),
            max(-self.max_vy, min(self.max_vy, vy)),
            max(-self.max_vyaw, min(self.max_vyaw, vyaw)),
        )


@dataclass(frozen=True, slots=True)
class VelocityStep:
    vx: float
    vy: float
    vyaw: float
    duration_s: float


def _wrap_angle(value: float) -> float:
    while value > math.pi:
        value -= 2 * math.pi
    while value < -math.pi:
        value += 2 * math.pi
    return value


class WaypointFollower:
    def follow(self, trajectory: Trajectory, limits: MotionLimits | None = None) -> list[VelocityStep]:
        limits = limits or MotionLimits()
        if not trajectory.valid or len(trajectory.points) < 2:
            return []
        trajectory.validate()

        steps: list[VelocityStep] = []
        prev_v = (0.0, 0.0, 0.0)
        for p0, p1 in zip(trajectory.points, trajectory.points[1:]):
            dt = p1.t_s - p0.t_s
            if dt < limits.min_step_s:
                continue
            vx = (p1.x_m - p0.x_m) / dt
            vy = (p1.y_m - p0.y_m) / dt
            vyaw = _wrap_angle(p1.yaw_rad - p0.yaw_rad) / dt
            vx, vy, vyaw = limits.clamp(vx, vy, vyaw)

            # Simple acceleration limiting: scale the velocity vector down.
            dv = math.sqrt((vx - prev_v[0]) ** 2 + (vy - prev_v[1]) ** 2)
            if dv > limits.max_accel * dt and dv > 1e-9:
                scale = limits.max_accel * dt / dv
                vx = prev_v[0] + (vx - prev_v[0]) * scale
                vy = prev_v[1] + (vy - prev_v[1]) * scale
            prev_v = (vx, vy, vyaw)
            steps.append(VelocityStep(vx, vy, vyaw, dt))
        return steps

    def to_command(
        self,
        trajectory: Trajectory,
        limits: MotionLimits | None = None,
        source: Source = Source.SKILL,
    ) -> MotionCommand | None:
        steps = self.follow(trajectory, limits)
        if not steps:
            return None
        payload = "".join(
            f"{s.vx:.3f},{s.vy:.3f},{s.vyaw:.3f},{s.duration_s:.3f};" for s in steps
        )
        total_s = sum(s.duration_s for s in steps)
        return MotionCommand(
            id=f"traj-{trajectory.seq}",
            source=source,
            kind=CommandKind.VELOCITY,
            action="velocity_sequence",
            params=(("steps", payload),),
            ttl_ms=int((total_s + 2.0) * 1000),
            require_safety=True,
        )
