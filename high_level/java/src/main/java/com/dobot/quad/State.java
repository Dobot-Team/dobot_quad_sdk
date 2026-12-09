package com.dobot.quad;

import grpc_comm.GrpcService;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;

/** Query side: available motions, current FSM state, telemetry. */
public final class State {

  private final Transport transport;

  State(Transport transport) {
    this.transport = transport;
  }

  /** Available motions for the current state, with their parameters as strings. */
  public List<MotionInfo> motions() {
    GrpcService.GetMotionsResponse response = transport.motions();
    List<MotionInfo> result = new ArrayList<>();
    if (!response.getSuccess()) {
      return result;
    }
    for (GrpcService.Motion motion : response.getMotionsList()) {
      List<ParameterInfo> parameters = new ArrayList<>();
      for (GrpcService.Parameter parameter : motion.getParametersList()) {
        parameters.add(new ParameterInfo(parameter.getKey(), valueToString(parameter)));
      }
      String description = "";
      for (Map.Entry<String, String> entry : response.getDescriptionsMap().entrySet()) {
        if (entry.getKey().equals(motion.getMotionId())) {
          description = entry.getValue();
        }
      }
      result.add(new MotionInfo(motion.getMotionId(), description, parameters));
    }
    return result;
  }

  private static String valueToString(GrpcService.Parameter parameter) {
    return switch (parameter.getValueCase()) {
      case FLOAT_VALUE -> Float.toString(parameter.getFloatValue());
      case INT_VALUE -> Integer.toString(parameter.getIntValue());
      case BOOL_VALUE -> Boolean.toString(parameter.getBoolValue());
      case STRING_VALUE -> '"' + parameter.getStringValue() + '"';
      default -> "(unset)";
    };
  }

  /** Current FSM state name, e.g. {@code READY} or {@code PASSIVE}; empty on failure. */
  public String name() {
    GrpcService.GetRobotStateResponse response = transport.state();
    return response.getSuccess() ? response.getCurrentState() : "";
  }

  public String robotType() {
    GrpcService.GetRobotStateResponse response = transport.state();
    return response.getSuccess() ? response.getRobotType() : "";
  }

  public boolean isQuad() {
    return "miniQuad".equals(robotType());
  }

  public boolean isQuadWheel() {
    return "miniQuadW".equals(robotType());
  }

  /** Full telemetry snapshot; empty lists and zero values when the call fails. */
  public Telemetry telemetry() {
    GrpcService.GetRobotStateResponse response = transport.state();
    GrpcService.RobotState source = response.getRobotState();
    return new Telemetry(
        response.getCurrentState(),
        response.getCurrentSpeedRatio(),
        response.getObstacleAvoidanceEnabled(),
        response.getRobotType(),
        source.getJposLegList(),
        source.getJposLegDesList(),
        source.getJvelLegList(),
        source.getJvelLegDesList(),
        source.getJtauLegList(),
        source.getJtauLegDesList(),
        axis(source.getOriBodyList(), 0),
        axis(source.getOriBodyList(), 1),
        axis(source.getOriBodyList(), 2),
        source.getPosBodyList(),
        source.getVelBodyList(),
        source.getAccBodyList(),
        source.getOmegaBodyList());
  }

  private static float axis(List<Float> values, int index) {
    return values.size() > index ? values.get(index) : 0.0f;
  }
}
