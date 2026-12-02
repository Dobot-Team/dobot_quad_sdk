"""Skill task contracts shared with the Orin skill process.

The SDK only consumes ``Trajectory``; these types describe lifecycle and
discovery for the skill side (and for the optional task gateway).
"""

from __future__ import annotations

from dataclasses import dataclass
from enum import Enum


class SkillState(str, Enum):
    PENDING = "pending"
    RUNNING = "running"
    SUCCEEDED = "succeeded"
    FAILED = "failed"
    CANCELLED = "cancelled"


@dataclass(frozen=True, slots=True)
class SkillDescriptor:
    name: str
    kind: str
    params_schema: str = "{}"
    est_duration_s: float = 0.0
    tags: tuple[str, ...] = ()


@dataclass(frozen=True, slots=True)
class SkillTask:
    task_id: str
    skill: str
    instruction: str
    state: SkillState = SkillState.PENDING
    progress: float = 0.0
    detail: str = ""
    stamp_ns: int = 0
