// Capability contracts: IMU / joints / robot state.
#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace dobot_quad::contracts {

struct Imu {
  uint64_t seq = 0;
  int64_t stamp_ns = 0;
  std::array<double, 4> quat_wxyz{1.0, 0.0, 0.0, 0.0};
  std::array<double, 3> gyro_rad_s{0.0, 0.0, 0.0};
  std::array<double, 3> accel_m_s2{0.0, 0.0, 0.0};
  std::array<double, 3> rpy_rad{0.0, 0.0, 0.0};
};

struct Joints {
  uint64_t seq = 0;
  int64_t stamp_ns = 0;
  std::vector<double> q_rad;
  std::vector<double> dq_rad_s;
  std::vector<double> tau_nm;
};

struct Battery {
  uint64_t seq = 0;
  int64_t stamp_ns = 0;
  double percent = 0.0;
  double voltage_v = 0.0;
  double current_a = 0.0;
  double temperature_c = 0.0;
};

struct RobotState {
  uint64_t seq = 0;
  int64_t stamp_ns = 0;
  Imu imu;
  Joints joints;
  Battery battery;
};

enum class HealthState { kOk, kStale, kLost };

struct StateHealth {
  HealthState state = HealthState::kLost;
  double rate_hz = 0.0;
  double jitter_ms = 0.0;
  int dropped = 0;
  int64_t last_stamp_ns = 0;

  [[nodiscard]] bool ok() const { return state == HealthState::kOk; }
};

}  // namespace dobot_quad::contracts
