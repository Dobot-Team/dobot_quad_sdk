package com.dobot.quad;

import grpc_comm.GrpcService;

import java.util.Locale;

/**
 * Pure request builders and argument boundaries, mirroring {@code client/src/motion_request.cc}.
 *
 * <p>Rules kept from C++:
 * <ul>
 *   <li>enum-like arguments (direction, gait, balance axis) throw {@link IllegalArgumentException};</li>
 *   <li>numeric arguments are clamped to their documented range and never rejected.</li>
 * </ul>
 */
final class Requests {

  static final float MIN_DISTANCE_M = 0.0f;
  static final float MAX_DISTANCE_M = 3.0f;
  static final float MAX_ANGLE_DEG = 3600.0f;
  static final int MIN_SPEED_RATIO = 10;
  static final int MAX_SPEED_RATIO = 100;
  static final int MIN_TURNS = 1;
  static final int MAX_TURNS = 10;
  static final float MIN_BALANCE_DURATION_S = 0.5f;
  static final float MAX_BALANCE_DURATION_S = 5.0f;
  static final float MIN_POSE_DURATION_S = 1.0f;
  static final float MAX_POSE_DURATION_S = 5.0f;

  static final float BALANCE_ROLL_LIMIT_DEG = 17.0f;
  static final float BALANCE_PITCH_LIMIT_DEG = 11.5f;
  static final float BALANCE_YAW_LIMIT_DEG = 11.5f;
  static final float BALANCE_HEIGHT_MIN_M = -0.08f;
  static final float BALANCE_HEIGHT_MAX_M = 0.0f;

  private Requests() {
  }

  // -- builders --------------------------------------------------------------

  static GrpcService.ExecuteSequenceRequest.Builder sequence(String name) {
    return GrpcService.ExecuteSequenceRequest.newBuilder()
        .setSequence(GrpcService.MotionSequence.newBuilder()
            .setSequenceId(name)
            .setSequenceName(name))
        .setImmediateStart(true);
  }

  static GrpcService.Motion.Builder motion(String motionId) {
    return GrpcService.Motion.newBuilder().setMotionId(motionId);
  }

  static GrpcService.Parameter floatParam(String key, float value) {
    return GrpcService.Parameter.newBuilder().setKey(key).setFloatValue(value).build();
  }

  static GrpcService.Parameter intParam(String key, int value) {
    return GrpcService.Parameter.newBuilder().setKey(key).setIntValue(value).build();
  }

  static GrpcService.Parameter stringParam(String key, String value) {
    return GrpcService.Parameter.newBuilder().setKey(key).setStringValue(value).build();
  }

  static GrpcService.ExecuteSequenceRequest.Builder lineWalkRequest(int direction, float distanceM) {
    int resolved = resolveLineDirection(direction);
    GrpcService.ExecuteSequenceRequest.Builder request = sequence("line_walk");
    request.getSequenceBuilder().addMotions(motion("line_walk")
        .addParameters(intParam("direction", resolved))
        .addParameters(floatParam("distance", clampDistance(distanceM))));
    return request;
  }

  static GrpcService.ExecuteSequenceRequest.Builder rotationRequest(int direction, float angleDeg) {
    int resolved = resolveRotateDirection(direction);
    GrpcService.ExecuteSequenceRequest.Builder request = sequence("rotation");
    request.getSequenceBuilder().addMotions(motion("rotation")
        .addParameters(intParam("direction", resolved))
        .addParameters(floatParam("angle", clampAngle(angleDeg))));
    return request;
  }

  static GrpcService.ExecuteSequenceRequest.Builder velocityRequest(String steps, String gait,
                                                                   boolean standDownAfter) {
    String normalized = normalize(gait);
    if (!normalized.equals("walk") && !normalized.equals("flying_trot")
        && !normalized.equals("wheel_loco")) {
      throw new IllegalArgumentException(
          "unknown gait: " + gait + " (expected walk, flying_trot or wheel_loco)");
    }
    GrpcService.ExecuteSequenceRequest.Builder request = sequence("velocity_demo");
    request.getSequenceBuilder().addMotions(motion(normalized + "_velocity_seq")
        .addParameters(stringParam("velocity_sequence", steps)));
    if (standDownAfter) {
      request.getSequenceBuilder().addMotions(motion("stand_down"));
    }
    return request;
  }

  // -- argument boundaries ---------------------------------------------------

  static String normalize(String value) {
    return value == null ? "" : value.trim().toLowerCase(Locale.ROOT);
  }

  static int resolveLineDirection(int direction) {
    if (direction < 0 || direction > 3) {
      throw new IllegalArgumentException(
          "line_walk direction must be 0(front), 1(back), 2(left) or 3(right), got " + direction);
    }
    return direction;
  }

  static int resolveRotateDirection(int direction) {
    if (direction != 0 && direction != 1) {
      throw new IllegalArgumentException(
          "rotate direction must be 0(left) or 1(right), got " + direction);
    }
    return direction;
  }

  static int resolveRotateName(String direction) {
    String normalized = normalize(direction);
    if (normalized.equals("left")) {
      return 0;
    }
    if (normalized.equals("right")) {
      return 1;
    }
    throw new IllegalArgumentException(
        "rotate direction must be \"left\" or \"right\", got \"" + direction + "\"");
  }

  static float clampDistance(float value) {
    return Math.max(MIN_DISTANCE_M, Math.min(MAX_DISTANCE_M, value));
  }

  static float clampAngle(float value) {
    return Math.max(0.0f, Math.min(MAX_ANGLE_DEG, value));
  }

  static float clampSignedAngle(float value) {
    return Math.max(-180.0f, Math.min(180.0f, value));
  }

  static int clampTurns(int value) {
    return Math.max(MIN_TURNS, Math.min(MAX_TURNS, value));
  }

  static int clampRatio(int value) {
    return Math.max(MIN_SPEED_RATIO, Math.min(MAX_SPEED_RATIO, value));
  }

  static float clampBalanceDuration(float value) {
    return Math.max(MIN_BALANCE_DURATION_S, Math.min(MAX_BALANCE_DURATION_S, value));
  }

  static float clampPoseDuration(float value) {
    return Math.max(MIN_POSE_DURATION_S, Math.min(MAX_POSE_DURATION_S, value));
  }

  /** @param axis {@code pitch}, {@code yaw}, {@code roll} or {@code height} */
  static float clampBalance(float value, String axis) {
    return switch (axis) {
      case "height" -> Math.max(BALANCE_HEIGHT_MIN_M, Math.min(BALANCE_HEIGHT_MAX_M, value));
      case "yaw" -> Math.max(-BALANCE_YAW_LIMIT_DEG, Math.min(BALANCE_YAW_LIMIT_DEG, value));
      case "roll" -> Math.max(-BALANCE_ROLL_LIMIT_DEG, Math.min(BALANCE_ROLL_LIMIT_DEG, value));
      default -> Math.max(-BALANCE_PITCH_LIMIT_DEG, Math.min(BALANCE_PITCH_LIMIT_DEG, value));
    };
  }

  /** {@code balance_roll -> roll}; throws for anything that is not a balance motion id. */
  static String balanceAxis(String motionId) {
    return switch (motionId) {
      case "balance_pitch" -> "pitch";
      case "balance_yaw" -> "yaw";
      case "balance_roll" -> "roll";
      case "balance_height" -> "height";
      case "balance_neutral" -> "neutral";
      default -> throw new IllegalArgumentException("unknown balance motion: " + motionId);
    };
  }
}
