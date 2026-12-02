"""Error codes shared by IO / Motion / Arbiter."""

from __future__ import annotations

from enum import IntEnum
from typing import Any


class ErrorCode(IntEnum):
    OK = 0
    INVALID_ARGUMENT = 1
    NOT_READY = 2
    TIMEOUT = 3
    REJECTED = 4
    PREEMPTED = 5
    CANCELLED = 6
    STALE = 7
    UNAVAILABLE = 8
    INTERNAL = 9


class SdkError(Exception):
    """Base error carrying a machine-readable code and optional detail."""

    def __init__(self, code: ErrorCode, message: str, detail: Any = None) -> None:
        super().__init__(message)
        self.code = code
        self.message = message
        self.detail = detail

    def __str__(self) -> str:  # pragma: no cover - trivial
        if self.detail is None:
            return f"[{self.code.name}] {self.message}"
        return f"[{self.code.name}] {self.message} ({self.detail!r})"
