package com.dobot.quad.video;

/**
 * Snapshot returned by {@link VideoStreamManager#getStreamInfo}.
 *
 * @param bitrateKbps recent estimate, {@code null} when unknown
 */
public record CameraStreamInfo(CameraId camera, StreamState state, StreamOwner owner, String uri,
                               String codec, Float bitrateKbps, LossReason reason,
                               String message) {

  public CameraStreamInfo {
    uri = uri == null ? "" : uri;
    codec = codec == null ? "H.264" : codec;
    reason = reason == null ? LossReason.NONE : reason;
    message = message == null ? "" : message;
  }

  public boolean available() {
    return state == StreamState.READY && !uri.isEmpty();
  }

  @Override
  public String toString() {
    StringBuilder out = new StringBuilder(camera.name()).append(": ").append(state)
        .append(" owner=").append(owner);
    if (!uri.isEmpty()) {
      out.append(' ').append(uri);
    }
    if (bitrateKbps != null) {
      out.append(' ').append(Math.round(bitrateKbps)).append(" kbps");
    }
    if (reason != LossReason.NONE) {
      out.append(" reason=").append(reason);
    }
    if (!message.isEmpty()) {
      out.append(' ').append(message);
    }
    return out.toString();
  }
}
