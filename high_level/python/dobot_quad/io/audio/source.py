"""Microphone / speaker protocols."""

from __future__ import annotations

from typing import Protocol, runtime_checkable

from dobot_quad.contracts.sensor import Utterance


@runtime_checkable
class Microphone(Protocol):
    def listen(self, timeout_s: float = 5.0) -> Utterance | None: ...

    def close(self) -> None: ...


@runtime_checkable
class Speaker(Protocol):
    def play(self, pcm: bytes) -> None: ...

    def close(self) -> None: ...
