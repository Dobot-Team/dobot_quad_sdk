package com.dobot.quad.video;

/** Kind of change reported to {@link VideoStreamManager#onStateChange}. */
public enum StreamEventKind {
  READY,
  LOST,
  CLOSED,
  ERROR
}
