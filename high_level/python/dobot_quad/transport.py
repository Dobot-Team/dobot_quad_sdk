"""gRPC transport: channel + generated stub, no robot domain logic."""
from __future__ import annotations

import grpc

from dobot_quad.proto import grpc_service_pb2_grpc as pb_grpc


class Transport:
    def __init__(self, addr: str = "192.168.5.2:50051") -> None:
        self.addr = addr
        self.channel = grpc.insecure_channel(addr)
        self.stub = pb_grpc.gRPCServiceStub(self.channel)
        self.host = str(addr).rsplit(":", 1)[0].strip("[]")

    def wait_ready(self, timeout: float = 3.0) -> bool:
        """Return False quickly for a wrong IP/port instead of hanging on RPCs."""
        try:
            grpc.channel_ready_future(self.channel).result(timeout=timeout)
            return True
        except (grpc.FutureTimeoutError, grpc.RpcError):
            return False

    def close(self) -> None:
        self.channel.close()
