package com.dobot.quad;

import com.google.protobuf.Message;
import grpc_comm.GrpcService;
import io.grpc.MethodDescriptor;
import io.grpc.protobuf.ProtoUtils;

/**
 * gRPC method descriptors for {@code grpc_comm.gRPCService}.
 *
 * <p>Normally these come from {@code protoc-gen-grpc-java}. That plugin is published only as an
 * x86_64 binary for {@code osx-aarch_64}, which makes the Maven build fail on Apple-silicon Macs
 * without Rosetta. Declaring the seven methods by hand keeps the build portable; the message types
 * still come from {@code protoc}, so the wire format is generated, not hand-written.
 */
final class ServiceMethods {

  static final String SERVICE_NAME = "grpc_comm.gRPCService";

  static final MethodDescriptor<GrpcService.GetMotionsRequest, GrpcService.GetMotionsResponse>
      GET_AVAILABLE_MOTIONS = unary("GetAvailableMotions",
          GrpcService.GetMotionsRequest.getDefaultInstance(),
          GrpcService.GetMotionsResponse.getDefaultInstance());

  static final MethodDescriptor<GrpcService.ExecuteSequenceRequest, GrpcService.SequenceProgress>
      EXECUTE_SEQUENCE = serverStreaming("ExecuteSequence",
          GrpcService.ExecuteSequenceRequest.getDefaultInstance(),
          GrpcService.SequenceProgress.getDefaultInstance());

  static final MethodDescriptor<GrpcService.GetRobotStateRequest, GrpcService.GetRobotStateResponse>
      GET_ROBOT_STATE = unary("GetRobotState",
          GrpcService.GetRobotStateRequest.getDefaultInstance(),
          GrpcService.GetRobotStateResponse.getDefaultInstance());

  static final MethodDescriptor<GrpcService.SetSpeedRatioRequest,
      GrpcService.SetSpeedRatioResponse> SET_SPEED_RATIO = unary("SetSpeedRatio",
          GrpcService.SetSpeedRatioRequest.getDefaultInstance(),
          GrpcService.SetSpeedRatioResponse.getDefaultInstance());

  static final MethodDescriptor<GrpcService.SetObstacleAvoidanceRequest,
      GrpcService.SetObstacleAvoidanceResponse> SET_OBSTACLE_AVOIDANCE = unary(
          "SetObstacleAvoidance",
          GrpcService.SetObstacleAvoidanceRequest.getDefaultInstance(),
          GrpcService.SetObstacleAvoidanceResponse.getDefaultInstance());

  static final MethodDescriptor<GrpcService.SetLedsRequest, GrpcService.SetLedsResponse> SET_LEDS =
      unary("SetLeds",
          GrpcService.SetLedsRequest.getDefaultInstance(),
          GrpcService.SetLedsResponse.getDefaultInstance());

  static final MethodDescriptor<GrpcService.ResetLedsRequest, GrpcService.ResetLedsResponse>
      RESET_LEDS = unary("ResetLeds",
          GrpcService.ResetLedsRequest.getDefaultInstance(),
          GrpcService.ResetLedsResponse.getDefaultInstance());

  private ServiceMethods() {
  }

  private static <ReqT extends Message, RespT extends Message>
      MethodDescriptor<ReqT, RespT> unary(String name, ReqT request, RespT response) {
    return MethodDescriptor.<ReqT, RespT>newBuilder()
        .setType(MethodDescriptor.MethodType.UNARY)
        .setFullMethodName(MethodDescriptor.generateFullMethodName(SERVICE_NAME, name))
        .setRequestMarshaller(ProtoUtils.marshaller(request))
        .setResponseMarshaller(ProtoUtils.marshaller(response))
        .build();
  }

  private static <ReqT extends Message, RespT extends Message>
      MethodDescriptor<ReqT, RespT> serverStreaming(String name, ReqT request, RespT response) {
    return MethodDescriptor.<ReqT, RespT>newBuilder()
        .setType(MethodDescriptor.MethodType.SERVER_STREAMING)
        .setFullMethodName(MethodDescriptor.generateFullMethodName(SERVICE_NAME, name))
        .setRequestMarshaller(ProtoUtils.marshaller(request))
        .setResponseMarshaller(ProtoUtils.marshaller(response))
        .build();
  }
}
