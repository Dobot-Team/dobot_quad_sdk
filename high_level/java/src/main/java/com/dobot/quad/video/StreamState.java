package com.dobot.quad.video;

/** Life cycle of one camera stream. */
public enum StreamState {
  /** Never opened, or closed again. */
  STOPPED,
  /** {@code open()} is waiting for the camera to really stream. */
  PREPARING,
  /** {@code open()} returned an address you can play. */
  READY,
  /** Reserved for the recovery path; the Java client does not restart streams yet. */
  RECOVERING,
  /** The last user released it and the SDK is closing it down. */
  STOPPING,
  /** The stream is unusable; call {@code open()} again. */
  ERROR
}
