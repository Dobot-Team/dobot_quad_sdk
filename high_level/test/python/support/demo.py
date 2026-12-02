"""Test-only in-memory Robot factory (moved out of the production package)."""
from __future__ import annotations

import time

from dobot_quad.robot import IoFacade, Robot

from support.io_fakes import (
    FakeCameraSource,
    FakeLed,
    FakeMicrophone,
    FakeSpeaker,
    FakeStateSource,
    FakeVideo,
    make_frame,
    make_robot_state,
)
from support.motion_fakes import FakeActionBackend


def make_demo_robot(*, hold_backend: bool = False) -> Robot:
    stamp = time.time_ns()
    state = FakeStateSource()
    state.push(make_robot_state(stamp_ns=stamp))
    camera = FakeCameraSource()
    camera.push(make_frame(stamp_ns=stamp))
    io = IoFacade(
        state=state,
        camera=camera,
        microphone=FakeMicrophone(),
        speaker=FakeSpeaker(),
        video=FakeVideo(),
        led=FakeLed(),
    )
    return Robot(io, FakeActionBackend(hold=hold_backend))
