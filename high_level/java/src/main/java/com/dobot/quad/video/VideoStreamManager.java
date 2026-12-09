package com.dobot.quad.video;

import com.google.gson.Gson;
import com.google.gson.JsonArray;
import com.google.gson.JsonElement;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;

import java.io.IOException;
import java.net.URI;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.time.Duration;
import java.util.ArrayList;
import java.util.EnumMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.TimeUnit;
import java.util.function.Consumer;

/**
 * Camera streaming control plane.
 *
 * <p>Same boundary as the C++/Python SDKs: {@link #open} switches the robot's stream on, waits until
 * data is really flowing and returns an RTSP address. Pulling and decoding are up to your player;
 * this class never opens a media connection.
 *
 * <p>Differences from the C++ {@code robot::video} module (see {@code COMPAT.md}): the Java client
 * does not restart a dropped stream yet. It reports the loss through {@link #onStateChange} and
 * leaves recovery to the caller.
 */
public final class VideoStreamManager implements AutoCloseable {

  private static final String USER_AGENT = "DobotQuadSDK/2.0.0 (java)";
  private static final Duration HTTP_TIMEOUT = Duration.ofSeconds(2);
  private static final double DEFAULT_OPEN_TIMEOUT_SECONDS = 15.0;
  private static final long DEFAULT_POLL_MILLIS = 400;
  private static final long SUPERVISOR_PERIOD_MS = 2_000;

  private final String host;
  private final Endpoints endpoints;
  private final double openTimeoutSeconds;
  private final long pollMillis;
  private final HttpClient http;
  private final Gson gson = new Gson();
  private final Map<CameraId, Entry> entries = new EnumMap<>(CameraId.class);
  private final Object lock = new Object();
  private final List<Consumer<StreamEvent>> listeners = new CopyOnWriteArrayList<>();
  private final ScheduledExecutorService supervisor;
  private volatile boolean closed;

  public VideoStreamManager(String host) {
    this(host, Endpoints.DEFAULT, DEFAULT_OPEN_TIMEOUT_SECONDS, DEFAULT_POLL_MILLIS);
  }

  public VideoStreamManager(String host, Endpoints endpoints) {
    this(host, endpoints, DEFAULT_OPEN_TIMEOUT_SECONDS, DEFAULT_POLL_MILLIS);
  }

  /**
   * @param openTimeoutSeconds how long {@link #open} waits for real data (tests use a short value)
   * @param pollMillis         probe period
   */
  public VideoStreamManager(String host, Endpoints endpoints, double openTimeoutSeconds,
                            long pollMillis) {
    if (host == null || host.isBlank()) {
      throw new IllegalArgumentException("host must not be empty");
    }
    this.host = host;
    this.endpoints = endpoints == null ? Endpoints.DEFAULT : endpoints;
    this.openTimeoutSeconds = openTimeoutSeconds;
    this.pollMillis = Math.max(50, pollMillis);
    this.http = HttpClient.newBuilder().connectTimeout(HTTP_TIMEOUT).build();
    this.supervisor = Executors.newSingleThreadScheduledExecutor(runnable -> {
      Thread thread = new Thread(runnable, "dobot-video-supervisor");
      thread.setDaemon(true);
      return thread;
    });
    supervisor.scheduleWithFixedDelay(this::supervise, SUPERVISOR_PERIOD_MS, SUPERVISOR_PERIOD_MS,
        TimeUnit.MILLISECONDS);
  }

  public String host() {
    return host;
  }

  public Endpoints endpoints() {
    return endpoints;
  }

  public List<CameraId> listCameras() {
    return List.of(CameraId.values());
  }

  /** RTSP address of this camera; does not touch the robot. */
  public String uri(CameraId camera) {
    return "rtsp://" + urlHost() + ":" + endpoints.rtspPort() + "/" + camera.rtspName();
  }

