// Capability contracts: ego-frame trajectories.
#pragma once

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace dobot_quad::contracts {

struct Waypoint {
  double t_s = 0.0;
  double x_m = 0.0;
  double y_m = 0.0;
  double yaw_rad = 0.0;
};

struct Trajectory {
  uint64_t seq = 0;
  int64_t stamp_ns = 0;
  std::string frame_id = "base_link";
  bool valid = true;
  float confidence = 1.0F;
  std::vector<Waypoint> points;

  [[nodiscard]] double duration_s() const {
    return points.empty() ? 0.0 : points.back().t_s;
  }

  void validate(std::size_t max_points = 64) const {
    if (points.empty()) {
      throw std::invalid_argument("trajectory has no points");
    }
    if (points.size() > max_points) {
      throw std::invalid_argument("too many trajectory points");
    }
    if (!(confidence >= 0.0F && confidence <= 1.0F)) {
      throw std::invalid_argument("confidence out of range");
    }
    double last_t = -1e300;
    for (const auto& p : points) {
      if (!std::isfinite(p.t_s) || !std::isfinite(p.x_m) || !std::isfinite(p.y_m) ||
          !std::isfinite(p.yaw_rad)) {
        throw std::invalid_argument("trajectory point is not finite");
      }
      if (p.t_s < 0.0 || p.t_s <= last_t) {
        throw std::invalid_argument("trajectory time must be strictly increasing");
      }
      last_t = p.t_s;
    }
  }
};

}  // namespace dobot_quad::contracts
