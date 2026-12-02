"""End-to-end facade: IO data + motion straight to the backend."""

from __future__ import annotations

from support.demo import make_demo_robot
from dobot_quad.contracts import CameraId, Source, TaskState, Trajectory


def test_demo_robot_exposes_io():
    robot = make_demo_robot()
    assert robot.io.state.latest().seq == 1
    frame = robot.io.camera.snapshot(CameraId.FRONT_RGB)
    assert frame is not None and frame.format == "jpeg"
    uri = robot.io.video.open(CameraId.FRONT_RGB)
    assert uri.startswith("rtsp://")
    robot.io.speaker.play(b"\x00\x00")
    robot.close()


def test_walk_reaches_backend():
    robot = make_demo_robot()
    result = robot.motion.walk_forward(0.5)
    assert result.state is TaskState.RUNNING
    assert robot.status().busy is False
    robot.close()


def test_submit_trajectory():
    robot = make_demo_robot()
    traj = Trajectory.from_tuples(1, 0, [(0.0, 0, 0, 0), (0.2, 0.1, 0, 0)])
    result = robot.motion.submit_trajectory(traj, source=Source.SKILL)
    assert result.state is TaskState.RUNNING
    robot.close()


def test_invalid_trajectory_fails_without_backend_call():
    robot = make_demo_robot()
    from dobot_quad.contracts import Trajectory as TrajectoryType
    traj = TrajectoryType(seq=1, stamp_ns=0, points=(), valid=False)
    result = robot.motion.submit_trajectory(traj)
    assert result.state is TaskState.FAILED
    assert "no executable steps" in result.message
    robot.close()


def test_estop_stops_backend():
    robot = make_demo_robot()
    robot.estop("test")
    assert robot.status().busy is False
    robot.close()


def test_busy_backend_returns_failed():
    robot = make_demo_robot(hold_backend=True)
    assert robot.motion.walk_forward(0.5).state is TaskState.RUNNING
    assert robot.motion.stand().state is TaskState.FAILED
    robot.estop("test")
    robot.close()
