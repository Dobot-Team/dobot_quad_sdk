package com.dobot.quad.examples;

import com.dobot.quad.MotionInfo;
import com.dobot.quad.ParameterInfo;
import com.dobot.quad.Robot;

import java.util.List;

/** List the motions the robot offers in its current state. */
public final class ListMotions {

  public static void main(String[] args) {
    String address = args.length > 0 ? args[0] : "192.168.5.2:50051";
    int exitCode = 0;
    try (Robot robot = new Robot(address)) {
      List<MotionInfo> motions = robot.state().motions();
      if (motions.isEmpty()) {
        System.err.println("no motions: " + robot.lastError());
        exitCode = 1;
      } else {
        for (MotionInfo motion : motions) {
          System.out.println(motion.id() + "  " + motion.description());
          for (ParameterInfo parameter : motion.parameters()) {
            System.out.println("    " + parameter.key() + " = " + parameter.value());
          }
        }
      }
    }
    System.exit(exitCode);
  }

  private ListMotions() {
  }
}
