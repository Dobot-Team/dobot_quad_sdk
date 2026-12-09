package com.dobot.quad;

import grpc_comm.GrpcService;

import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.function.Consumer;

/**
 * Motion API: state switching, locomotion, velocity, balance, choreography.
 *
 * <p>Argument contract (same as C++):
 * <ul>
 *   <li>direction / gait / action names: invalid values throw {@link IllegalArgumentException};</li>
 *   <li>distance, angle, speed ratio, turns, duration: clamped, never rejected;</li>
 *   <li>{@code false} means the transport or the robot failed: see {@link Robot#lastError()}.</li>
 * </ul>
 *
 * <p>One thread at a time, like the C++ client: the progress callback runs on the calling thread.
 */
public final class Motion {

  /** Union of MINI_QUAD and MINI_QUAD_WHEEL FSM states. */
  static final Set<String> VALID_STATES = Set.of(
      "passive", "ready", "stand_down", "balance_stand", "walk", "flying_trot", "rl",
      "gongxi", "dance0", "wave", "jump", "recovery",
      "wheel_loco", "drift", "climb");

  static final Set<String> VALID_ATOMIC_ACTIONS = Set.of(
      "twirl_jump", "diag_step", "hop_step", "groove",
      "bounce", "body_wave", "hip_circle", "head_circle");

  /** Post-trigger sleep per atomic action: action duration + ~1 s settle margin. */
  static final Map<String, Double> ATOMIC_POST_SLEEP_SECONDS = Map.of(
      "twirl_jump", 2.0,
      "diag_step", 7.0,
      "hop_step", 4.0,
      "groove", 9.0,
      "bounce", 7.0,
      "body_wave", 9.0,
      "hip_circle", 9.0,
      "head_circle", 9.0);

  static final double DEFAULT_STATE_POST_SLEEP_SECONDS = 2.0;
  static final int MIN_DANCE_SECONDS = 1;
  static final int MAX_DANCE_SECONDS = 14;

  private final Transport transport;
  private volatile Consumer<Progress> progressCallback;

  Motion(Transport transport) {
    this.transport = transport;
  }

  // -- state switching -------------------------------------------------------

  /**
   * Switch to a target FSM state (case-insensitive).
   *
   * @throws IllegalArgumentException when the name is not a known legged / wheel-legged state
   */
  public boolean setState(String state) {
    String resolved = resolveState(state);
    GrpcService.ExecuteSequenceRequest.Builder request = Requests.sequence("switch_to_" + resolved);
    request.getSequenceBuilder().addMotions(Requests.motion(resolved));
    return transport.execute(request.build(), progressCallback);
  }

  /** {@link #setState(String)} followed by a fixed settle sleep. */
  public boolean setStateDelay(String state, double delaySeconds) {
    if (!setState(state)) {
      return false;
    }
    sleep(delaySeconds);
    return true;
  }

  public boolean passive() {
    return setStateDelay("passive", DEFAULT_STATE_POST_SLEEP_SECONDS);
  }

  public boolean ready() {
    return setStateDelay("ready", DEFAULT_STATE_POST_SLEEP_SECONDS);
  }

  public boolean standDown() {
    return setStateDelay("stand_down", DEFAULT_STATE_POST_SLEEP_SECONDS);
  }

  public boolean balanceStand() {
    return setStateDelay("balance_stand", DEFAULT_STATE_POST_SLEEP_SECONDS);
  }

  public boolean walk() {
    return setStateDelay("walk", DEFAULT_STATE_POST_SLEEP_SECONDS);
  }

  public boolean rl() {
    return setStateDelay("rl", DEFAULT_STATE_POST_SLEEP_SECONDS);
  }

  public boolean flyingTrot() {
    return setStateDelay("flying_trot", DEFAULT_STATE_POST_SLEEP_SECONDS);
  }

  public boolean wheelLoco() {
    return setStateDelay("wheel_loco", DEFAULT_STATE_POST_SLEEP_SECONDS);
  }

