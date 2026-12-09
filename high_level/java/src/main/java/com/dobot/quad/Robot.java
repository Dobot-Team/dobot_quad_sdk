package com.dobot.quad;

import java.util.function.Consumer;

/**
 * Unified public robot facade: one {@code Robot}, one State/Motion/Config/Led/Video set.
 *
 * <pre>{@code
 * try (Robot robot = new Robot("192.168.5.2:50051")) {
 *   robot.config().setSpeedRatio(10);
 *   robot.motion().walkForward(0.2f);
 * }
 * }</pre>
 *
 * <p>One thread at a time: the client is not thread-safe, same as the C++/Python SDKs.
 */
public final class Robot implements AutoCloseable {

  private final Transport transport;
  private final State state;
  private final Motion motion;
  private final Config config;
  private final Led led;
  private final Video video;

  public Robot(String address) {
    this.transport = new Transport(address);
    this.state = new State(transport);
    this.motion = new Motion(transport);
    this.config = new Config(transport);
    this.led = new Led(transport);
    this.video = new Video(transport.host());
  }

  /** Software emergency stop: one passive call moves the robot to PASSIVE. Not a hardware e-stop. */
  public boolean estop() {
    return motion.passive();
  }

  /** Leaves PASSIVE and returns to READY. Only valid while the robot is in PASSIVE. */
  public boolean clearEstop() {
    if (!"PASSIVE".equals(state.name())) {
      return false;
    }
    return motion.passive();
  }

  /** Last operation error; valid after any boolean-returning call returned {@code false}. */
  public Error lastError() {
    return transport.lastError();
  }

  public State state() {
    return state;
  }

  public Motion motion() {
    return motion;
  }

  public Config config() {
    return config;
  }

  public Led led() {
    return led;
  }

  public Video video() {
    return video;
  }

  /** Called for every motion progress update, on the thread that started the motion. */
  public void onProgress(Consumer<Progress> callback) {
    motion.setProgressCallback(callback);
  }

  /**
   * Adds a JVM shutdown hook that returns the robot to READY.
   *
   * <p>Java cannot intercept SIGINT the way the C++ client does; this runs on normal shutdown and
   * on Ctrl+C, but not on {@code kill -9}.
   */
  public void enableSafetyReady() {
    Runtime.getRuntime().addShutdownHook(new Thread(() -> {
      try {
        motion.ready();
      } catch (RuntimeException ignored) {
        // The robot may already be gone.
      }
    }, "dobot-quad-safety-ready"));
  }

  @Override
  public void close() {
    try {
      video.closeAll();
    } finally {
      transport.close();
    }
  }
}
