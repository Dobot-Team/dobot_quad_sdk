package com.dobot.quad;

import com.dobot.quad.video.CameraId;
import com.dobot.quad.video.CameraStreamInfo;
import com.dobot.quad.video.VideoStreamManager;

/**
 * Camera video API: RTSP address control, no media decoding.
 *
 * <p>Mirrors {@code client::Video}: the manager is created on first use, so programs that never
 * touch the camera pay nothing for it.
 */
public final class Video {

  private final String host;
  private volatile VideoStreamManager manager;

  Video(String host) {
    this.host = host;
  }

  /** The underlying control plane (created on first call). */
  public VideoStreamManager manager() {
    VideoStreamManager current = manager;
    if (current == null) {
      synchronized (this) {
        current = manager;
        if (current == null) {
          current = new VideoStreamManager(host);
          manager = current;
        }
      }
    }
    return current;
  }

  public String open(CameraId camera) {
    return manager().open(camera);
  }

  public void close(CameraId camera) {
    VideoStreamManager current = manager;
    if (current != null) {
      current.close(camera);
    }
  }

  public void closeAll() {
    VideoStreamManager current = manager;
    if (current != null) {
      current.closeAll();
    }
  }

  public void stopStream(CameraId camera) {
    manager().stopStream(camera);
  }

  public boolean isStreaming(CameraId camera) {
    VideoStreamManager current = manager;
    return current != null && current.isStreaming(camera);
  }

  public CameraStreamInfo streamInfo(CameraId camera) {
    return manager().getStreamInfo(camera);
  }

  public String uri(CameraId camera) {
    return manager().uri(camera);
  }
}
