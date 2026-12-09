package com.dobot.quad.video;

/** Failure of the video control plane. {@link #reason()} says what the caller can act on. */
public class VideoException extends RuntimeException {

  private static final long serialVersionUID = 1L;

  private final LossReason reason;

  public VideoException(LossReason reason, String message) {
    super(message);
    this.reason = reason == null ? LossReason.NONE : reason;
  }

  public VideoException(LossReason reason, String message, Throwable cause) {
    super(message, cause);
    this.reason = reason == null ? LossReason.NONE : reason;
  }

  public LossReason reason() {
    return reason;
  }
}
