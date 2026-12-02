"""Stable, I/O-free contracts shared by io / motion / arbiter.

Nothing in this package imports the rest of the SDK: that is what keeps the
dependency graph acyclic and makes the modules independently testable.
"""

from __future__ import annotations

from dobot_quad.contracts.command import (
    CommandKind,
    Decision,
    DecisionResult,
    MotionCommand,
    PRIORITY,
    ParamValue,
    Params,
    Source,
    TaskInfo,
    TaskState,
)
from dobot_quad.contracts.errors import ErrorCode, SdkError
from dobot_quad.contracts.sensor import (
    CameraId,
    Frame,
    ObstacleState,
    SafetyState,
    Utterance,
)
from dobot_quad.contracts.skill import SkillDescriptor, SkillState, SkillTask
from dobot_quad.contracts.state import (
    Battery,
    HealthState,
    Imu,
    Joints,
    RobotState,
    StateHealth,
)
from dobot_quad.contracts.trajectory import Trajectory, Waypoint
from dobot_quad.contracts.version import CONTRACT_VERSION

__all__ = [
    "CONTRACT_VERSION",
    "Battery",
    "CameraId",
    "CommandKind",
    "Decision",
    "DecisionResult",
    "ErrorCode",
    "Frame",
    "HealthState",
    "Imu",
    "Joints",
    "MotionCommand",
    "ObstacleState",
    "PRIORITY",
    "ParamValue",
    "Params",
    "RobotState",
    "SafetyState",
    "SdkError",
    "SkillDescriptor",
    "SkillState",
    "SkillTask",
    "Source",
    "StateHealth",
    "TaskInfo",
    "TaskState",
    "Trajectory",
    "Utterance",
    "Waypoint",
]
