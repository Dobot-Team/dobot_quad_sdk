// Attitude balance behavior: IMU -> balance_roll / balance_pitch command.
#pragma once

#include <cstdint>
#include <optional>

#include "dobot_quad/contracts/command.h"
#include "dobot_quad/contracts/state.h"
#include "dobot_quad/motion/behavior.h"

namespace dobot_quad::motion {

struct BalanceConfig {
  double target_roll_deg = 0.0;
  double target_pitch_deg = 0.0;
  double trigger_deg = 3.0;
  double max_deg = 10.0;
  double kp = 0.8;
  double ki = 0.05;
  double kd = 0.0;
  double duration_s = 1.0;
  double cooldown_s = 1.0;
  double dt_s = 0.02;
};

class BalanceController : public Behavior {
 public:
  explicit BalanceController(BalanceConfig config = {});

  std::optional<contracts::MotionCommand> tick(const contracts::RobotState& state,
                                               int64_t now_ns) override;

  const std::string name = "balance";
  static constexpr int kPriority = 80;

 private:
  BalanceConfig config_;
  double integral_ = 0.0;
  double last_error_ = 0.0;
  int64_t last_trigger_ns_ = -1'000'000'000'000'000'000LL;
};

}  // namespace dobot_quad::motion