  public boolean drift() {
    return setStateDelay("drift", DEFAULT_STATE_POST_SLEEP_SECONDS);
  }

  public boolean climb() {
    return setStateDelay("climb", DEFAULT_STATE_POST_SLEEP_SECONDS);
  }

  public boolean changeMode() {
    return setState("change_mode");
  }

  public boolean gongxi() {
    return setStateDelay("gongxi", 11.5);
  }

  /** Dance for {@code durationSeconds}, clamped to [1, 14] (same cap as the C++ client). */
  public boolean dance(int durationSeconds) {
    return setStateDelay("dance0",
        Math.max(MIN_DANCE_SECONDS, Math.min(MAX_DANCE_SECONDS, durationSeconds)));
  }

  public boolean dance() {
    return dance(13);
  }

  /** Wave for {@code durationSeconds}; negative values mean "just trigger it". */
  public boolean wave(int durationSeconds) {
    return setStateDelay("wave", Math.max(0, durationSeconds));
  }

  public boolean wave() {
    return wave(5);
  }

  public boolean waveHand(int durationSeconds) {
    return wave(durationSeconds);
  }

  public boolean waveHand() {
    return wave();
  }

  public boolean jump() {
    return setStateDelay("jump", 3.0);
  }

  public boolean recovery() {
    return setStateDelay("recovery", 4.0);
  }

  /**
   * Play one atomic choreography action (MINI_QUAD only).
   *
   * @throws IllegalArgumentException for names outside {@code twirl_jump ... head_circle}
   */
  public boolean atomic(String action) {
    String name = Requests.normalize(action);
    Double sleepSeconds = ATOMIC_POST_SLEEP_SECONDS.get(name);
    if (sleepSeconds == null) {
      throw new IllegalArgumentException(
          "unknown atomic action: " + action + ". Valid: " + VALID_ATOMIC_ACTIONS);
    }
    return setStateDelay(name, sleepSeconds);
  }

  // -- locomotion ------------------------------------------------------------

  public boolean velocitySequence(List<VelocityStep> steps, String gait, int speedRatio,
                                  boolean standDownAfter) {
    return velocitySequence(velocityString(steps), gait, speedRatio, standDownAfter);
  }

  public boolean velocitySequence(List<VelocityStep> steps) {
    return velocitySequence(steps, "walk", -1, true);
  }

  /**
   * Execute a raw {@code "vx,vy,vyaw,dur;..."} velocity string.
   *
   * @param speedRatio 10-100 to temporarily override the base ratio, or a negative value to keep it
   */
  public boolean velocitySequence(String steps, String gait, int speedRatio,
                                  boolean standDownAfter) {
    GrpcService.ExecuteSequenceRequest request =
        Requests.velocityRequest(steps, gait, standDownAfter).build();
    SpeedRatioScope scope = speedRatio >= 0 ? new SpeedRatioScope(transport, speedRatio) : null;
    try {
      return transport.execute(request, progressCallback);
    } finally {
      if (scope != null) {
        scope.close();
      }
    }
  }

  public boolean lineWalk(int direction, float distanceM, int speedRatio) {
    GrpcService.ExecuteSequenceRequest request =
        Requests.lineWalkRequest(direction, distanceM).build();
    SpeedRatioScope scope = speedRatio >= 0 ? new SpeedRatioScope(transport, speedRatio) : null;
    try {
      return transport.execute(request, progressCallback);
    } finally {
      if (scope != null) {
        scope.close();
      }
    }
  }

  public boolean lineWalk(int direction, float distanceM) {
    return lineWalk(direction, distanceM, -1);
  }

  public boolean walkForward(float distanceM) {
    return lineWalk(0, distanceM);
  }

  public boolean walkBackward(float distanceM) {
    return lineWalk(1, distanceM);
  }

  public boolean moveLeft(float distanceM) {
    return lineWalk(2, distanceM);
  }

  public boolean moveRight(float distanceM) {
    return lineWalk(3, distanceM);
  }

