// Monotonic-ish wall clock in nanoseconds (system_clock for cross-process logs).
#pragma once

#include <chrono>
#include <cstdint>

namespace dobot_quad {

inline int64_t NowNs() {
  return std::chrono::duration_cast<std::chrono::nanoseconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

}  // namespace dobot_quad
