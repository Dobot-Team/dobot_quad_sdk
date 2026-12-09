package com.dobot.quad.examples;

import com.dobot.quad.Color;
import com.dobot.quad.Leg;
import com.dobot.quad.Robot;

/** Paint the four leg lights, then restore the robot's built-in lighting. */
public final class LedDemo {

  public static void main(String[] args) throws InterruptedException {
    String address = args.length > 0 ? args[0] : "192.168.5.2:50051";
    int exitCode = 0;
    try (Robot robot = new Robot(address)) {
      boolean ok = robot.led().setLeg(Leg.FL, Color.RED)
          && robot.led().setLeg(Leg.FR, Color.GREEN)
          && robot.led().setLeg(Leg.RL, Color.BLUE)
          && robot.led().setLeg(Leg.RR, Color.WHITE);
      if (!ok) {
        System.err.println("LED rejected: " + robot.lastError());
        exitCode = 1;
      } else {
        Thread.sleep(2_000);
        robot.led().reset();
      }
    }
    System.exit(exitCode);
  }

  private LedDemo() {
  }
}
