// gRPC action backend: wraps a RobotClient-like object.
#pragma once

#include <memory>
#include <optional>
#include <string>

#include "dobot_quad/motion/backend.h"

namespace dobot_quad::motion {

// Narrow client interface so tests/apps do not need gRPC.
class ActionClient {
 public:
  virtual ~ActionClient() = default;

  virtual bool walk_forward(double distance) = 0;
  virtual bool walk_backward(double distance) = 0;
  virtual bool move_left(double distance) = 0;
  virtual bool move_right(double distance) = 0;
  virtual bool rotate_left(double angle) = 0;
  virtual bool rotate_right(double angle) = 0;
  virtual bool balance_stand() = 0;
  virtual bool passive() = 0;
  virtual bool wave() = 0;
  virtual bool velocity_sequence(const std::string& steps, bool stand_down_after) = 0;
  virtual bool balance_roll(double value, double duration) = 0;
  virtual bool balance_pitch(double value, double duration) = 0;
  virtual bool atomic_action(const std::string& action) = 0;
};

class ActionBackend : public MotionBackend {
 public:
  explicit ActionBackend(std::shared_ptr<ActionClient> client);

  contracts::TaskInfo start(const contracts::MotionCommand& command) override;
  std::optional<contracts::TaskInfo> cancel(const std::string& task_id) override;
  void stop(const std::string& reason) override;
  BackendStatus status() const override;
  void close() override;

 private:
  bool dispatch(const contracts::MotionCommand& command);

  std::shared_ptr<ActionClient> client_;
  bool busy_ = false;
  std::string current_;
  bool closed_ = false;
};

}  // namespace dobot_quad::motion
