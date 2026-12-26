"""test_rotate_accuracy.py — closed-loop rotation (rotate_rad / rotate_deg / rotate_to).

Runs fully offline: the stub is replaced by a tiny simulator that integrates the
commanded rotation angle into a fake yaw, so the control loop can be verified
without a robot.
"""

import math

import pytest

from conftest import _make_progress_final, _make_robot_state_response


class _Sim:
    """Simulated robot: rotation commands change the yaw by gain * angle.

    ``bias_deg_at_100`` adds a fixed overshoot per command (in the commanded
    direction), scaled by the current speed ratio the way the field data showed
    (about 5 deg at 10%, 8 deg at 100% on wheel-legged robots).
    """

    def __init__(self, start=0.0, gain=1.0, right_increases_yaw=True, bias_deg_at_100=0.0):
        self.yaw = start
        self.gain = gain
        self.sign = 1.0 if right_increases_yaw else -1.0
        self.bias_deg_at_100 = bias_deg_at_100
        self.commands = []
        self.robot = None

    def state(self):
        resp = _make_robot_state_response()
        resp.robot_state.ori_body = [0.0, 0.0, self.yaw]
        return resp

    def execute(self, req):
        motion = req.sequence.motions[0]
        params = {}
        for p in motion.parameters:
            params[p.key] = p.float_value if p.key == "angle" else p.int_value
        angle = float(params.get("angle", 0.0))
        direction = int(params.get("direction", 0))
        self.commands.append((direction, angle))
        delta = math.radians(angle) * (1.0 if direction == 1 else -1.0) * self.sign * self.gain
        if angle > 0.0 and self.bias_deg_at_100:
            ratio = getattr(self.robot, "_speed_ratio", 100) if self.robot is not None else 100
            overshoot = self.bias_deg_at_100 * max(0.1, ratio / 100.0)
            delta += math.radians(overshoot) * (1.0 if direction == 1 else -1.0) * self.sign
        self.yaw += delta
        return iter([_make_progress_final(True)])


def _wire(robot, sim):
    sim.robot = robot
    robot._mock_stub.GetRobotState.side_effect = lambda *a, **k: sim.state()
    robot._mock_stub.ExecuteSequence.side_effect = lambda req, *a, **k: sim.execute(req)


def _yaw_state(yaw):
    """Build a GetRobotState response carrying one yaw value."""
    resp = _make_robot_state_response()
    resp.robot_state.ori_body = [0.0, 0.0, yaw]
    return resp


class TestRotateRad:
    def test_exact_tracking_single_attempt(self, robot):
        sim = _Sim()
        _wire(robot, sim)
        r = robot.rotate_rad(math.radians(90))
        assert r.ok
        assert abs(r.error_rad) <= 0.1
        assert r.attempts == 1
        assert math.degrees(sim.yaw) == pytest.approx(90.0, abs=1e-6)

    def test_negative_angle_turns_left(self, robot):
        sim = _Sim()
        _wire(robot, sim)
        r = robot.rotate_rad(math.radians(-45))
        assert r.ok
        assert abs(math.degrees(sim.yaw) + 45.0) < 0.1
        direction, _ = sim.commands[0]
        assert direction == 0  # left

    def test_sign_convention_is_learned(self, robot):
        """If 'right' decreases yaw, the loop must still converge.

        The target is re-mapped into the robot's yaw frame as soon as the sign is
        learnt, so a +90 deg request (right/clockwise) ends at -90 deg of yaw.
        """
        sim = _Sim(right_increases_yaw=False)
        _wire(robot, sim)
        r = robot.rotate_rad(math.radians(90))
        assert r.ok
        assert abs(r.error_rad) <= 0.1
        assert r.attempts <= 2
        assert math.degrees(r.target_rad) == pytest.approx(-90.0, abs=1e-6)
        assert math.degrees(sim.yaw) == pytest.approx(-90.0, abs=1.0)

    def test_undershoot_is_corrected(self, robot):
        sim = _Sim(gain=0.6)
        _wire(robot, sim)
        r = robot.rotate_rad(math.radians(120), max_attempts=6)
        assert r.ok
        assert abs(r.error_rad) <= 0.1
        assert r.attempts >= 2

    def test_constant_overshoot_is_compensated(self, robot):
        """A speed-dependent per-command overshoot larger than tol must converge.

        This is the wheel-legged field failure: every command lands ~7-8 deg past
        the request at 100% speed, so a plain residual loop oscillates around
        ~7 deg forever. The loop learns the overshoot and slows down for the
        final approach.
        """
        sim = _Sim(bias_deg_at_100=8.0)
        _wire(robot, sim)
        robot.set_speed_ratio(100)
        r = robot.rotate_rad(math.radians(30), max_attempts=4)
        assert r.ok
        assert abs(r.error_rad) <= 0.1
        assert r.attempts <= 4

    def test_multi_turn_is_split_into_safe_steps(self, robot):
        sim = _Sim()
        _wire(robot, sim)
        r = robot.rotate_rad(math.radians(540), max_attempts=6)
        assert r.ok
        assert all(angle <= 170.0 + 1e-6 for _, angle in sim.commands)
        assert math.degrees(sim.yaw) == pytest.approx(540.0, abs=6.0)

    def test_no_response_fails_with_reason(self, robot):
        sim = _Sim(gain=0.0)
        _wire(robot, sim)
        r = robot.rotate_rad(math.radians(90))
        assert not r.ok
        assert "did not rotate" in r.message

    def test_no_feedback_fails_cleanly(self, robot):
        robot._mock_stub.GetRobotState.return_value.success = False
        r = robot.rotate_rad(math.radians(90))
        assert not r.ok
        assert "no yaw feedback" in r.message
        assert math.isnan(r.target_rad)

    def test_command_failure_propagates(self, robot):
        sim = _Sim()
        _wire(robot, sim)
        robot._mock_stub.ExecuteSequence.side_effect = lambda req, *a, **k: iter(
            [_make_progress_final(False, msg="state rejected")]
        )
        r = robot.rotate_rad(math.radians(90))
        assert not r.ok
        assert "rotation command rejected" in r.message

    def test_result_str_is_readable(self, robot):
        sim = _Sim()
        _wire(robot, sim)
        text = str(robot.rotate_rad(math.radians(30)))
        assert "OK" in text and "error=" in text


