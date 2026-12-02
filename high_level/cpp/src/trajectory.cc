#include "dobot_quad/motion/trajectory.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace dobot_quad::motion {
namespace {

double WrapAngle(double value) {
  while (value > M_PI) {
    value -= 2.0 * M_PI;
  }
  while (value < -M_PI) {
    value += 2.0 * M_PI;
  }
  return value;
}

}  // namespace

std::array<double, 3> MotionLimits::clamp(double vx, double vy, double vyaw) const {
  return {std::max(-max_vx, std::min(max_vx, vx)),
          std::max(-max_vy, std::min(max_vy, vy)),
          std::max(-max_vyaw, std::min(max_vyaw, vyaw))};
}

std::vector<VelocityStep> WaypointFollower::follow(const contracts::Trajectory& trajectory,
                                                    const MotionLimits& limits) const {
  if (!trajectory.valid || trajectory.points.size() < 2) {
    return {};
  }
  trajectory.validate();

  std::vector<VelocityStep> steps;
  std::array<double, 3> previous{0.0, 0.0, 0.0};
  for (std::size_t i = 1; i < trajectory.points.size(); ++i) {
    const auto& p0 = trajectory.points[i - 1];
    const auto& p1 = trajectory.points[i];
    const double dt = p1.t_s - p0.t_s;
    if (dt < limits.min_step_s) {
      continue;
    }
    double vx = (p1.x_m - p0.x_m) / dt;
    double vy = (p1.y_m - p0.y_m) / dt;
    double vyaw = WrapAngle(p1.yaw_rad - p0.yaw_rad) / dt;
    const auto limited = limits.clamp(vx, vy, vyaw);
    vx = limited[0];
    vy = limited[1];
    vyaw = limited[2];

    const double dv = std::hypot(vx - previous[0], vy - previous[1]);
    if (dv > limits.max_accel * dt && dv > 1e-9) {
      const double scale = limits.max_accel * dt / dv;
      vx = previous[0] + (vx - previous[0]) * scale;
      vy = previous[1] + (vy - previous[1]) * scale;
    }
    previous = {vx, vy, vyaw};
    steps.push_back(VelocityStep{vx, vy, vyaw, dt});
  }
  return steps;
}

std::optional<contracts::MotionCommand> WaypointFollower::to_command(
    const contracts::Trajectory& trajectory, const MotionLimits& limits,
    contracts::Source source) const {
  const auto steps = follow(trajectory, limits);
  if (steps.empty()) {
    return std::nullopt;
  }

  std::ostringstream payload;
  payload << std::fixed << std::setprecision(3);
  for (const auto& step : steps) {
    payload << step.vx << ',' << step.vy << ',' << step.vyaw << ',' << step.duration_s << ';';
  }

  contracts::MotionCommand command;
  command.id = "traj-" + std::to_string(trajectory.seq);
  command.source = source;
  command.kind = contracts::CommandKind::kVelocity;
  command.action = "velocity_sequence";
  command.params.push_back(contracts::Param{"steps", payload.str()});
  return command;
}

}  // namespace dobot_quad::motion
