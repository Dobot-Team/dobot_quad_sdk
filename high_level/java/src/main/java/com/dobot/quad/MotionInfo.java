package com.dobot.quad;

import java.util.List;

/** One entry of {@link State#motions()}. */
public record MotionInfo(String id, String description, List<ParameterInfo> parameters) {

  public MotionInfo {
    id = id == null ? "" : id;
    description = description == null ? "" : description;
    parameters = List.copyOf(parameters);
  }
}
