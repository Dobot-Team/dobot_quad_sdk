#include "dobot_quad/motion/balance.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace dobot_quad::motion {

BalanceController::BalanceController(BalanceConfig config) : config_(config) {}

std::optional<contracts::MotionCommand> BalanceController::tick(
    const contracts::RobotState& state, int64_t now_ns) {
  constexpr double kRadToDeg = 180.0 / M_PI;
  const double roll = state.imu.rpy_rad[0] * kRadToDeg;
  const double pitch = state.imu.rpy_rad[1] * kRadToDeg;
  const double err_roll = config_.target_roll_deg - roll;
  const double err_pitch = config_.target_pitch_deg - pitch;

  const bool use_roll = std::fabs(err_roll) >= std::fabs(err_pitch);
  const double error = use_roll ? err_roll : err_pitch;
  if (std::fabs(error) < config_.trigger_deg) {
    integral_ = 0.0;
    last_error_ = error;
    return std::nullopt;
  }
  if (now_ns - last_trigger_ns_ < static_cast<int64_t>(config_.cooldown_s * 1e9)) {
    return std::nullopt;
  }

  integral_ += error * config_.dt_s;
  const double derivative = (error - last_error_) / std::max(config_.dt_s, 1e-6);
  double output = config_.kp * error + config_.ki * integral_ + config_.kd * derivative;
  output = std::max(-config_.max_deg, std::min(config_.max_deg, output));
  last_error_ = error;
  last_trigger_ns_ = now_ns;

  contracts::MotionCommand command;
  command.id = "balance-" + std::to_string(now_ns);
  command.source = contracts::Source::kSafety;
  command.kind = contracts::CommandKind::kAction;
  command.action = use_roll ? "balance_roll" : "balance_pitch";
  command.params.push_back(contracts::Param{"value", output});
  command.params.push_back(contracts::Param{"duration", config_.duration_s});
  return command;
}

}  // namespace dobot_quad::motion
