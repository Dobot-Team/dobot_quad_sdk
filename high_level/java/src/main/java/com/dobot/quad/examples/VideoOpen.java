package com.dobot.quad.examples;

import com.dobot.quad.video.CameraId;
import com.dobot.quad.video.VideoException;

import java.io.IOException;

/**
 * Switch the front camera stream on, print the RTSP address and keep it open until Enter.
 *
 * <p>Play it with {@code ffplay -rtsp_transport tcp <uri>} or VLC.
 */
public final class VideoOpen {

  public static void main(String[] args) throws IOException {
    String host = args.length > 0 ? args[0] : "192.168.5.2";
    int colon = host.lastIndexOf(':');
    if (colon > 0 && !host.startsWith("[")) {
      host = host.substring(0, colon);
    }
    com.dobot.quad.video.VideoStreamManager manager =
        new com.dobot.quad.video.VideoStreamManager(host);
    int exitCode = 0;
    try {
      String uri = manager.open(CameraId.FRONT_RGB);
      System.out.println("RTSP address: " + uri);
      System.out.println("  ffplay -rtsp_transport tcp '" + uri + "'");
      System.out.println("Press Enter to close the stream...");
      System.in.read();
    } catch (VideoException error) {
      System.err.println("video error (" + error.reason() + "): " + error.getMessage());
      exitCode = 1;
    } finally {
      manager.close();
    }
    System.exit(exitCode);
  }

  private VideoOpen() {
  }
}
