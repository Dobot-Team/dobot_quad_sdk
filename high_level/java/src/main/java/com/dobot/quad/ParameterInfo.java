package com.dobot.quad;

/** One motion parameter, rendered as the string the robot reported (accepted by reverse lookup). */
public record ParameterInfo(String key, String value) {

  public ParameterInfo {
    key = key == null ? "" : key;
    value = value == null ? "" : value;
  }
}
