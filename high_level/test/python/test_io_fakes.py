"""Fake IO behaviour: latest/history/subscription/health."""

from __future__ import annotations

import time

from dobot_quad.contracts import CameraId, Utterance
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


def test_state_source_latest_and_history():
    src = FakeStateSource()
    base = time.time_ns()
    assert src.latest() is None
    for i in range(5):
        src.push(make_robot_state(seq=i + 1, stamp_ns=base + (i + 1) * 20_000_000))
    assert src.latest().seq == 5
    assert [s.seq for s in src.history(2)] == [4, 5]
    assert src.health().state.value == "ok"


def test_state_source_downsampled_subscription():
    src = FakeStateSource()
    seen = []
    sub = src.subscribe(10.0, seen.append)  # 100 ms period
    for i in range(5):
        src.push(make_robot_state(seq=i + 1, stamp_ns=i * 50_000_000))
    # 0, 50, 100, 150, 200 ms -> callbacks at 100 and 200 ms
    assert [s.seq for s in seen] == [3, 5]
    sub.close()
    src.push(make_robot_state(seq=6, stamp_ns=300_000_000))
    assert [s.seq for s in seen] == [3, 5]


def test_state_source_stale():
    src = FakeStateSource()
    src.push(make_robot_state(seq=1, stamp_ns=time.time_ns()))
    assert src.health().ok
    src.mark_stale()
    assert not src.health().ok


def test_camera_fake_snapshot():
    cam = FakeCameraSource()
    frame = make_frame(CameraId.FRONT_DEPTH, seq=3)
    cam.push(frame)
    assert cam.snapshot(CameraId.FRONT_DEPTH) is frame
    assert cam.latest(CameraId.FRONT_RGB) is None
    assert list(cam.list_cameras()) == [CameraId.FRONT_DEPTH]


def test_audio_fakes():
    mic = FakeMicrophone()
    mic.push(Utterance(seq=1, stamp_ns=1, text="前进"))
    assert mic.listen().text == "前进"
    assert mic.listen() is None
    speaker = FakeSpeaker()
    speaker.play(b"\x00\x01")
    assert speaker.played == [b"\x00\x01"]


def test_video_and_led_fakes():
    video = FakeVideo()
    uri = video.open(CameraId.FRONT_RGB)
    assert uri.startswith("rtsp://")
    assert video.is_streaming(CameraId.FRONT_RGB)
    video.close(CameraId.FRONT_RGB)
    assert not video.is_streaming(CameraId.FRONT_RGB)

    led = FakeLed()
    led.set_leg_rgb("FL", 1, 2, 3, 100)
    led.set_all("GREEN")
    led.off()
    assert [c[0] for c in led.calls] == ["leg", "all", "off"]
