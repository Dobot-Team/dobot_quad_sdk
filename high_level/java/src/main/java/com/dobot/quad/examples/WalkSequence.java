package com.dobot.quad.examples;

import com.dobot.quad.Progress;
import com.dobot.quad.Robot;

/**
 * ready -> walk forward 0.2 m -> stand down, with progress printed as it arrives.
 *
 * <p>Keep the hardware e-stop within reach; this SDK has no safety arbiter.
 */
public final class WalkSequence {

  public static void main(String[] args) {
    String address = args.length > 0 ? args[0] : "192.168.5.2:50051";
    int exitCode = 0;
    try (Robot robot = new Robot(address)) {
      // robot.enableSafetyReady();  // opt-in: also moves to READY on a normal JVM exit
      robot.onProgress((Progress progress) -> System.out.println("  " + progress));

      if (!robot.config().setSpeedRatio(10)) {
        System.err.println("cannot set speed ratio: " + robot.lastError());
        exitCode = 1;
      } else {
        boolean ok = robot.motion().ready()
            && robot.motion().walkForward(0.2f)
            && robot.motion().standDown();
        if (!ok) {
          System.err.println("motion failed: " + robot.lastError());
          exitCode = 1;
        }
      }
    }
    System.exit(exitCode);
  }

  private WalkSequence() {
  }
}
