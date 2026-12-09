package com.dobot.quad;

/**
 * Stable SDK error codes shared by all client domains.
 *
 * <p>Values match the C++ {@code dobot_quad::client::ErrorCode} and the Python {@code ErrorCode}
 * so a caller porting code keeps the same switch cases.
 */
public enum ErrorCode {
  OK,
  INVALID_ARGUMENT,
  NOT_CONNECTED,
  TIMEOUT,
  RPC_FAILED,
  STATE_NOT_READY,
  MOTION_REJECTED,
  MOTION_FAILED,
  UNSUPPORTED,
  VIDEO_UNAVAILABLE,
  INTERNAL
}
