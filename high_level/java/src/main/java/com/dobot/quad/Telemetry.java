package com.dobot.quad;

import java.util.List;

/**
 * Robot telemetry snapshot.
 *
 * <p>{@code roll/pitch/yaw} flatten the protobuf {@code ori_body} triple; every other field maps
 * 1:1 to the wire message (lists are immutable and never {@code null}).
 */
public record Telemetry(
    String state,
    int speedRatio,
    boolean obstacleAvoidance,
    String robotType,
    List<Float> jpos,
    List<Float> jposDes,
    List<Float> jvel,
    List<Float> jvelDes,
    List<Float> jtau,
    List<Float> jtauDes,
    float roll,
    float pitch,
    float yaw,
    List<Float> posBody,
    List<Float> velBody,
    List<Float> accBody,
    List<Float> omegaBody) {

  public Telemetry {
    state = state == null ? "" : state;
    robotType = robotType == null ? "" : robotType;
    jpos = List.copyOf(jpos);
    jposDes = List.copyOf(jposDes);
    jvel = List.copyOf(jvel);
    jvelDes = List.copyOf(jvelDes);
    jtau = List.copyOf(jtau);
    jtauDes = List.copyOf(jtauDes);
    posBody = List.copyOf(posBody);
    velBody = List.copyOf(velBody);
    accBody = List.copyOf(accBody);
    omegaBody = List.copyOf(omegaBody);
  }
}
