// Way-point trajectory to velocity conversion (pure math).
#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

#include "dobot_quad/contracts/command.h"
#include "dobot_quad/contracts/trajectory.h"

namespace dobot_quad::motion {

struct MotionLimits {
  double max_vx = 0.5;
  double max_vy = 0.3;
  double max_vyaw = 0.6;
  double max_accel = 1.0;
  double min_step_s = 0.02;

  [[nodiscard]] std::array<double, 3> clamp(double vx, double vy, double vyaw) const;
};

struct VelocityStep {
  double vx = 0.0;
  double vy = 0.0;
  double vyaw = 0.0;
  double duration_s = 0.0;
};

class WaypointFollower {
 public:
  [[nodiscard]] std::vector<VelocityStep> follow(const contracts::Trajectory& trajectory,
                                                 const MotionLimits& limits = {}) const;

  [[nodiscard]] std::optional<contracts::MotionCommand> to_command(
      const contracts::Trajectory& trajectory, const MotionLimits& limits = {},
      contracts::Source source = contracts::Source::kSkill) const;
};

}  // namespace dobot_quad::motion
