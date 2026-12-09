package com.dobot.quad.video;

/** Event passed to {@link VideoStreamManager#onStateChange}. */
public record StreamEvent(StreamEventKind kind, CameraId camera, StreamState oldState,
                          StreamState newState, LossReason reason, String uri, String message) {

  public StreamEvent {
    reason = reason == null ? LossReason.NONE : reason;
    uri = uri == null ? "" : uri;
    message = message == null ? "" : message;
  }
}
