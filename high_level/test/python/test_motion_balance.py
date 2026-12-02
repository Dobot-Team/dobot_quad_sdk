"""Balance controller: trigger, cooldown, clamp, axis selection."""

from __future__ import annotations

import math

from support.io_fakes import make_robot_state
from dobot_quad.motion.balance import BalanceConfig, BalanceController


def _state(roll_deg=0.0, pitch_deg=0.0):
    return make_robot_state(roll_rad=math.radians(roll_deg), pitch_rad=math.radians(pitch_deg))


def test_below_trigger_returns_none():
    ctrl = BalanceController(BalanceConfig(trigger_deg=3.0))
    assert ctrl.update(_state(roll_deg=2.0), now_ns=0) is None


def test_roll_trigger_builds_command():
    ctrl = BalanceController(BalanceConfig(kp=0.8, ki=0.0, kd=0.0, trigger_deg=3.0))
    cmd = ctrl.update(_state(roll_deg=5.0), now_ns=0)
    assert cmd is not None
    assert cmd.action == "balance_roll"
    assert cmd.param("value") == -4.0
    assert cmd.require_safety is False


def test_pitch_selected_when_larger():
    ctrl = BalanceController(BalanceConfig(kp=1.0, ki=0.0, kd=0.0))
    cmd = ctrl.update(_state(roll_deg=1.0, pitch_deg=6.0), now_ns=0)
    assert cmd.action == "balance_pitch"
    assert cmd.param("value") == -6.0


def test_cooldown_blocks_second_trigger():
    ctrl = BalanceController(BalanceConfig(kp=1.0, ki=0.0, kd=0.0, cooldown_s=1.0))
    assert ctrl.update(_state(roll_deg=5.0), now_ns=0) is not None
    assert ctrl.update(_state(roll_deg=5.0), now_ns=500_000_000) is None
    assert ctrl.update(_state(roll_deg=5.0), now_ns=1_100_000_000) is not None


def test_output_is_clamped():
    ctrl = BalanceController(BalanceConfig(kp=10.0, ki=0.0, kd=0.0, max_deg=10.0))
    cmd = ctrl.update(_state(roll_deg=20.0), now_ns=0)
    assert cmd.param("value") == -10.0
