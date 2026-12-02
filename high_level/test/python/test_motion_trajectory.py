"""Waypoint -> velocity conversion and safety envelope."""

from __future__ import annotations

import math

import pytest

from dobot_quad.contracts import Trajectory
from dobot_quad.motion.trajectory import MotionLimits, WaypointFollower


def _traj(points):
    return Trajectory.from_tuples(1, 0, points)


def test_straight_line_is_clamped():
    follower = WaypointFollower()
    limits = MotionLimits(max_vx=0.5, max_accel=100.0)
    steps = follower.follow(_traj([(0.0, 0, 0, 0), (0.2, 0.5, 0, 0)]), limits)
    assert len(steps) == 1
    assert steps[0].vx == pytest.approx(0.5)
    assert steps[0].vy == pytest.approx(0.0)
    assert steps[0].duration_s == pytest.approx(0.2)


def test_acceleration_limiting():
    follower = WaypointFollower()
    limits = MotionLimits(max_vx=10.0, max_accel=1.0)
    steps = follower.follow(_traj([(0.0, 0, 0, 0), (0.2, 0.5, 0, 0)]), limits)
    # desired 2.5 m/s, one dt of accel 1 m/s^2 -> 0.2 m/s
    assert steps[0].vx == pytest.approx(0.2)


def test_yaw_is_wrapped():
    follower = WaypointFollower()
    limits = MotionLimits(max_vyaw=10.0, max_accel=100.0)
    steps = follower.follow(
        _traj([(0.0, 0, 0, math.pi - 0.1), (0.1, 0, 0, -math.pi + 0.1)]), limits
    )
    assert steps[0].vyaw == pytest.approx(0.2 / 0.1, rel=1e-6)


def test_invalid_trajectory_produces_no_steps():
    follower = WaypointFollower()
    traj = Trajectory(1, 0, (), valid=False)
    assert follower.follow(traj) == []
    assert follower.to_command(traj) is None


def test_to_command_payload():
    follower = WaypointFollower()
    cmd = follower.to_command(_traj([(0.0, 0, 0, 0), (0.2, 0.1, 0, 0)]))
    assert cmd is not None
    assert cmd.action == "velocity_sequence"
    assert cmd.param("steps", "").endswith(";")
    assert cmd.ttl_ms >= 2000


def test_limits_clamp():
    limits = MotionLimits(max_vx=0.5, max_vy=0.3, max_vyaw=0.6)
    assert limits.clamp(1.0, -1.0, 2.0) == (0.5, -0.3, 0.6)
