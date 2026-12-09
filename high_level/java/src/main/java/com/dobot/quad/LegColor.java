package com.dobot.quad;

/**
 * One leg light entry for a batch {@code SetLeds} call.
 *
 * @param brightness 0-255, applied by scaling the RGB channels before they go on the wire
 */
public record LegColor(Leg leg, int r, int g, int b, int brightness) {

  public LegColor {
    if (leg == null) {
      throw new NullPointerException("leg");
    }
  }

  public static LegColor of(Leg leg, int r, int g, int b) {
    return new LegColor(leg, r, g, b, 255);
  }

  public static LegColor of(Leg leg, Color color, int brightness) {
    return new LegColor(leg, color.red(), color.green(), color.blue(), brightness);
  }
}
