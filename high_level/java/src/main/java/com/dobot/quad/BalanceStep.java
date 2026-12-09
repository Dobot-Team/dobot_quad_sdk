package com.dobot.quad;

/**
 * One step of {@link Motion#balanceSequence(java.util.List)}.
 *
 * @param id       one of {@code balance_pitch / balance_yaw / balance_roll / balance_height /
 *                 balance_neutral}
 * @param value    target offset: degrees for rpy, meters for height
 * @param duration seconds, clamped to [0.5, 5]
 * @param mode     {@code dynamic} or {@code static}
 */
public record BalanceStep(String id, float value, float duration, String mode) {

  public BalanceStep {
    if (id == null || id.isBlank()) {
      throw new IllegalArgumentException("balance step id must not be empty");
    }
    mode = mode == null || mode.isBlank() ? "dynamic" : mode;
  }

  public static BalanceStep of(String id, float value, float duration) {
    return new BalanceStep(id, value, duration, "dynamic");
  }
}
