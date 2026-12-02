"""Stable SDK error codes shared by all client domains."""
from __future__ import annotations

from dataclasses import dataclass
from enum import Enum


class ErrorCode(str, Enum):
    OK = "OK"
    INVALID_ARGUMENT = "INVALID_ARGUMENT"
    NOT_CONNECTED = "NOT_CONNECTED"
    TIMEOUT = "TIMEOUT"
    RPC_FAILED = "RPC_FAILED"
    STATE_NOT_READY = "STATE_NOT_READY"
    MOTION_REJECTED = "MOTION_REJECTED"
    MOTION_FAILED = "MOTION_FAILED"
    UNSUPPORTED = "UNSUPPORTED"
    VIDEO_UNAVAILABLE = "VIDEO_UNAVAILABLE"
    INTERNAL = "INTERNAL"


@dataclass(frozen=True, slots=True)
class Error:
    code: ErrorCode = ErrorCode.OK
    message: str = ""
    rpc_status: str = ""
    motion_id: str = ""
    robot_state: str = ""

    @property
    def ok(self) -> bool:
        return self.code is ErrorCode.OK
