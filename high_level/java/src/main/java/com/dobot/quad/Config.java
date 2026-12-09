package com.dobot.quad;

import grpc_comm.GrpcService;

/** Read/write robot configuration: speed ratio and obstacle avoidance. */
public final class Config {

  private final Transport transport;

  Config(Transport transport) {
    this.transport = transport;
  }

  /** Current speed ratio read back from the robot (fresh call, not a local cache). */
  public int speedRatio() {
    return transport.state().getCurrentSpeedRatio();
  }

  public boolean setSpeedRatio(int ratio) {
    return transport.setSpeedRatio(Requests.clampRatio(ratio), true).getSuccess();
  }

  public boolean obstacleAvoidance() {
    return transport.state().getObstacleAvoidanceEnabled();
  }

  public boolean setObstacleAvoidance(boolean enable) {
    return transport.setObstacleAvoidance(enable).getSuccess();
  }
}