  /**
   * Start (or adopt) this camera's stream and block until data is really flowing.
   *
   * <p>Opening a camera that is already open only raises a reference count and returns the same
   * address.
   *
   * @throws VideoException {@code PORT_UNREACHABLE} when the robot cannot be reached,
   *                       {@code NO_DATA} when it never starts pushing
   */
  public String open(CameraId camera) {
    ensureOpen();
    synchronized (lock) {
      Entry entry = entry(camera);
      if (entry.state == StreamState.READY && entry.refCount > 0) {
        entry.refCount++;
        return entry.uri;
      }
      entry.state = StreamState.PREPARING;
      entry.reason = LossReason.NONE;
      entry.message = "";
      entry.refCount = 0;
    }

    Probe before = probe(camera);
    boolean preexisting = before.available && before.producerPresent;

    try {
      postStreaming("start");
    } catch (IOException | InterruptedException error) {
      if (error instanceof InterruptedException) {
        Thread.currentThread().interrupt();
      }
      fail(camera, LossReason.PORT_UNREACHABLE, "cannot reach streaming service: "
          + error.getMessage());
      throw new VideoException(LossReason.PORT_UNREACHABLE,
          "cannot reach streaming service on " + host + ":" + endpoints.gcontrollPort());
    }

    long deadline = System.nanoTime()
        + (long) (openTimeoutSeconds * 1_000_000_000.0);
    long previousBytes = -1;
    while (System.nanoTime() < deadline) {
      Probe sample = probe(camera);
      if (sample.available && sample.producerPresent && sample.bytesRecv > 0) {
        if (previousBytes >= 0 && sample.bytesRecv > previousBytes) {
          return succeed(camera, preexisting ? StreamOwner.EXTERNAL : StreamOwner.SDK);
        }
        previousBytes = sample.bytesRecv;
      }
      sleepQuietly(pollMillis);
    }
    fail(camera, LossReason.NO_DATA,
        "no data within " + openTimeoutSeconds + "s; check port " + endpoints.rtspPort());
    throw new VideoException(LossReason.NO_DATA,
        "camera " + camera.rtspName() + " did not start streaming within " + openTimeoutSeconds + "s");
  }

  private String succeed(CameraId camera, StreamOwner owner) {
    String uri;
    synchronized (lock) {
      Entry entry = entry(camera);
      entry.state = StreamState.READY;
      entry.owner = owner;
      entry.uri = uri(camera);
      entry.refCount = 1;
      entry.reason = LossReason.NONE;
      entry.message = "";
      uri = entry.uri;
    }
    emit(new StreamEvent(StreamEventKind.READY, camera, StreamState.PREPARING, StreamState.READY,
        LossReason.NONE, uri, ""));
    return uri;
  }

  /** Release one user of this camera; the stream is stopped only if nobody else is watching. */
  public void close(CameraId camera) {
    ensureOpen();
    synchronized (lock) {
      Entry entry = entry(camera);
      if (entry.state != StreamState.READY && entry.state != StreamState.PREPARING) {
        return;
      }
      if (entry.refCount > 1) {
        entry.refCount--;
        return;
      }
      entry.refCount = 0;
      entry.state = StreamState.STOPPING;
    }

    Probe probe = probe(camera);
    boolean othersWatching = probe.available && probe.consumerCount > 0;
    if (!othersWatching) {
      try {
        postStreaming("stop");
      } catch (IOException | InterruptedException error) {
        if (error instanceof InterruptedException) {
          Thread.currentThread().interrupt();
        }
        // The stream may be left running; the local state still becomes STOPPED.
      }
    }

    String message;
    synchronized (lock) {
      Entry entry = entry(camera);
      entry.state = StreamState.STOPPED;
      entry.reason = LossReason.CLOSED;
      entry.message = othersWatching
          ? "left running for " + probe.consumerCount + " other watcher(s)"
          : "stopped";
      entry.uri = "";
      message = entry.message;
    }
    emit(new StreamEvent(StreamEventKind.CLOSED, camera, StreamState.READY, StreamState.STOPPED,
        LossReason.CLOSED, "", message));
  }

