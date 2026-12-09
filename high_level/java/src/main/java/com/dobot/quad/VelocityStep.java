package com.dobot.quad;

/**
 * One step of a velocity sequence.
 *
 * @param vx  forward velocity, m/s
 * @param vy  lateral velocity, m/s
 * @param vyaw yaw rate, rad/s
 * @param duration step duration, seconds (must be &gt; 0)
 */
public record VelocityStep(float vx, float vy, float vyaw, float duration) {

  public VelocityStep {
    if (!(duration > 0.0f)) {
      throw new IllegalArgumentException("velocity step duration must be > 0, got " + duration);
    }
  }

  public static VelocityStep of(float vx, float vy, float vyaw, float duration) {
    return new VelocityStep(vx, vy, vyaw, duration);
  }
}
