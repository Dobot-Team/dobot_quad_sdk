package com.dobot.quad;

import grpc_comm.GrpcService;
import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

/** Request builders and argument boundaries; no network involved. */
class RequestsTest {

  @Test
  void numericArgumentsAreClamped() {
    assertEquals(10, Requests.clampRatio(0));
    assertEquals(100, Requests.clampRatio(150));
    assertEquals(0.0f, Requests.clampDistance(-1.0f));
    assertEquals(3.0f, Requests.clampDistance(9.0f));
    assertEquals(3600.0f, Requests.clampAngle(5000.0f));
    assertEquals(-180.0f, Requests.clampSignedAngle(-400.0f));
    assertEquals(1, Requests.clampTurns(0));
    assertEquals(10, Requests.clampTurns(99));
    assertEquals(0.5f, Requests.clampBalanceDuration(0.1f));
    assertEquals(5.0f, Requests.clampBalanceDuration(30.0f));
    assertEquals(1.0f, Requests.clampPoseDuration(0.2f));
  }

  @Test
  void balanceLimitsMatchTheRobot() {
    assertEquals(-0.08f, Requests.clampBalance(-0.5f, "height"));
    assertEquals(0.0f, Requests.clampBalance(0.2f, "height"));
    assertEquals(11.5f, Requests.clampBalance(30.0f, "yaw"));
    assertEquals(17.0f, Requests.clampBalance(30.0f, "roll"));
    assertEquals(11.5f, Requests.clampBalance(30.0f, "pitch"));
  }

  @Test
  void enumLikeArgumentsAreRejected() {
    assertThrows(IllegalArgumentException.class, () -> Requests.resolveLineDirection(4));
    assertThrows(IllegalArgumentException.class, () -> Requests.resolveRotateDirection(2));
    assertThrows(IllegalArgumentException.class, () -> Requests.resolveRotateName("up"));
    assertThrows(IllegalArgumentException.class,
        () -> Requests.velocityRequest("", "trot", true));
    assertThrows(IllegalArgumentException.class, () -> Requests.balanceAxis("balance_twist"));
  }

  @Test
  void directionNamesAreCaseAndSpaceInsensitive() {
    assertEquals(0, Requests.resolveRotateName(" LEFT "));
    assertEquals(1, Requests.resolveRotateName("Right"));
  }

  @Test
  void lineWalkRequestCarriesDirectionAndClampedDistance() {
    GrpcService.ExecuteSequenceRequest request = Requests.lineWalkRequest(2, 9.0f).build();
    GrpcService.Motion motion = request.getSequence().getMotions(0);

    assertEquals("line_walk", request.getSequence().getSequenceName());
    assertTrue(request.getImmediateStart());
    assertEquals("line_walk", motion.getMotionId());
    assertEquals(2, motion.getParameters(0).getIntValue());
    assertEquals(3.0f, motion.getParameters(1).getFloatValue());
  }

  @Test
  void velocityRequestAppendsStandDownOnlyWhenAsked() {
    GrpcService.ExecuteSequenceRequest withStandDown =
        Requests.velocityRequest("0.5,0,0,2.0;", "flying_trot", true).build();
    assertEquals(2, withStandDown.getSequence().getMotionsCount());
    assertEquals("flying_trot_velocity_seq",
        withStandDown.getSequence().getMotions(0).getMotionId());
    assertEquals("stand_down", withStandDown.getSequence().getMotions(1).getMotionId());

    GrpcService.ExecuteSequenceRequest without =
        Requests.velocityRequest("0.5,0,0,2.0;", "walk", false).build();
    assertEquals(1, without.getSequence().getMotionsCount());
  }
}
