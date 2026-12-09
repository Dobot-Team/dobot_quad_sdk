package com.dobot.quad;

import grpc_comm.GrpcService;
import io.grpc.CallOptions;
import io.grpc.ConnectivityState;
import io.grpc.ManagedChannel;
import io.grpc.ManagedChannelBuilder;
import io.grpc.MethodDescriptor;
import io.grpc.Status;
import io.grpc.StatusRuntimeException;
import io.grpc.stub.ClientCalls;

import java.util.Iterator;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.Consumer;

/**
 * Internal gRPC transport: channel + calls + last error. Not part of the public API.
 *
 * <p>Mirrors {@code client/src/transport.cc}: 3 s connect check before every call, 10 s unary
 * deadline, 600 s motion-stream deadline, and the same mapping from gRPC status to
 * {@link ErrorCode}.
 */
final class Transport implements AutoCloseable {

  private static final long CONNECT_TIMEOUT_MS = 3_000;
  private static final long RPC_TIMEOUT_SECONDS = 10;
  private static final long STREAM_TIMEOUT_SECONDS = 600;

  private final String address;
  private final String host;
  private final ManagedChannel channel;
  private final AtomicReference<Error> lastError = new AtomicReference<>(Error.OK);
  private final AtomicBoolean connectivityReported = new AtomicBoolean(false);

  Transport(String address) {
    if (address == null || address.isBlank()) {
      throw new IllegalArgumentException("robot address must not be empty, e.g. 192.168.5.2:50051");
    }
    this.address = address.trim();
    this.host = hostOf(this.address);
    this.channel = ManagedChannelBuilder.forTarget(this.address).usePlaintext().build();
  }

  /** {@code 192.168.5.2:50051 -> 192.168.5.2}, {@code [::1]:50051 -> ::1}. */
  static String hostOf(String address) {
    if (address.startsWith("[")) {
      int end = address.indexOf(']');
      return end > 1 ? address.substring(1, end) : address;
    }
    int colon = address.lastIndexOf(':');
    return colon < 0 ? address : address.substring(0, colon);
  }

  String host() {
    return host;
  }

  Error lastError() {
    return lastError.get();
  }

  void setError(ErrorCode code, String message) {
    lastError.set(new Error(code, message, "", "", ""));
  }

  void setError(ErrorCode code, String message, String rpcStatus) {
    lastError.set(new Error(code, message, rpcStatus, "", ""));
  }

  private static ErrorCode codeForStatus(Status status) {
    return switch (status.getCode()) {
      case DEADLINE_EXCEEDED -> ErrorCode.TIMEOUT;
      case UNAVAILABLE -> ErrorCode.NOT_CONNECTED;
      default -> ErrorCode.RPC_FAILED;
    };
  }

  private static CallOptions options(long timeoutSeconds) {
    return CallOptions.DEFAULT.withDeadlineAfter(timeoutSeconds, TimeUnit.SECONDS);
  }

  private <ReqT, RespT> RespT unary(MethodDescriptor<ReqT, RespT> method, ReqT request) {
    return ClientCalls.blockingUnaryCall(channel, method, options(RPC_TIMEOUT_SECONDS), request);
  }

  private <ReqT, RespT> Iterator<RespT> serverStreaming(MethodDescriptor<ReqT, RespT> method,
                                                        ReqT request) {
    return ClientCalls.blockingServerStreamingCall(channel, method,
        options(STREAM_TIMEOUT_SECONDS), request);
  }

  /** Wrong IP/port must fail in ~3 s, not after the 600 s motion deadline. */
  boolean waitConnected(boolean updateError) {
    long deadline = System.nanoTime() + TimeUnit.MILLISECONDS.toNanos(CONNECT_TIMEOUT_MS);
    while (System.nanoTime() < deadline) {
      ConnectivityState state = channel.getState(true);
      if (state == ConnectivityState.READY) {
        connectivityReported.set(false);
        return true;
      }
      if (state == ConnectivityState.SHUTDOWN) {
        break;
      }
      try {
        Thread.sleep(50);
      } catch (InterruptedException interrupted) {
        Thread.currentThread().interrupt();
        break;
      }
    }
    if (updateError) {
      setError(ErrorCode.NOT_CONNECTED, "not connected to robot at " + address);
    }
    if (connectivityReported.compareAndSet(false, true)) {
      System.err.println("Not connected to robot at " + address + " (3s timeout)");
    }
    return false;
  }

  boolean execute(GrpcService.ExecuteSequenceRequest request, Consumer<Progress> onProgress) {
    if (!waitConnected(true)) {
      return false;
    }
    Iterator<GrpcService.SequenceProgress> stream;
    try {
      stream = serverStreaming(ServiceMethods.EXECUTE_SEQUENCE, request);
    } catch (StatusRuntimeException error) {
      setError(codeForStatus(error.getStatus()), error.getStatus().getDescription(),
          error.getStatus().getCode().name());
      return false;
    }

    boolean sawFinal = false;
    boolean success = false;
    try {
      while (stream.hasNext()) {
        GrpcService.SequenceProgress update = stream.next();
        if (onProgress != null) {
          onProgress.accept(new Progress(update.getCurrentIndex(), update.getTotalMotions(),
              update.getCurrentMotionId(), update.getCurrentState(), update.getIsFinal(),
              update.getSuccess(), update.getMessage()));
        }
        if (update.getIsFinal()) {
          sawFinal = true;
          success = update.getSuccess();
          lastError.set(new Error(success ? ErrorCode.OK : ErrorCode.MOTION_FAILED,
              success ? "" : update.getMessage(), "", update.getCurrentMotionId(),
              update.getCurrentState()));
        }
      }
    } catch (StatusRuntimeException error) {
      setError(codeForStatus(error.getStatus()), error.getStatus().getDescription(),
          error.getStatus().getCode().name());
      return false;
    }

    if (!sawFinal) {
      setError(ErrorCode.RPC_FAILED, "motion stream ended without a final progress");
      return false;
    }
    if (!success) {
      Error current = lastError.get();
      if (current.motionId().isEmpty()) {
        lastError.set(new Error(ErrorCode.MOTION_FAILED, current.message(), current.rpcStatus(),
            request.getSequence().getSequenceName(), current.robotState()));
      }
      return false;
    }
    setError(ErrorCode.OK, "");
    return true;
  }

