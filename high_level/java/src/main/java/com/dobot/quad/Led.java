package com.dobot.quad;

import grpc_comm.GrpcService;

import java.util.ArrayList;
import java.util.EnumMap;
import java.util.List;
import java.util.Map;

/**
 * Leg LED output.
 *
 * <p>Wire contract kept from C++/Python: every {@code SetLeds} carries all four main legs in
 * FL/FR/RL/RR order, missing legs are filled from the client cache (or off), brightness is baked
 * into the RGB channels and the wire brightness field is always 255.
 */
public final class Led {

  private static final Leg[] MAIN_LEGS = {Leg.FL, Leg.FR, Leg.RL, Leg.RR};

  private final Transport transport;
  private final Map<Leg, LegColor> cache = new EnumMap<>(Leg.class);

  Led(Transport transport) {
    this.transport = transport;
  }

  public boolean setLeg(Leg leg, int r, int g, int b, int brightness) {
    return setLegs(List.of(new LegColor(leg, r, g, b, brightness)));
  }

  public boolean setLeg(Leg leg, int r, int g, int b) {
    return setLeg(leg, r, g, b, 255);
  }

  public boolean setLeg(Leg leg, Color color, int brightness) {
    return setLeg(leg, color.red(), color.green(), color.blue(), brightness);
  }

  public boolean setLeg(Leg leg, Color color) {
    return setLeg(leg, color, 255);
  }

  public boolean setLegs(List<LegColor> colors) {
    Map<Leg, LegColor> explicit = new EnumMap<>(Leg.class);
    for (LegColor color : colors) {
      if (!color.leg().isMainLeg()) {
        throw new IllegalArgumentException("LED fill lights are not supported");
      }
      validateChannel(color.r());
      validateChannel(color.g());
      validateChannel(color.b());
      validateChannel(color.brightness());
      explicit.put(color.leg(), color);
    }

    GrpcService.SetLedsRequest.Builder request = GrpcService.SetLedsRequest.newBuilder();
    for (Leg leg : MAIN_LEGS) {
      LegColor value = explicit.get(leg);
      if (value == null) {
        value = cache.getOrDefault(leg, new LegColor(leg, 0, 0, 0, 255));
      }
      cache.put(leg, value);

      request.addCommands(GrpcService.LedCommand.newBuilder()
          .setLeg(GrpcService.LegName.forNumber(leg.protoValue()))
          .setR(scale(value.r(), value.brightness()))
          .setG(scale(value.g(), value.brightness()))
          .setB(scale(value.b(), value.brightness()))
          .setBrightness(255));
    }
    return transport.setLeds(request.build());
  }

  public boolean setAll(Color color, int brightness) {
    List<LegColor> all = new ArrayList<>(MAIN_LEGS.length);
    for (Leg leg : MAIN_LEGS) {
      all.add(new LegColor(leg, color.red(), color.green(), color.blue(), brightness));
    }
    return setLegs(all);
  }

  public boolean setBrightness(Leg leg, int brightness) {
    LegColor current = cache.getOrDefault(leg, new LegColor(leg, 255, 255, 255, 255));
    return setLeg(leg, current.r(), current.g(), current.b(), brightness);
  }

  public boolean turnOff(Leg leg) {
    LegColor current = cache.getOrDefault(leg, new LegColor(leg, 0, 0, 0, 255));
    return setLeg(leg, 0, 0, 0, current.brightness());
  }

  /** Restores the robot's built-in lighting. Empty list = all four legs. */
  public boolean reset(List<Leg> legs) {
    List<Leg> targets = legs.isEmpty() ? List.of(MAIN_LEGS) : legs;
    GrpcService.ResetLedsRequest.Builder request = GrpcService.ResetLedsRequest.newBuilder();
    for (Leg leg : targets) {
      request.addLegs(GrpcService.LegName.forNumber(leg.protoValue()));
    }
    boolean ok = transport.resetLeds(request.build());
    if (ok) {
      if (legs.isEmpty()) {
        cache.clear();
      } else {
        targets.forEach(cache::remove);
      }
    }
    return ok;
  }

  public boolean reset() {
    return reset(List.of());
  }

  private static void validateChannel(int value) {
    if (value < 0 || value > 255) {
      throw new IllegalArgumentException("LED channel must be 0-255, got " + value);
    }
  }

  private static int scale(int channel, int brightness) {
    return (channel * brightness + 127) / 255;
  }
}
