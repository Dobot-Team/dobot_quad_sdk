package com.dobot.quad.video;

/**
 * Service ports of the robot video stack (defaults match the robot; tests inject their own).
 *
 * @param gcontrollPort streaming switch, HTTP
 * @param rtspPort      RTSP media port (your player connects here)
 * @param go2rtcPort    camera state API, HTTP
 */
public record Endpoints(int gcontrollPort, int rtspPort, int go2rtcPort) {

  public static final Endpoints DEFAULT = new Endpoints(22000, 8554, 1984);
}
