package com.dobot.quad.examples;

import com.dobot.quad.Robot;
import com.dobot.quad.Telemetry;

/** Print the FSM state and the main telemetry fields. */
public final class CurrentState {

  public static void main(String[] args) {
    String address = args.length > 0 ? args[0] : "192.168.5.2:50051";
    int exitCode = 0;
    try (Robot robot = new Robot(address)) {
      String state = robot.state().name();
      if (state.isEmpty()) {
        System.err.println("not connected: " + robot.lastError());
        exitCode = 1;
      } else {
        Telemetry telemetry = robot.state().telemetry();
        System.out.println("state      : " + state);
        System.out.println("robot type : " + telemetry.robotType());
        System.out.println("speed ratio: " + telemetry.speedRatio());
        System.out.printf("rpy        : roll=%.3f pitch=%.3f yaw=%.3f%n",
            telemetry.roll(), telemetry.pitch(), telemetry.yaw());
        System.out.println("joint pos  : " + telemetry.jpos());
      }
    }
    System.exit(exitCode);
  }

  private CurrentState() {
  }
}
