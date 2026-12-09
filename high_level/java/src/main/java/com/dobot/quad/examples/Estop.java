package com.dobot.quad.examples;

import com.dobot.quad.Robot;

/** Software e-stop (PASSIVE), then back to READY. Not a hardware e-stop. */
public final class Estop {

  public static void main(String[] args) {
    String address = args.length > 0 ? args[0] : "192.168.5.2:50051";
    int exitCode = 0;
    try (Robot robot = new Robot(address)) {
      if (!robot.estop()) {
        System.err.println("estop failed: " + robot.lastError());
        exitCode = 1;
      } else {
        System.out.println("PASSIVE");
        if (!robot.clearEstop()) {
          System.err.println("clear_estop failed: " + robot.lastError());
          exitCode = 1;
        } else {
          System.out.println("READY");
        }
      }
    }
    System.exit(exitCode);
  }

  private Estop() {
  }
}