  public boolean rotate(int direction, float angleDeg) {
    return transport.execute(Requests.rotationRequest(direction, angleDeg).build(),
        progressCallback);
  }

  public boolean rotate(String direction, float angleDeg) {
    return rotate(Requests.resolveRotateName(direction), angleDeg);
  }

  public boolean rotateLeft(float angleDeg) {
    return rotate(0, angleDeg);
  }

  public boolean rotateRight(float angleDeg) {
    return rotate(1, angleDeg);
  }

  /** Full circles; {@code turns} is clamped to [1, 10]. */
  public boolean circle(String direction, int turns) {
    return rotate(Requests.resolveRotateName(direction), 360.0f * Requests.clampTurns(turns));
  }

  /** Turn then walk straight: positive angle = clockwise, negative = counter-clockwise. */
  public boolean rotateWalk(float angleDeg, float distanceM) {
    float angle = Requests.clampSignedAngle(angleDeg);
    boolean turned = angle >= 0.0f ? rotate(1, angle) : rotate(0, -angle);
    return turned && walkForward(Requests.clampDistance(distanceM));
  }

  // -- balance / pose --------------------------------------------------------

  public boolean balancePitch(float value, float duration, String mode) {
    return balanceMotion("balance_pitch", value, duration, mode);
  }

  public boolean balancePitch(float value, float duration) {
    return balancePitch(value, duration, "dynamic");
  }

  public boolean balanceYaw(float value, float duration, String mode) {
    return balanceMotion("balance_yaw", value, duration, mode);
  }

  public boolean balanceYaw(float value, float duration) {
    return balanceYaw(value, duration, "dynamic");
  }

  public boolean balanceRoll(float value, float duration, String mode) {
    return balanceMotion("balance_roll", value, duration, mode);
  }

  public boolean balanceRoll(float value, float duration) {
    return balanceRoll(value, duration, "dynamic");
  }

  public boolean balanceHeight(float value, float duration, String mode) {
    return balanceMotion("balance_height", value, duration, mode);
  }

  public boolean balanceHeight(float value, float duration) {
    return balanceHeight(value, duration, "dynamic");
  }

  public boolean balanceNeutral(float duration) {
    return balanceMotion("balance_neutral", 0.0f, duration, "dynamic");
  }

  public boolean balanceNeutral() {
    return balanceNeutral(0.5f);
  }

  public boolean balanceSequence(List<BalanceStep> steps) {
    GrpcService.ExecuteSequenceRequest.Builder request = Requests.sequence("balance_seq");
    request.getSequenceBuilder().addMotions(Requests.motion("balance_stand"));
    for (BalanceStep step : steps) {
      String axis = Requests.balanceAxis(step.id());
      float value = step.id().equals("balance_neutral")
          ? 0.0f
          : Requests.clampBalance(step.value(), axis);
      if (axis.equals("yaw")) {
        value = -value;
      }
      request.getSequenceBuilder().addMotions(Requests.motion(step.id())
          .addParameters(Requests.floatParam("value", value))
          .addParameters(Requests.floatParam("duration",
              Requests.clampBalanceDuration(step.duration())))
          .addParameters(Requests.stringParam("mode", step.mode())));
    }
    return transport.execute(request.build(), progressCallback);
  }

  public boolean dynamicPose(float duration, float rollDeg, float pitchDeg, float yawDeg,
                             float heightM) {
    return poseMotion("dynamic_pose", duration, rollDeg, pitchDeg, yawDeg, heightM);
  }

