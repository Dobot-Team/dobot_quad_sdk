package com.dobot.quad.video;

import com.google.gson.JsonArray;
import com.google.gson.JsonObject;
import com.sun.net.httpserver.HttpExchange;
import com.sun.net.httpserver.HttpServer;

import java.io.IOException;
import java.io.OutputStream;
import java.net.InetSocketAddress;
import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

/**
 * Test-only stand-in for the robot video stack, mirroring {@code test/python/mock_go2rtc.py}:
 * a go2rtc state endpoint with growing {@code bytes_recv} and a GControll switch with one global
 * start/stop for both cameras.
 */
final class MockVideoServices implements AutoCloseable {

  private final HttpServer go2rtc;
  private final HttpServer gcontroll;
  private final AtomicBoolean pushing = new AtomicBoolean(false);
  private final AtomicInteger consumers = new AtomicInteger(0);
  private final List<String> calls = new CopyOnWriteArrayList<>();
  private volatile long pushingSince = 0;

  MockVideoServices() throws IOException {
    go2rtc = HttpServer.create(new InetSocketAddress("127.0.0.1", 0), 0);
    go2rtc.createContext("/api/streams", this::handleStreams);
    go2rtc.start();

    gcontroll = HttpServer.create(new InetSocketAddress("127.0.0.1", 0), 0);
    gcontroll.createContext("/settings/streaming", this::handleStreaming);
    gcontroll.start();
  }

  Endpoints endpoints() {
    return new Endpoints(gcontroll.getAddress().getPort(), 8554, go2rtc.getAddress().getPort());
  }

  List<String> calls() {
    return calls;
  }

  void setConsumers(int count) {
    consumers.set(count);
  }

  @Override
  public void close() {
    go2rtc.stop(0);
    gcontroll.stop(0);
  }

  private void handleStreaming(HttpExchange exchange) throws IOException {
    String path = exchange.getRequestURI().getPath();
    String action = path.substring(path.lastIndexOf('/') + 1);
    calls.add(action);
    if (action.equals("start")) {
      if (!pushing.get()) {
        pushingSince = System.nanoTime();
      }
      pushing.set(true);
    } else if (action.equals("stop")) {
      pushing.set(false);
    }
    respond(exchange, 200, "ok");
  }

  private void handleStreams(HttpExchange exchange) throws IOException {
    JsonObject root = new JsonObject();
    root.add("camera1", streamJson());
    JsonObject rear = new JsonObject();
    rear.add("producers", new JsonArray());
    rear.add("consumers", new JsonArray());
    root.add("camera2", rear);
    respond(exchange, 200, root.toString());
  }

  private JsonObject streamJson() {
    JsonObject stream = new JsonObject();
    JsonArray producers = new JsonArray();
    if (pushing.get()) {
      JsonObject producer = new JsonObject();
      producer.addProperty("format_name", "rtsp");
      producer.addProperty("protocol", "rtsp+tcp");
      producer.addProperty("bytes_recv", bytesNow());
      producers.add(producer);
    }
    stream.add("producers", producers);

    JsonArray watchers = new JsonArray();
    for (int i = 0; i < consumers.get(); i++) {
      JsonObject watcher = new JsonObject();
      watcher.addProperty("remote_addr", "10.0.0." + (i + 1) + ":50000");
      watcher.addProperty("user_agent", "test-player");
      watchers.add(watcher);
    }
    stream.add("consumers", watchers);
    return stream;
  }

  private long bytesNow() {
    return (System.nanoTime() - pushingSince) / 1_000_000L * 300L;
  }

  private static void respond(HttpExchange exchange, int status, String body) throws IOException {
    byte[] bytes = body.getBytes(StandardCharsets.UTF_8);
    exchange.getResponseHeaders().add("Content-Type", "application/json");
    exchange.sendResponseHeaders(status, bytes.length);
    try (OutputStream out = exchange.getResponseBody()) {
      out.write(bytes);
    }
  }
}
