package com.dobot.quad.video;

/** Why a stream could not be used, or stopped being usable. */
public enum LossReason {
  NONE,
  /** Nothing is being pushed any more. */
  EXTERNAL,
  /** Data stopped flowing while the stream was up. */
  STALL,
  /** The streaming service cannot be reached. */
  PORT_UNREACHABLE,
  /** {@code open()} timed out before any data arrived. */
  NO_DATA,
  /** You closed it. */
  CLOSED
}
