// Behavior protocol: periodic producers of commands (balance, trajectory).
#pragma once

#include <cstdint>
#include <optional>

#include "dobot_quad/contracts/command.h"
#include "dobot_quad/contracts/state.h"

namespace dobot_quad::motion {

class Behavior {
 public:
  virtual ~Behavior() = default;
  virtual std::optional<contracts::MotionCommand> tick(const contracts::RobotState& state,
                                                       int64_t now_ns) = 0;
};

}  // namespace dobot_quad::motion
