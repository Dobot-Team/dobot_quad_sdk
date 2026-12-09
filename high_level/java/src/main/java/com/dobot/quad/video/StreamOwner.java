package com.dobot.quad.video;

/** Who started this stream, as far as the SDK can tell. */
public enum StreamOwner {
  UNKNOWN,
  /** This SDK started it. */
  SDK,
  /** It was already running (phone app, another program). */
  EXTERNAL
}
