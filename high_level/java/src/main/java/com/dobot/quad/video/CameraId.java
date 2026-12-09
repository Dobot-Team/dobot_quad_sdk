package com.dobot.quad.video;

/**
 * Camera identifier. Values are stable: new cameras are appended.
 *
 * <p>Only the two RGB cameras are streamable; the depth cameras exist only on the low-level DDS
 * topics.
 */
public enum CameraId {
  FRONT_RGB("camera1", 0, "Front RGB"),
  REAR_RGB("camera2", 1, "Rear RGB");

  private final String rtspName;
  private final int ddsIndex;
  private final String description;

  CameraId(String rtspName, int ddsIndex, String description) {
    this.rtspName = rtspName;
    this.ddsIndex = ddsIndex;
    this.description = description;
  }

  /** Stream name inside the RTSP address, e.g. {@code camera1}. */
  public String rtspName() {
    return rtspName;
  }

  public int ddsIndex() {
    return ddsIndex;
  }

  public String description() {
    return description;
  }
}
