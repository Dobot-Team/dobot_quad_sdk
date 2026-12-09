package com.dobot.quad.video;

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

/** Video control plane against local HTTP services; no robot, no media download. */
class VideoStreamManagerTest {

  private MockVideoServices services;
  private VideoStreamManager manager;

  @BeforeEach
  void setUp() throws IOException {
    services = new MockVideoServices();
    manager = new VideoStreamManager("127.0.0.1", services.endpoints(), 5.0, 100);
  }

  @AfterEach
  void tearDown() {
    manager.close();
    services.close();
  }

  @Test
  void openStartsTheStreamAndReturnsTheAddressOnceDataFlows() {
    String uri = manager.open(CameraId.FRONT_RGB);

    assertEquals("rtsp://127.0.0.1:8554/camera1", uri);
    assertTrue(services.calls().contains("start"));
    assertTrue(manager.isStreaming(CameraId.FRONT_RGB));

    CameraStreamInfo info = manager.getStreamInfo(CameraId.FRONT_RGB);
    assertEquals(StreamState.READY, info.state());
    assertEquals(StreamOwner.SDK, info.owner());
    assertTrue(info.available());
  }

  @Test
  void openingTwiceOnlyRaisesTheReferenceCount() {
    String first = manager.open(CameraId.FRONT_RGB);
    String second = manager.open(CameraId.FRONT_RGB);
    assertEquals(first, second);
    assertEquals(1, services.calls().stream().filter("start"::equals).count(), "one start call");
  }

  @Test
  void closeStopsTheStreamOnlyOnTheLastUser() {
    manager.open(CameraId.FRONT_RGB);
    manager.open(CameraId.FRONT_RGB);

    manager.close(CameraId.FRONT_RGB);
    assertTrue(manager.isStreaming(CameraId.FRONT_RGB));
    assertFalse(services.calls().contains("stop"));

    manager.close(CameraId.FRONT_RGB);
    assertFalse(manager.isStreaming(CameraId.FRONT_RGB));
    assertTrue(services.calls().contains("stop"));
    assertEquals(StreamState.STOPPED, manager.getStreamInfo(CameraId.FRONT_RGB).state());
  }

  @Test
  void closeLeavesTheStreamRunningWhileSomebodyElseIsWatching() {
    manager.open(CameraId.FRONT_RGB);
    services.setConsumers(1);

    manager.close(CameraId.FRONT_RGB);

    assertFalse(services.calls().contains("stop"), "must not interrupt another watcher");
    CameraStreamInfo info = manager.getStreamInfo(CameraId.FRONT_RGB);
    assertEquals(StreamState.STOPPED, info.state());
    assertTrue(info.message().contains("left running"), info.message());
  }

  @Test
  void stopStreamAlwaysStopsBothCameras() {
    manager.open(CameraId.FRONT_RGB);
    manager.stopStream(CameraId.FRONT_RGB);

    assertTrue(services.calls().contains("stop"));
    assertEquals(StreamState.STOPPED, manager.getStreamInfo(CameraId.FRONT_RGB).state());
    assertEquals(StreamState.STOPPED, manager.getStreamInfo(CameraId.REAR_RGB).state());
  }

  @Test
  void stateChangesArePublishedToSubscribers() {
    List<StreamEventKind> kinds = new ArrayList<>();
    manager.onStateChange(event -> kinds.add(event.kind()));

    manager.open(CameraId.FRONT_RGB);
    manager.close(CameraId.FRONT_RGB);

    assertEquals(List.of(StreamEventKind.READY, StreamEventKind.CLOSED), kinds);
  }

  @Test
  void openWithoutDataFailsWithNoData() {
    // The mock only reports a producer for camera1, so the rear camera never starts pushing.
    VideoStreamManager shortTimeout =
        new VideoStreamManager("127.0.0.1", services.endpoints(), 0.8, 100);
    try {
      VideoException error = assertThrows(VideoException.class,
          () -> shortTimeout.open(CameraId.REAR_RGB));
      assertEquals(LossReason.NO_DATA, error.reason());
      assertEquals(StreamState.ERROR, shortTimeout.getStreamInfo(CameraId.REAR_RGB).state());
    } finally {
      shortTimeout.close();
    }
  }

  @Test
  void unreachableControlPortFailsWithPortUnreachable() {
    manager.close();
    Endpoints dead = new Endpoints(1, 8554, 1);
    VideoStreamManager offline = new VideoStreamManager("127.0.0.1", dead, 1.0, 100);
    try {
      VideoException error = assertThrows(VideoException.class,
          () -> offline.open(CameraId.FRONT_RGB));
      assertEquals(LossReason.PORT_UNREACHABLE, error.reason());
    } finally {
      offline.close();
    }
  }
}
