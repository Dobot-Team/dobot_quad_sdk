package com.dobot.quad;

import grpc_comm.GrpcService;
import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import java.io.IOException;
import java.util.ArrayList;
import java.util.List;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

/** End-to-end behaviour against an in-process gRPC server (test scope only). */
class RobotIntegrationTest {

  private MockRobotServer server;
  private Robot robot;

  @BeforeEach
  void setUp() throws IOException {
    server = new MockRobotServer();
    robot = new Robot(server.address());
  }

  @AfterEach
  void tearDown() {
    robot.close();
    server.close();
  }

  @Test
  void stateQueriesDecodeTheWireTypes() {
    assertEquals("READY", robot.state().name());
    assertTrue(robot.state().isQuad());
    assertFalse(robot.state().isQuadWheel());

    Telemetry telemetry = robot.state().telemetry();
    assertEquals("READY", telemetry.state());
    assertEquals(50, telemetry.speedRatio());
    assertEquals(List.of(0.1f, 0.2f), telemetry.jpos());
    assertEquals(0.03f, telemetry.yaw());
    assertEquals(List.of(1.0f, 2.0f, 3.0f), telemetry.posBody());
  }

  @Test
  void availableMotionsCarryDescriptionAndParameters() {
    List<MotionInfo> motions = robot.state().motions();
    assertEquals(1, motions.size());
    assertEquals("walk", motions.get(0).id());
    assertEquals("walk forward", motions.get(0).description());
    assertEquals("gait", motions.get(0).parameters().get(0).key());
    assertEquals("\"walk\"", motions.get(0).parameters().get(0).value());
  }

  @Test
  void configRoundTripGoesToTheRobot() {
    assertTrue(robot.config().setSpeedRatio(30));
    assertEquals(30, robot.config().speedRatio());

    assertTrue(robot.config().setObstacleAvoidance(false));
    assertFalse(robot.config().obstacleAvoidance());
  }

  @Test
  void walkForwardBuildsLineWalkAndStreamsProgress() {
    List<Progress> seen = new ArrayList<>();
    robot.onProgress(seen::add);

    assertTrue(robot.motion().walkForward(0.2f));

    GrpcService.ExecuteSequenceRequest sent = server.sequences().get(0);
    assertEquals("line_walk", sent.getSequence().getSequenceName());
    assertEquals("line_walk", sent.getSequence().getMotions(0).getMotionId());
    assertEquals(0.2f, sent.getSequence().getMotions(0).getParameters(1).getFloatValue());

    assertEquals(1, seen.size());
    assertTrue(seen.get(0).isFinal());
  }

  @Test
  void setStateSendsSwitchSequence() {
    assertTrue(robot.motion().setState("walk"));
    GrpcService.ExecuteSequenceRequest sent = server.sequences().get(0);
    assertEquals("switch_to_walk", sent.getSequence().getSequenceName());
    assertEquals("walk", sent.getSequence().getMotions(0).getMotionId());
  }

  @Test
  void unknownStateAndAtomicActionAreRejectedLocally() {
    assertThrows(IllegalArgumentException.class, () -> robot.motion().setState("teleport"));
    assertThrows(IllegalArgumentException.class, () -> robot.motion().atomic("backflip"));
    assertTrue(server.sequences().isEmpty());
  }

  @Test
  void velocitySequenceRestoresPreviousSpeedRatio() {
    robot.config().setSpeedRatio(40);
    List<VelocityStep> steps = List.of(
        new VelocityStep(0.3f, 0f, 0f, 2f),
        new VelocityStep(0f, 0f, 0f, 1f));

    assertTrue(robot.motion().velocitySequence(steps, "walk", 70, true));

    GrpcService.ExecuteSequenceRequest sent = server.sequences().get(0);
    assertEquals("velocity_demo", sent.getSequence().getSequenceName());
    assertEquals("walk_velocity_seq", sent.getSequence().getMotions(0).getMotionId());
    assertEquals("0.3,0.0,0.0,2.0;0.0,0.0,0.0,1.0;",
        sent.getSequence().getMotions(0).getParameters(0).getStringValue());

    assertEquals(40, robot.config().speedRatio(), "speed ratio must be restored");
  }

  @Test
  void ledSendsAllFourLegsAndPadsFromCache() {
    assertTrue(robot.led().setLeg(Leg.FL, Color.RED));

    GrpcService.SetLedsRequest first = server.ledRequests().get(0);
    assertEquals(4, first.getCommandsCount());
    assertEquals(GrpcService.LegName.LEG_FL, first.getCommands(0).getLeg());
    assertEquals(255, first.getCommands(0).getR());
    assertEquals(255, first.getCommands(0).getBrightness());
    assertEquals(0, first.getCommands(1).getR(), "FR was never set, so it is off");

    assertTrue(robot.led().setLeg(Leg.RR, Color.BLUE));
    GrpcService.SetLedsRequest second = server.ledRequests().get(1);
    assertEquals(255, second.getCommands(0).getR(), "FL must stay lit for incremental calls");
    assertEquals(255, second.getCommands(3).getB(), "RR is blue");
  }

  @Test
  void brightnessIsBakedIntoTheWireRgb() {
    assertTrue(robot.led().setLeg(Leg.FL, 255, 0, 0, 51));
    GrpcService.LedCommand command = server.ledRequests().get(0).getCommands(0);
    assertEquals(51, command.getR());
    assertEquals(255, command.getBrightness());
  }

  @Test
  void resetSendsRequestedLegsAndClearsCache() {
    robot.led().setLeg(Leg.FL, Color.RED);
    assertTrue(robot.led().reset(List.of(Leg.FL)));
    assertEquals(1, server.resetRequests().get(0).getLegsCount());

    robot.led().setLeg(Leg.RR, Color.BLUE);
    GrpcService.SetLedsRequest afterReset = server.ledRequests().get(1);
    assertEquals(0, afterReset.getCommands(0).getR(), "FL cache was cleared by reset");
  }

  @Test
  void estopAndClearEstopFollowTheTwoStepContract() {
    server.setState("PASSIVE");
    assertTrue(robot.clearEstop());
    assertEquals("switch_to_passive", server.sequences().get(0).getSequence().getSequenceName());

    server.setState("READY");
    assertFalse(robot.clearEstop(), "clear_estop is only valid in PASSIVE");
  }

  @Test
  void killSendsKillRobot() {
    assertTrue(robot.motion().kill());
    assertEquals("kill_robot", server.sequences().get(0).getSequence().getMotions(0).getMotionId());
  }

  @Test
  void failedMotionReportsMotionFailed() {
    server.setFailMotions(true);
    assertFalse(robot.motion().walkForward(0.1f));
    assertEquals(ErrorCode.MOTION_FAILED, robot.lastError().code());
    assertEquals("line_walk", robot.lastError().motionId());
  }

  @Test
  void unreachableRobotFailsFastWithNotConnected() {
    try (Robot offline = new Robot("127.0.0.1:1")) {
      long started = System.nanoTime();
      assertEquals("", offline.state().name());
      double seconds = (System.nanoTime() - started) / 1e9;
      assertEquals(ErrorCode.NOT_CONNECTED, offline.lastError().code());
      assertTrue(seconds < 6.0, "connect check must not wait for the RPC deadline");
    }
  }
}
