"""ActionBackend task lifecycle against a recording client."""

from __future__ import annotations

import time

from dobot_quad.contracts import CommandKind, MotionCommand, Source, TaskState
from dobot_quad.motion.action import ActionBackend
from support.motion_fakes import FakeRobotClient


def _cmd(action="walk_forward", **params):
    return MotionCommand(
        id=f"t-{action}",
        source=Source.DEMO,
        kind=CommandKind.ACTION,
        action=action,
        params=params,
        created_ns=time.time_ns(),
    )


def test_start_dispatches_and_completes():
    client = FakeRobotClient()
    backend = ActionBackend(client)
    info = backend.start(_cmd("walk_forward", distance=0.7))
    done = backend.wait(info.task_id, timeout_s=2.0)
    assert done.state is TaskState.SUCCEEDED
    assert client.calls == [("walk_forward", (0.7,), {})]
    assert not backend.status().busy


def test_unknown_action_is_failed():
    client = FakeRobotClient()
    client.atomic_action = lambda action: (_ for _ in ()).throw(RuntimeError("nope"))  # type: ignore[assignment]
    backend = ActionBackend(client)
    info = backend.start(_cmd("not_an_action"))
    done = backend.wait(info.task_id, timeout_s=2.0)
    assert done.state is TaskState.FAILED
    assert "nope" in done.message


def test_stop_calls_passive():
    client = FakeRobotClient()
    backend = ActionBackend(client)
    backend.stop("test")
    assert ("passive", (), {}) in client.calls


def test_velocity_sequence_mapping():
    client = FakeRobotClient()
    backend = ActionBackend(client)
    info = backend.start(_cmd("velocity_sequence", steps="0.2,0,0,0.5;"))
    backend.wait(info.task_id, timeout_s=2.0)
    assert client.calls == [
        ("velocity_sequence", ("0.2,0,0,0.5;",), {"stand_down_after": False})
    ]
