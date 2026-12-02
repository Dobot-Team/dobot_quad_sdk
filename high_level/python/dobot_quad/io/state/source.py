"""State source protocol: latest-value + history + downsampled subscription."""

from __future__ import annotations

from typing import Callable, Protocol, Sequence, runtime_checkable

from dobot_quad.contracts.state import RobotState, StateHealth

StateCallback = Callable[[RobotState], None]


class Subscription(Protocol):
    def close(self) -> None: ...


@runtime_checkable
class StateSource(Protocol):
    """Read-only state feed (DDS, gRPC or a fake in tests)."""

    def latest(self) -> RobotState | None: ...

    def history(self, n: int) -> Sequence[RobotState]: ...

    def subscribe(self, hz: float, callback: StateCallback) -> Subscription: ...

    def health(self) -> StateHealth: ...

    def close(self) -> None: ...