  public boolean dynamicPose() {
    return dynamicPose(2.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  }

  public boolean staticPose(float duration, float rollDeg, float pitchDeg, float yawDeg,
                            float heightM) {
    return poseMotion("static_pose", duration, rollDeg, pitchDeg, yawDeg, heightM);
  }

  public boolean staticPose() {
    return staticPose(2.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  }

  // -- maintenance -----------------------------------------------------------

  /** Stops the robot controller: PASSIVE, wait, terminate. Required before low-level motor control. */
  public boolean kill() {
    GrpcService.ExecuteSequenceRequest.Builder request = Requests.sequence("kill");
    request.getSequenceBuilder().addMotions(Requests.motion("kill_robot"));
    return transport.execute(request.build(), progressCallback);
  }

  /** Called for every ExecuteSequence progress update, on the calling thread. */
  public void setProgressCallback(Consumer<Progress> callback) {
    this.progressCallback = callback;
  }

  // -- internals -------------------------------------------------------------

  private boolean balanceMotion(String id, float value, float duration, String mode) {
    String axis = Requests.balanceAxis(id);
    float clamped = id.equals("balance_neutral") ? 0.0f : Requests.clampBalance(value, axis);
    if (axis.equals("yaw")) {
      clamped = -clamped;
    }
    GrpcService.ExecuteSequenceRequest.Builder request = Requests.sequence("balance");
    request.getSequenceBuilder().addMotions(Requests.motion("balance_stand"));
    request.getSequenceBuilder().addMotions(Requests.motion(id)
        .addParameters(Requests.floatParam("value", clamped))
        .addParameters(Requests.floatParam("duration",
            Requests.clampBalanceDuration(duration)))
        .addParameters(Requests.stringParam("mode", mode)));
    return transport.execute(request.build(), progressCallback);
  }

  private boolean poseMotion(String id, float duration, float roll, float pitch, float yaw,
                             float height) {
    GrpcService.ExecuteSequenceRequest.Builder request = Requests.sequence("pose");
    request.getSequenceBuilder().addMotions(Requests.motion("balance_stand"));
    request.getSequenceBuilder().addMotions(Requests.motion(id)
        .addParameters(Requests.floatParam("roll", Requests.clampBalance(roll, "roll")))
        .addParameters(Requests.floatParam("pitch", Requests.clampBalance(pitch, "pitch")))
        .addParameters(Requests.floatParam("yaw", -Requests.clampBalance(yaw, "yaw")))
        .addParameters(Requests.floatParam("height", Requests.clampBalance(height, "height")))
        .addParameters(Requests.floatParam("duration",
            Requests.clampPoseDuration(duration))));
    return transport.execute(request.build(), progressCallback);
  }

  private static String velocityString(List<VelocityStep> steps) {
    StringBuilder out = new StringBuilder();
    for (VelocityStep step : steps) {
      out.append(step.vx()).append(',').append(step.vy()).append(',')
          .append(step.vyaw()).append(',').append(step.duration()).append(';');
    }
    return out.toString();
  }

  private static String resolveState(String state) {
    String normalized = Requests.normalize(state);
    if (normalized.equals("emergency")) {
      normalized = "passive";
    } else if (normalized.equals("choreo")) {
      normalized = "gongxi";
    }
    if (!VALID_STATES.contains(normalized)) {
      throw new IllegalArgumentException("unknown state '" + state + "'. Valid: " + VALID_STATES);
    }
    return normalized.toLowerCase(Locale.ROOT);
  }

  private static void sleep(double seconds) {
    long millis = Math.round(seconds * 1000.0);
    if (millis <= 0) {
      return;
    }
    try {
      Thread.sleep(millis);
    } catch (InterruptedException interrupted) {
      Thread.currentThread().interrupt();
    }
  }

  /** Temporarily applies a speed ratio and restores the previous one, even when the motion fails. */
  private static final class SpeedRatioScope implements AutoCloseable {
    private final Transport transport;
    private final int previous;

    SpeedRatioScope(Transport transport, int ratio) {
      this.transport = transport;
      int current = transport.state().getCurrentSpeedRatio();
      this.previous = current > 0 ? current : -1;
      transport.setSpeedRatio(Requests.clampRatio(ratio), true);
    }

    @Override
    public void close() {
      if (previous > 0) {
        // Quiet restore: it must not overwrite the result of the motion that just ran.
        transport.setSpeedRatio(previous, false);
      }
    }
  }
}
