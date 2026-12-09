package com.dobot.quad;

/**
 * Last operation error.
 *
 * <p>The Java client mirrors the C++ contract: a {@code boolean} return says whether the call
 * succeeded, and this object says why when it did not. Invalid arguments throw
 * {@link IllegalArgumentException} instead (same split as C++ throwing
 * {@code std::invalid_argument}).
 */
public record Error(ErrorCode code, String message, String rpcStatus, String motionId,
                    String robotState) {

  public static final Error OK = new Error(ErrorCode.OK, "", "", "", "");

  public Error {
    if (code == null) {
      throw new NullPointerException("code");
    }
    message = message == null ? "" : message;
    rpcStatus = rpcStatus == null ? "" : rpcStatus;
    motionId = motionId == null ? "" : motionId;
    robotState = robotState == null ? "" : robotState;
  }

  public boolean ok() {
    return code == ErrorCode.OK;
  }

  @Override
  public String toString() {
    StringBuilder out = new StringBuilder(code.name());
    if (!message.isEmpty()) {
      out.append(": ").append(message);
    }
    if (!rpcStatus.isEmpty()) {
      out.append(" (").append(rpcStatus).append(')');
    }
    if (!motionId.isEmpty()) {
      out.append(" motion=").append(motionId);
    }
    if (!robotState.isEmpty()) {
      out.append(" state=").append(robotState);
    }
    return out.toString();
  }
}
