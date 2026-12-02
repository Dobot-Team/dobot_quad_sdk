"""Leg LED control.

The actual color presets live in ``RobotClient``; this facade keeps the IO
surface small and lets applications inject a fake.
"""

from __future__ import annotations

from typing import Any


class LedControl:
    def __init__(self, client: Any) -> None:
        self._client = client

    def set_leg(self, leg: Any, r: int, g: int, b: int, brightness: int = -1) -> bool:
        return bool(self._client.set_leg_rgb(leg, r, g, b, brightness))

    def set_all(self, color: Any, brightness: int = 255) -> bool:
        return bool(self._client.set_all_legs_color(color, brightness))

    def off(self) -> bool:
        return bool(self._client.reset_legs())