  /** Release every camera. Never asks the robot to stop while somebody else is watching. */
  public void closeAll() {
    if (closed) {
      return;
    }
    for (CameraId camera : CameraId.values()) {
      close(camera);
    }
  }

  /**
   * Force the robot to stop pushing.
   *
   * <p>The robot has one switch for both cameras, so this also clears the local state of the other
   * camera.
   */
  public void stopStream(CameraId camera) {
    ensureOpen();
    try {
      postStreaming("stop");
    } catch (IOException | InterruptedException error) {
      if (error instanceof InterruptedException) {
        Thread.currentThread().interrupt();
      }
      throw new VideoException(LossReason.PORT_UNREACHABLE,
          "cannot reach streaming service: " + error.getMessage());
    }
    synchronized (lock) {
      for (CameraId each : CameraId.values()) {
        Entry entry = entry(each);
        entry.state = StreamState.STOPPED;
        entry.refCount = 0;
        entry.uri = "";
        entry.reason = LossReason.CLOSED;
        entry.message = "stopped by request";
      }
    }
    emit(new StreamEvent(StreamEventKind.CLOSED, camera, StreamState.READY, StreamState.STOPPED,
        LossReason.CLOSED, "", "stopped by request"));
  }

  public boolean isStreaming(CameraId camera) {
    synchronized (lock) {
      return entry(camera).state == StreamState.READY && !entry(camera).uri.isEmpty();
    }
  }

  public CameraStreamInfo getStreamInfo(CameraId camera) {
    synchronized (lock) {
      Entry entry = entry(camera);
      return new CameraStreamInfo(camera, entry.state, entry.owner, entry.uri, "H.264",
          entry.bitrateKbps, entry.reason, entry.message);
    }
  }

  /** Subscribes to stream events; the returned {@link Runnable} unsubscribes. */
  public Runnable onStateChange(Consumer<StreamEvent> listener) {
    listeners.add(listener);
    return () -> listeners.remove(listener);
  }

  /** Stops the supervisor thread and drops all local state (one stop request if streams are open). */
  @Override
  public void close() {
    if (closed) {
      return;
    }
    supervisor.shutdownNow();
    try {
      closeAll();
    } catch (RuntimeException ignored) {
      // Best effort on the way out.
    }
    closed = true;
  }

  // -- internals -------------------------------------------------------------

  private void ensureOpen() {
    if (closed) {
      throw new IllegalStateException("video manager is closed");
    }
  }

  private Entry entry(CameraId camera) {
    return entries.computeIfAbsent(camera, ignored -> new Entry());
  }

  private void fail(CameraId camera, LossReason reason, String message) {
    synchronized (lock) {
      Entry entry = entry(camera);
      entry.state = StreamState.ERROR;
      entry.reason = reason;
      entry.refCount = 0;
      entry.message = message;
    }
    emit(new StreamEvent(StreamEventKind.ERROR, camera, StreamState.PREPARING, StreamState.ERROR,
        reason, "", message));
  }

  private void emit(StreamEvent event) {
    for (Consumer<StreamEvent> listener : listeners) {
      try {
        listener.accept(event);
      } catch (RuntimeException ignored) {
        // A broken listener must not break the SDK.
      }
    }
  }

  /** Watches READY streams and reports a lost producer; it does not restart them. */
  private void supervise() {
    if (closed) {
      return;
    }
    List<CameraId> ready = new ArrayList<>();
    synchronized (lock) {
      for (CameraId camera : CameraId.values()) {
        Entry entry = entries.get(camera);
        if (entry != null && entry.state == StreamState.READY) {
          ready.add(camera);
        }
      }
    }
    for (CameraId camera : ready) {
      Probe probe = probe(camera);
      if (!probe.available) {
        continue;
      }
      if (!probe.producerPresent) {
        synchronized (lock) {
          Entry entry = entry(camera);
          entry.state = StreamState.ERROR;
          entry.reason = LossReason.EXTERNAL;
          entry.message = "stream stopped on the robot";
        }
        emit(new StreamEvent(StreamEventKind.LOST, camera, StreamState.READY, StreamState.ERROR,
            LossReason.EXTERNAL, "", "stream stopped on the robot"));
        continue;
      }
      long now = System.nanoTime();
      synchronized (lock) {
        Entry entry = entry(camera);
        if (entry.lastBytes >= 0 && entry.lastSampleNanos > 0) {
          double seconds = (now - entry.lastSampleNanos) / 1_000_000_000.0;
          if (seconds > 0) {
            entry.bitrateKbps = (float) ((probe.bytesRecv - entry.lastBytes) * 8.0 / seconds / 1000.0);
          }
        }
        entry.lastBytes = probe.bytesRecv;
        entry.lastSampleNanos = now;
      }
    }
  }

