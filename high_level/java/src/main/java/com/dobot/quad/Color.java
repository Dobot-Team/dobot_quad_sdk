package com.dobot.quad;

/**
 * Predefined LED colors.
 *
 * <p>RGB values follow the C++ client ({@code led.cc}), which is also what the robot firmware expects:
 * orange is (255,128,0), purple is (128,0,255).
 */
public enum Color {
  OFF(0, 0, 0),
  RED(255, 0, 0),
  ORANGE(255, 128, 0),
  YELLOW(255, 255, 0),
  GREEN(0, 255, 0),
  CYAN(0, 255, 255),
  BLUE(0, 0, 255),
  PURPLE(128, 0, 255),
  WHITE(255, 255, 255);

  private final int r;
  private final int g;
  private final int b;

  Color(int r, int g, int b) {
    this.r = r;
    this.g = g;
    this.b = b;
  }

  public int red() {
    return r;
  }

  public int green() {
    return g;
  }

  public int blue() {
    return b;
  }
}
