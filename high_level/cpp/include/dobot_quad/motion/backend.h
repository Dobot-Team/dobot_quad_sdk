// Motion backend protocol: the only objects allowed to command the robot.
#pragma once

#include <optional>
#include <string>

#include "dobot_quad/contracts/command.h"

namespace dobot_quad::motion {

struct BackendStatus {
  std::string name;
  bool ready = true;
  bool busy = false;
  std::string current_task;
};

class MotionBackend {
 public:
  virtual ~MotionBackend() = default;

  virtual contracts::TaskInfo start(const contracts::MotionCommand& command) = 0;
  virtual std::optional<contracts::TaskInfo> cancel(const std::string& task_id) = 0;
  virtual void stop(const std::string& reason) = 0;
  virtual BackendStatus status() const = 0;
  virtual void close() {}
};

}  // namespace dobot_quad::motion
