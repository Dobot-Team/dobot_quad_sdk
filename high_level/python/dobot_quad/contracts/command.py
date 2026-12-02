"""Motion commands, priorities and decisions.

All fields are immutable and carry SI units.  A command is data only: the
arity / semantics of ``action`` and ``params`` are interpreted by
``dobot_quad.motion``.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from enum import Enum
from typing import Any, Iterable, Iterator, Mapping

ParamValue = float | int | str | bool
Params = tuple[tuple[str, ParamValue], ...]


class Source(str, Enum):
    ESTOP = "estop"
    SAFETY = "safety"
    SKILL = "skill"
    VOICE = "voice"
    DEMO = "demo"
    APP = "app"


class CommandKind(str, Enum):
    ACTION = "action"
    VELOCITY = "velocity"
    MODE = "mode"
    STOP = "stop"


#: Higher wins.  Kept in one place so arbiter and apps cannot disagree.
PRIORITY: dict[Source, int] = {
    Source.ESTOP: 100,
    Source.SAFETY: 80,
    Source.SKILL: 60,
    Source.VOICE: 40,
    Source.DEMO: 20,
    Source.APP: 50,
}


class Decision(str, Enum):
    ACCEPTED = "accepted"
    REJECTED = "rejected"
    PREEMPTED = "preempted"
    QUEUED = "queued"


class TaskState(str, Enum):
    PENDING = "pending"
    RUNNING = "running"
    SUCCEEDED = "succeeded"
    FAILED = "failed"
    CANCELLED = "cancelled"
    PREEMPTED = "preempted"


def _freeze_params(params: Mapping[str, ParamValue] | Iterable[tuple[str, ParamValue]]) -> Params:
    if isinstance(params, Mapping):
        items = params.items()
    else:
        items = params
    frozen: list[tuple[str, ParamValue]] = []
    for key, value in items:
        if not isinstance(key, str) or not key:
            raise ValueError("param key must be a non-empty string")
        if not isinstance(value, (bool, int, float, str)):
            raise TypeError(f"unsupported param type for {key!r}: {type(value)!r}")
        frozen.append((key, value))
    return tuple(frozen)


@dataclass(frozen=True, slots=True)
class MotionCommand:
    id: str
    source: Source
    kind: CommandKind
    action: str
    params: Params = field(default_factory=tuple)
    ttl_ms: int = 30_000
    require_safety: bool = True
    lease_id: str | None = None
    created_ns: int = 0

    def __post_init__(self) -> None:
        if not self.id:
            raise ValueError("command id must not be empty")
        if self.ttl_ms < 0:
            raise ValueError("ttl_ms must be >= 0")
        object.__setattr__(self, "params", _freeze_params(self.params))

    @property
    def priority(self) -> int:
        return PRIORITY[self.source]

    def param(self, key: str, default: ParamValue | None = None) -> ParamValue | None:
        for k, v in self.params:
            if k == key:
                return v
        return default

    def iter_params(self) -> Iterator[tuple[str, ParamValue]]:
        return iter(self.params)

    def to_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "source": self.source.value,
            "kind": self.kind.value,
            "action": self.action,
            "params": dict(self.params),
            "ttl_ms": self.ttl_ms,
            "require_safety": self.require_safety,
            "lease_id": self.lease_id,
            "created_ns": self.created_ns,
        }


@dataclass(frozen=True, slots=True)
class DecisionResult:
    decision: Decision
    reason: str
    task_id: str | None = None
    priority: int = 0

    @property
    def accepted(self) -> bool:
        return self.decision in (Decision.ACCEPTED, Decision.PREEMPTED, Decision.QUEUED)


@dataclass(frozen=True, slots=True)
class TaskInfo:
    task_id: str
    state: TaskState
    message: str = ""
    updated_ns: int = 0

    @property
    def terminal(self) -> bool:
        return self.state in (
            TaskState.SUCCEEDED,
            TaskState.FAILED,
            TaskState.CANCELLED,
            TaskState.PREEMPTED,
        )

