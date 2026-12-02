"""Contract invariants: immutability, units, validation."""

from __future__ import annotations

import math

import pytest

from dobot_quad.contracts import (
    CONTRACT_VERSION,
    CameraId,
    CommandKind,
    Frame,
    Imu,
    Joints,
    MotionCommand,
    RobotState,
    Source,
    Trajectory,
    Waypoint,
)


def _cmd(**kwargs):
    base = dict(
        id="c1",
        source=Source.VOICE,
        kind=CommandKind.ACTION,
        action="walk_forward",
        params={"distance": 0.5},
    )
    base.update(kwargs)
    return MotionCommand(**base)


def test_version_is_present():
    assert CONTRACT_VERSION == "1.0.0"


def test_command_freezes_params_and_exposes_priority():
    cmd = _cmd(params={"distance": 0.5, "speed": 30})
    assert dict(cmd.params) == {"distance": 0.5, "speed": 30}
    assert cmd.priority == 40
    assert cmd.param("distance") == 0.5
    assert cmd.param("missing", 7) == 7
    with pytest.raises(Exception):
        cmd.params = ()  # type: ignore[misc]


def test_command_rejects_bad_values():
    with pytest.raises(ValueError):
        _cmd(id="")
    with pytest.raises(ValueError):
        _cmd(ttl_ms=-1)
    with pytest.raises(TypeError):
        _cmd(params={"bad": object()})


def test_command_to_dict_is_serialisable():
    data = _cmd().to_dict()
    assert data["source"] == "voice"
    assert data["kind"] == "action"
    assert data["params"] == {"distance": 0.5}


def test_trajectory_validates_monotonic_time():
    traj = Trajectory.from_tuples(1, 0, [(0.0, 0, 0, 0), (0.1, 0.1, 0, 0)])
    traj.validate()
    assert traj.duration_s == pytest.approx(0.1)

    bad = Trajectory.from_tuples(1, 0, [(0.2, 0, 0, 0), (0.1, 0.1, 0, 0)])
    with pytest.raises(ValueError):
        bad.validate()


def test_trajectory_rejects_empty_and_bad_confidence():
    with pytest.raises(ValueError):
        Trajectory(1, 0, ()).validate()
    with pytest.raises(ValueError):
        Trajectory(1, 0, (Waypoint(0, 0, 0, 0),), confidence=1.5)


def test_waypoint_rejects_nan():
    with pytest.raises(ValueError):
        Waypoint(0.0, math.nan, 0.0, 0.0)


def test_joints_requires_12_or_16():
    with pytest.raises(ValueError):
        Joints(1, 0, (0.0,) * 10, (0.0,) * 10, (0.0,) * 10)
    assert len(Joints(1, 0, (0.0,) * 12, (0.0,) * 12, (0.0,) * 12).q_rad) == 12


def test_imu_rejects_non_finite():
    with pytest.raises(ValueError):
        Imu(1, 0, (1, 0, 0, 0), (0, 0, 0), (0, 0, math.inf), (0, 0, 0))


def test_frame_rejects_zero_size():
    with pytest.raises(ValueError):
        Frame(CameraId.FRONT_RGB, 1, 0, "jpeg", 0, 480, b"")
