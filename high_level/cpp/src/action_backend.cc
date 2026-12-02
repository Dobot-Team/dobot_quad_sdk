#include "dobot_quad/motion/action_backend.h"

#include <cmath>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>

#include "dobot_quad/clock.h"

namespace dobot_quad::motion {
namespace {

double num_param(const contracts::MotionCommand& command, std::string_view key,
                 double fallback) {
  const auto* value = command.param(key);
  if (value == nullptr) {
    return fallback;
  }
  if (const auto* d = std::get_if<double>(value)) {
    return *d;
  }
  if (const auto* i = std::get_if<int64_t>(value)) {
    return static_cast<double>(*i);
  }
  if (const auto* b = std::get_if<bool>(value)) {
    return *b ? 1.0 : 0.0;
  }
  return fallback;
}

std::string str_param(const contracts::MotionCommand& command, std::string_view key,
                      const std::string& fallback = {}) {
  const auto* value = command.param(key);
  if (value == nullptr) {
    return fallback;
  }
  if (const auto* s = std::get_if<std::string>(value)) {
    return *s;
  }
  return fallback;
}

}  // namespace

ActionBackend::ActionBackend(std::shared_ptr<ActionClient> client) : client_(std::move(client)) {}

contracts::TaskInfo ActionBackend::start(const contracts::MotionCommand& command) {
  if (closed_) {
    throw std::runtime_error("action backend is closed");
  }
  if (busy_) {
    throw std::runtime_error("action backend is busy");
  }
  busy_ = true;
  current_ = command.id;
  contracts::TaskInfo info{command.id, contracts::TaskState::kRunning, "", dobot_quad::NowNs()};
  try {
    if (!dispatch(command)) {
      info.state = contracts::TaskState::kFailed;
      info.message = "backend action failed";
    } else {
      info.state = contracts::TaskState::kSucceeded;
    }
  } catch (const std::exception& exc) {
    info.state = contracts::TaskState::kFailed;
    info.message = exc.what();
  }
  busy_ = false;
  current_.clear();
  info.updated_ns = dobot_quad::NowNs();
  return info;
}

std::optional<contracts::TaskInfo> ActionBackend::cancel(const std::string& task_id) {
  if (task_id != current_) {
    return std::nullopt;
  }
  try {
    client_->passive();
  } catch (...) {
  }
  busy_ = false;
  current_.clear();
  return contracts::TaskInfo{task_id, contracts::TaskState::kCancelled, "", dobot_quad::NowNs()};
}

void ActionBackend::stop(const std::string& /*reason*/) {
  try {
    client_->passive();
  } catch (...) {
  }
  busy_ = false;
  current_.clear();
}

BackendStatus ActionBackend::status() const {
  return BackendStatus{"action", !closed_, busy_, current_};
}

void ActionBackend::close() {
  if (!closed_) {
    closed_ = true;
    stop("closed");
  }
}

bool ActionBackend::dispatch(const contracts::MotionCommand& command) {
  const auto& action = command.action;
  if (action == "walk_forward") {
    return client_->walk_forward(num_param(command, "distance", 0.5));
  }
  if (action == "walk_backward") {
    return client_->walk_backward(num_param(command, "distance", 0.5));
  }
  if (action == "move_left") {
    return client_->move_left(num_param(command, "distance", 0.5));
  }
  if (action == "move_right") {
    return client_->move_right(num_param(command, "distance", 0.5));
  }
  if (action == "rotate_left") {
    return client_->rotate_left(num_param(command, "angle", 90.0));
  }
  if (action == "rotate_right") {
    return client_->rotate_right(num_param(command, "angle", 90.0));
  }
  if (action == "stand") {
    return client_->balance_stand();
  }
  if (action == "passive") {
    return client_->passive();
  }
  if (action == "wave") {
    return client_->wave();
  }
  if (action == "velocity_sequence") {
    return client_->velocity_sequence(str_param(command, "steps"), false);
  }
  if (action == "balance_roll") {
    return client_->balance_roll(num_param(command, "value", 0.0),
                                 num_param(command, "duration", 1.0));
  }
  if (action == "balance_pitch") {
    return client_->balance_pitch(num_param(command, "value", 0.0),
                                  num_param(command, "duration", 1.0));
  }
  return client_->atomic_action(action);
}

}  // namespace dobot_quad::motion
