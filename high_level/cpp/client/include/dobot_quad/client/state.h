// Query-side client API: motions, current state, telemetry.
#pragma once

#include <string>
#include <vector>

#include "dobot_quad/client/types.h"

namespace dobot_quad::client {

class Transport;

class State {
 public:
  explicit State(Transport& transport) : transport_(transport) {}

  std::vector<MotionInfo> motions();
  std::string name();
  Telemetry telemetry();
  std::string robot_type();
  bool is_quad();
  bool is_quad_wheel();

 private:
  Transport& transport_;
};

}  // namespace dobot_quad::client
