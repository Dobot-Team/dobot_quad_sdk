package com.dobot.quad;

/** One progress update of an executing motion sequence. */
public record Progress(int currentIndex, int totalMotions, String motionId, String state,
                       boolean isFinal, boolean success, String message) {

  public Progress {
    motionId = motionId == null ? "" : motionId;
    state = state == null ? "" : state;
    message = message == null ? "" : message;
  }

  @Override
  public String toString() {
    String line = "[" + (currentIndex + 1) + "/" + totalMotions + "] " + motionId + " | state: " + state;
    return message.isEmpty() ? line : line + " (" + message + ")";
  }
}
