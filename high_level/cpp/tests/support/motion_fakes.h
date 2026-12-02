// Fake action client / motion backend for demos and tests.
#pragma once

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "dobot_quad/clock.h"
#include "dobot_quad/motion/action_backend.h"
#include "dobot_quad/motion/backend.h"

namespace dobot_quad::motion {

class FakeActionClient : public ActionClient {
 public:
  bool walk_forward(double distance) override { calls.emplace_back("walk_forward:" + num(distance));  return true; }
  bool walk_backward(double distance) override { calls.emplace_back("walk_backward:" + num(distance));  return true; }
  bool move_left(double distance) override { calls.emplace_back("move_left:" + num(distance));  return true; }
  bool move_right(double distance) override { calls.emplace_back("move_right:" + num(distance));  return true; }
  bool rotate_left(double angle) override { calls.emplace_back("rotate_left:" + num(angle));  return true; }
  bool rotate_right(double angle) override { calls.emplace_back("rotate_right:" + num(angle));  return true; }
  bool balance_stand() override { calls.emplace_back("balance_stand");  return true; }
  bool passive() override { calls.emplace_back("passive");  return true; }
  bool wave() override { calls.emplace_back("wave");  return true; }
  bool velocity_sequence(const std::string& steps, bool stand_down_after) override {
    calls.emplace_back("velocity_sequence:" + steps + ":" + (stand_down_after ? "1" : "0"));
    return true;
  }
  bool balance_roll(double value, double duration) override {
    calls.emplace_back("balance_roll:" + num(value) + ":" + num(duration));
    return true;
  }
  bool balance_pitch(double value, double duration) override {
    calls.emplace_back("balance_pitch:" + num(value) + ":" + num(duration));
    return true;
  }
  bool atomic_action(const std::string& action) override {
    calls.emplace_back("atomic:" + action);
    return true;
  }

  std::vector<std::string> calls;

 private:
  static std::string num(double value) { return std::to_string(value); }
};

class FakeMotionBackend : public MotionBackend {
 public:
  explicit FakeMotionBackend(bool hold = false) : hold_(hold) {}

  contracts::TaskInfo start(const contracts::MotionCommand& command) override {
    if (closed_) {
      throw std::runtime_error("closed");
    }
    if (busy_) {
      throw std::runtime_error("busy");
    }
    started.push_back(command);
    busy_ = hold_;
    current_ = command.id;
    return {command.id, contracts::TaskState::kRunning, "", dobot_quad::NowNs()};
  }

  std::optional<contracts::TaskInfo> cancel(const std::string& task_id) override {
    if (task_id != current_) {
      return std::nullopt;
    }
    busy_ = false;
    current_.clear();
    return contracts::TaskInfo{task_id, contracts::TaskState::kCancelled, "", dobot_quad::NowNs()};
  }

  void stop(const std::string& reason) override {
    stopped.push_back(reason);
    busy_ = false;
    current_.clear();
  }

  BackendStatus status() const override {
    return BackendStatus{"fake", !closed_, busy_, current_};
  }

  void finish() {
    busy_ = false;
    current_.clear();
  }

  void close() override {
    closed_ = true;
    stop("closed");
  }

  std::vector<contracts::MotionCommand> started;
  std::vector<std::string> stopped;

 private:
  bool hold_;
  bool busy_ = false;
  bool closed_ = false;
  std::string current_;
};

}  // namespace dobot_quad::motion
