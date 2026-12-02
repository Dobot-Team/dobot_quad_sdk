"""Single-owner motion lease.

Today there is one transport backend (gRPC action), but the lease keeps a
future RL/shared-memory backend from fighting with it.
"""

from __future__ import annotations

import uuid
from dataclasses import dataclass


@dataclass
class MotionLease:
    owner: str | None = None
    lease_id: str | None = None
    expires_ns: int = 0

    def acquire(self, owner: str, ttl_s: float, now_ns: int) -> str:
        self.owner = owner
        self.lease_id = uuid.uuid4().hex
        self.expires_ns = now_ns + int(ttl_s * 1_000_000_000)
        return self.lease_id

    def renew(self, lease_id: str, ttl_s: float, now_ns: int) -> bool:
        if lease_id != self.lease_id or self.expired(now_ns):
            return False
        self.expires_ns = now_ns + int(ttl_s * 1_000_000_000)
        return True

    def release(self, lease_id: str) -> bool:
        if lease_id != self.lease_id:
            return False
        self.owner = None
        self.lease_id = None
        self.expires_ns = 0
        return True

    def expired(self, now_ns: int) -> bool:
        return self.lease_id is None or now_ns >= self.expires_ns

    def valid(self, lease_id: str | None, now_ns: int) -> bool:
        return lease_id is not None and lease_id == self.lease_id and not self.expired(now_ns)
