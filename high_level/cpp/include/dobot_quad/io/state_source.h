// State source protocol: latest value + history + downsampled subscription.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "dobot_quad/contracts/state.h"

namespace dobot_quad::io {

class Subscription {
 public:
  virtual ~Subscription() = default;
  virtual void close() = 0;
};

class StateSource {
 public:
  virtual ~StateSource() = default;

  virtual std::optional<contracts::RobotState> latest() const = 0;
  virtual std::vector<contracts::RobotState> history(std::size_t n) const = 0;
  virtual std::shared_ptr<Subscription> subscribe(
      double hz, std::function<void(const contracts::RobotState&)> callback) = 0;
  virtual contracts::StateHealth health() const = 0;
  virtual void close() {}
};

}  // namespace dobot_quad::io