class TestRotateDeg:
    def test_degree_wrapper(self, robot):
        sim = _Sim()
        _wire(robot, sim)
        r = robot.rotate_deg(90)
        assert r.ok
        assert math.degrees(r.target_rad) == pytest.approx(90.0, abs=1e-6)


class TestRotateTo:
    def test_absolute_target_shortest_path(self, robot):
        """From 170° to -170° the shortest path is +20°, not -340°."""
        sim = _Sim(start=math.radians(170.0))
        _wire(robot, sim)
        r = robot.rotate_to(math.radians(-170.0))
        assert r.ok
        assert abs(r.error_rad) <= 0.1
        total = sum(angle for _, angle in sim.commands)
        assert total < 90.0
        assert math.degrees(_wrap(sim.yaw)) == pytest.approx(-170.0, abs=6.0)


class TestGetYawRad:
    def test_returns_median(self, robot):
        yaws = [0.10, 0.11, 0.12, 0.13, 100.0]
        seq = []
        for y in yaws:
            resp = _make_robot_state_response()
            resp.robot_state.ori_body = [0.0, 0.0, y]
            seq.append(resp)
        robot._mock_stub.GetRobotState.side_effect = seq
        assert robot.get_yaw_rad(samples=5) == pytest.approx(0.12)

    def test_missing_orientation_returns_none(self, robot):
        resp = _make_robot_state_response()
        resp.robot_state.ori_body = []
        robot._mock_stub.GetRobotState.return_value = resp
        assert robot.get_yaw_rad() is None


class TestRotateBoundaries:
    """Boundary, tolerance and side-effect cases."""

    def test_zero_angle_sends_no_command(self, robot):
        robot._mock_stub.GetRobotState.side_effect = lambda *a, **k: _yaw_state(0.5)
        r = robot.rotate_rad(0.0)
        assert r.ok
        assert r.attempts == 0
        robot._mock_stub.ExecuteSequence.assert_not_called()

    def test_within_tolerance_accepts_result(self, robot):
        sim = _Sim(gain=0.95)  # 5% short: 4.5 deg (0.079 rad) residual, inside tol=0.2
        _wire(robot, sim)
        r = robot.rotate_rad(math.radians(90), tol=0.2, max_attempts=1)
        assert r.ok
        assert abs(r.error_rad) <= 0.2
        assert r.attempts == 1

    def test_max_attempts_message(self, robot):
        sim = _Sim(gain=0.1)
        _wire(robot, sim)
        r = robot.rotate_rad(math.radians(90), tol=0.05, max_attempts=2)
        assert not r.ok
        assert "not converged after 2 attempts" in r.message
        assert r.attempts == 2

    def test_speed_ratio_is_restored(self, robot):
        from conftest import _make_speed_ratio_response

        robot._mock_stub.SetSpeedRatio.side_effect = (
            lambda req: _make_speed_ratio_response(req.speed_ratio)
        )
        sim = _Sim()
        _wire(robot, sim)
        before = robot.get_speed_ratio()
        robot.rotate_rad(math.radians(45), speed_ratio=20)
        assert robot.get_speed_ratio() == before

    def test_quiet_mode_has_no_output(self, robot, capsys):
        sim = _Sim()
        _wire(robot, sim)
        robot.rotate_rad(math.radians(30), show_progress=False)
        assert capsys.readouterr().out == ""


def _wrap(angle):
    return math.atan2(math.sin(angle), math.cos(angle))