  GrpcService.GetMotionsResponse motions() {
    if (!waitConnected(true)) {
      return GrpcService.GetMotionsResponse.newBuilder()
          .setSuccess(false).setMessage("not connected").build();
    }
    try {
      GrpcService.GetMotionsResponse response = unary(ServiceMethods.GET_AVAILABLE_MOTIONS,
          GrpcService.GetMotionsRequest.getDefaultInstance());
      setError(ErrorCode.OK, "");
      return response;
    } catch (StatusRuntimeException error) {
      setError(codeForStatus(error.getStatus()), error.getStatus().getDescription(),
          error.getStatus().getCode().name());
      return GrpcService.GetMotionsResponse.newBuilder()
          .setSuccess(false)
          .setMessage(String.valueOf(error.getStatus().getDescription()))
          .build();
    }
  }

  GrpcService.GetRobotStateResponse state() {
    if (!waitConnected(true)) {
      return GrpcService.GetRobotStateResponse.newBuilder()
          .setSuccess(false).setMessage("not connected").build();
    }
    try {
      GrpcService.GetRobotStateResponse response = unary(ServiceMethods.GET_ROBOT_STATE,
          GrpcService.GetRobotStateRequest.getDefaultInstance());
      setError(ErrorCode.OK, "");
      return response;
    } catch (StatusRuntimeException error) {
      setError(codeForStatus(error.getStatus()), error.getStatus().getDescription(),
          error.getStatus().getCode().name());
      return GrpcService.GetRobotStateResponse.newBuilder()
          .setSuccess(false)
          .setMessage(String.valueOf(error.getStatus().getDescription()))
          .build();
    }
  }

  GrpcService.SetSpeedRatioResponse setSpeedRatio(int ratio, boolean updateError) {
    if (!waitConnected(updateError)) {
      return GrpcService.SetSpeedRatioResponse.newBuilder()
          .setSuccess(false).setMessage("not connected").build();
    }
    try {
      GrpcService.SetSpeedRatioResponse response = unary(ServiceMethods.SET_SPEED_RATIO,
          GrpcService.SetSpeedRatioRequest.newBuilder().setSpeedRatio(ratio).build());
      if (updateError) {
        setError(ErrorCode.OK, "");
      }
      return response;
    } catch (StatusRuntimeException error) {
      if (updateError) {
        setError(codeForStatus(error.getStatus()), error.getStatus().getDescription(),
            error.getStatus().getCode().name());
      }
      return GrpcService.SetSpeedRatioResponse.newBuilder()
          .setSuccess(false)
          .setMessage(String.valueOf(error.getStatus().getDescription()))
          .build();
    }
  }

  GrpcService.SetObstacleAvoidanceResponse setObstacleAvoidance(boolean enable) {
    if (!waitConnected(true)) {
      return GrpcService.SetObstacleAvoidanceResponse.newBuilder()
          .setSuccess(false).setMessage("not connected").build();
    }
    try {
      GrpcService.SetObstacleAvoidanceResponse response = unary(
          ServiceMethods.SET_OBSTACLE_AVOIDANCE,
          GrpcService.SetObstacleAvoidanceRequest.newBuilder().setEnable(enable).build());
      setError(ErrorCode.OK, "");
      return response;
    } catch (StatusRuntimeException error) {
      setError(codeForStatus(error.getStatus()), error.getStatus().getDescription(),
          error.getStatus().getCode().name());
      return GrpcService.SetObstacleAvoidanceResponse.newBuilder()
          .setSuccess(false)
          .setMessage(String.valueOf(error.getStatus().getDescription()))
          .build();
    }
  }

  boolean setLeds(GrpcService.SetLedsRequest request) {
    if (!waitConnected(true)) {
      return false;
    }
    try {
      GrpcService.SetLedsResponse response = unary(ServiceMethods.SET_LEDS, request);
      if (!response.getAccepted()) {
        setError(ErrorCode.RPC_FAILED, response.getMessage());
        return false;
      }
      setError(ErrorCode.OK, "");
      return true;
    } catch (StatusRuntimeException error) {
      setError(codeForStatus(error.getStatus()), error.getStatus().getDescription(),
          error.getStatus().getCode().name());
      return false;
    }
  }

  boolean resetLeds(GrpcService.ResetLedsRequest request) {
    if (!waitConnected(true)) {
      return false;
    }
    try {
      GrpcService.ResetLedsResponse response = unary(ServiceMethods.RESET_LEDS, request);
      if (!response.getAccepted()) {
        setError(ErrorCode.RPC_FAILED, response.getMessage());
        return false;
      }
      setError(ErrorCode.OK, "");
      return true;
    } catch (StatusRuntimeException error) {
      setError(codeForStatus(error.getStatus()), error.getStatus().getDescription(),
          error.getStatus().getCode().name());
      return false;
    }
  }

  @Override
  public void close() {
    channel.shutdownNow();
  }
}