  private Probe probe(CameraId camera) {
    URI uri = URI.create("http://" + urlHost() + ":" + endpoints.go2rtcPort() + "/api/streams");
    try {
      HttpRequest request = HttpRequest.newBuilder(uri)
          .timeout(HTTP_TIMEOUT)
          .header("User-Agent", USER_AGENT)
          .GET()
          .build();
      HttpResponse<String> response = http.send(request, HttpResponse.BodyHandlers.ofString());
      if (response.statusCode() / 100 != 2) {
        return Probe.unavailable("HTTP " + response.statusCode());
      }
      JsonObject root = JsonParser.parseString(response.body()).getAsJsonObject();
      JsonElement element = root.get(camera.rtspName());
      if (element == null || !element.isJsonObject()) {
        // Camera missing from the answer means "no information", not "nobody is watching".
        return Probe.unavailable("camera missing from /api/streams");
      }
      JsonObject stream = element.getAsJsonObject();
      JsonArray producers = stream.getAsJsonArray("producers");
      JsonArray consumers = stream.getAsJsonArray("consumers");
      boolean producerPresent = producers != null && !producers.isEmpty();
      long bytes = 0;
      if (producers != null) {
        for (JsonElement producer : producers) {
          if (producer.isJsonObject()) {
            JsonElement counter = producer.getAsJsonObject().get("bytes_recv");
            if (counter != null) {
              bytes = Math.max(bytes, counter.getAsLong());
            }
          }
        }
      }
      int consumerCount = consumers == null ? 0 : consumers.size();
      return new Probe(true, producerPresent, bytes, consumerCount, "");
    } catch (IOException | InterruptedException | RuntimeException error) {
      if (error instanceof InterruptedException) {
        Thread.currentThread().interrupt();
      }
      return Probe.unavailable(error.getMessage());
    }
  }

  private void postStreaming(String action) throws IOException, InterruptedException {
    URI uri = URI.create("http://" + urlHost() + ":" + endpoints.gcontrollPort()
        + "/settings/streaming/" + action);
    HttpRequest request = HttpRequest.newBuilder(uri)
        .timeout(HTTP_TIMEOUT)
        .header("User-Agent", USER_AGENT)
        .POST(HttpRequest.BodyPublishers.noBody())
        .build();
    HttpResponse<Void> response = http.send(request, HttpResponse.BodyHandlers.discarding());
    if (response.statusCode() / 100 != 2) {
      throw new IOException("streaming " + action + " returned HTTP " + response.statusCode());
    }
  }

  private String urlHost() {
    return host.contains(":") ? "[" + host + "]" : host;
  }

  private static void sleepQuietly(long millis) {
    try {
      Thread.sleep(millis);
    } catch (InterruptedException interrupted) {
      Thread.currentThread().interrupt();
    }
  }

  private static final class Entry {
    StreamState state = StreamState.STOPPED;
    StreamOwner owner = StreamOwner.UNKNOWN;
    String uri = "";
    Float bitrateKbps;
    LossReason reason = LossReason.NONE;
    String message = "";
    int refCount;
    long lastBytes = -1;
    long lastSampleNanos;
  }

  private record Probe(boolean available, boolean producerPresent, long bytesRecv,
                       int consumerCount, String error) {

    static Probe unavailable(String error) {
      return new Probe(false, false, 0, 0, error == null ? "" : error);
    }
  }
}
