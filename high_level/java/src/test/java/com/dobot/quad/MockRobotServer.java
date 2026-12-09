package com.dobot.quad;

import grpc_comm.GrpcService;
import io.grpc.Server;
import io.grpc.ServerBuilder;
import io.grpc.ServerServiceDefinition;
import io.grpc.stub.ServerCalls;
import io.grpc.stub.StreamObserver;

import java.io.IOException;
import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

/**
 * Test-only gRPC server implementing the seven RPCs. It reproduces the parts of the robot the SDK
 * depends on: FSM state, speed ratio echo, LED acceptance and a progress stream with a final message.
 */
final class MockRobotServer implements AutoCloseable {

  private final Server server;
  private final List<GrpcService.ExecuteSequenceRequest> sequences = new CopyOnWriteArrayList<>();
  private final List<GrpcService.SetLedsRequest> ledRequests = new CopyOnWriteArrayList<>();
  private final List<GrpcService.ResetLedsRequest> resetRequests = new CopyOnWriteArrayList<>();
  private final AtomicInteger speedRatio = new AtomicInteger(50);
  private final AtomicBoolean obstacleAvoidance = new AtomicBoolean(true);
  private final AtomicBoolean failMotions = new AtomicBoolean(false);
  private volatile String currentState = "READY";
  private volatile String robotType = "miniQuad";

  MockRobotServer() throws IOException {
    ServerServiceDefinition service = ServerServiceDefinition
        .builder(ServiceMethods.SERVICE_NAME)
        .addMethod(ServiceMethods.GET_AVAILABLE_MOTIONS,
            ServerCalls.asyncUnaryCall(this::getMotions))
        .addMethod(ServiceMethods.GET_ROBOT_STATE,
            ServerCalls.asyncUnaryCall(this::getRobotState))
        .addMethod(ServiceMethods.SET_SPEED_RATIO,
            ServerCalls.asyncUnaryCall(this::setSpeedRatio))
        .addMethod(ServiceMethods.SET_OBSTACLE_AVOIDANCE,
            ServerCalls.asyncUnaryCall(this::setObstacleAvoidance))
        .addMethod(ServiceMethods.SET_LEDS, ServerCalls.asyncUnaryCall(this::setLeds))
        .addMethod(ServiceMethods.RESET_LEDS, ServerCalls.asyncUnaryCall(this::resetLeds))
        .addMethod(ServiceMethods.EXECUTE_SEQUENCE,
            ServerCalls.asyncServerStreamingCall(this::executeSequence))
        .build();
    server = ServerBuilder.forPort(0).addService(service).build().start();
  }

  int port() {
    return server.getPort();
  }

  String address() {
    return "127.0.0.1:" + port();
  }

  List<GrpcService.ExecuteSequenceRequest> sequences() {
    return sequences;
  }

  List<GrpcService.SetLedsRequest> ledRequests() {
    return ledRequests;
  }

  List<GrpcService.ResetLedsRequest> resetRequests() {
    return resetRequests;
  }

  void setState(String state) {
    currentState = state;
  }

  void setRobotType(String type) {
    robotType = type;
  }

  void setFailMotions(boolean fail) {
    failMotions.set(fail);
  }

  @Override
  public void close() {
    server.shutdownNow();
  }

  private void getMotions(GrpcService.GetMotionsRequest request,
                          StreamObserver<GrpcService.GetMotionsResponse> observer) {
    observer.onNext(GrpcService.GetMotionsResponse.newBuilder()
        .setSuccess(true)
        .addMotions(GrpcService.Motion.newBuilder()
            .setMotionId("walk")
            .addParameters(GrpcService.Parameter.newBuilder()
                .setKey("gait").setStringValue("walk")))
        .putDescriptions("walk", "walk forward")
        .build());
    observer.onCompleted();
  }

  private void getRobotState(GrpcService.GetRobotStateRequest request,
                             StreamObserver<GrpcService.GetRobotStateResponse> observer) {
    observer.onNext(GrpcService.GetRobotStateResponse.newBuilder()
        .setSuccess(true)
        .setCurrentState(currentState)
        .setCurrentSpeedRatio(speedRatio.get())
        .setObstacleAvoidanceEnabled(obstacleAvoidance.get())
        .setRobotType(robotType)
        .setRobotState(GrpcService.RobotState.newBuilder()
            .addJposLeg(0.1f).addJposLeg(0.2f)
            .addOriBody(0.01f).addOriBody(0.02f).addOriBody(0.03f)
            .addPosBody(1.0f).addPosBody(2.0f).addPosBody(3.0f))
        .build());
    observer.onCompleted();
  }

  private void setSpeedRatio(GrpcService.SetSpeedRatioRequest request,
                             StreamObserver<GrpcService.SetSpeedRatioResponse> observer) {
    int ratio = request.getSpeedRatio() == 0 ? speedRatio.get() : request.getSpeedRatio();
    speedRatio.set(ratio);
    observer.onNext(GrpcService.SetSpeedRatioResponse.newBuilder()
        .setSuccess(true).setCurrentSpeedRatio(ratio).build());
    observer.onCompleted();
  }

  private void setObstacleAvoidance(GrpcService.SetObstacleAvoidanceRequest request,
                                    StreamObserver<GrpcService.SetObstacleAvoidanceResponse> observer) {
    obstacleAvoidance.set(request.getEnable());
    observer.onNext(GrpcService.SetObstacleAvoidanceResponse.newBuilder()
        .setSuccess(true).setCurrentEnabled(request.getEnable()).build());
    observer.onCompleted();
  }

  private void setLeds(GrpcService.SetLedsRequest request,
                       StreamObserver<GrpcService.SetLedsResponse> observer) {
    ledRequests.add(request);
    observer.onNext(GrpcService.SetLedsResponse.newBuilder().setAccepted(true).build());
    observer.onCompleted();
  }

  private void resetLeds(GrpcService.ResetLedsRequest request,
                         StreamObserver<GrpcService.ResetLedsResponse> observer) {
    resetRequests.add(request);
    observer.onNext(GrpcService.ResetLedsResponse.newBuilder().setAccepted(true).build());
    observer.onCompleted();
  }

  private void executeSequence(GrpcService.ExecuteSequenceRequest request,
                               StreamObserver<GrpcService.SequenceProgress> observer) {
    sequences.add(request);
    int total = request.getSequence().getMotionsCount();
    boolean success = !failMotions.get();
    if (total == 0) {
      observer.onNext(GrpcService.SequenceProgress.newBuilder()
          .setCurrentIndex(0).setTotalMotions(0).setIsFinal(true)
          .setSuccess(success).setMessage(success ? "" : "rejected").build());
    }
    for (int i = 0; i < total; i++) {
      observer.onNext(GrpcService.SequenceProgress.newBuilder()
          .setCurrentIndex(i)
          .setTotalMotions(total)
          .setCurrentMotionId(request.getSequence().getMotions(i).getMotionId())
          .setCurrentState(currentState)
          .setIsFinal(i == total - 1)
          .setSuccess(success)
          .setMessage(success ? "" : "rejected")
          .build());
    }
    observer.onCompleted();
  }
}
