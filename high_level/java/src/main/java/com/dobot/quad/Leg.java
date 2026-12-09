package com.dobot.quad;

/** Leg and fill-light identifiers (wire values match proto {@code LegName}). */
public enum Leg {
  FL(1),
  FR(2),
  RL(3),
  RR(4),
  FILL_FRONT(5),
  FILL_BACK(6);

  private final int protoValue;

  Leg(int protoValue) {
    this.protoValue = protoValue;
  }

  public int protoValue() {
    return protoValue;
  }

  /** True for the four main leg lights (fill lights are rejected by the LED set APIs). */
  public boolean isMainLeg() {
    return this == FL || this == FR || this == RL || this == RR;
  }

  public static Leg fromProto(int value) {
    for (Leg leg : values()) {
      if (leg.protoValue == value) {
        return leg;
      }
    }
    throw new IllegalArgumentException("unknown leg value: " + value);
  }
}
