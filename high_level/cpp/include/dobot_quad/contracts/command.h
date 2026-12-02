// Capability contracts: commands and task results.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace dobot_quad::contracts {

enum class Source { kEstop, kSafety, kSkill, kVoice, kDemo, kApp };
enum class CommandKind { kAction, kVelocity, kMode, kStop };

using ParamValue = std::variant<double, int64_t, std::string, bool>;

struct Param {
  std::string key;
  ParamValue value;
};

struct MotionCommand {
  std::string id;
  Source source = Source::kApp;
  CommandKind kind = CommandKind::kAction;
  std::string action;
  std::vector<Param> params;
  int64_t created_ns = 0;

  [[nodiscard]] const ParamValue* param(std::string_view key) const {
    for (const auto& p : params) {
      if (p.key == key) {
        return &p.value;
      }
    }
    return nullptr;
  }
};

enum class TaskState { kPending, kRunning, kSucceeded, kFailed, kCancelled };

struct TaskInfo {
  std::string task_id;
  TaskState state = TaskState::kPending;
  std::string message;
  int64_t updated_ns = 0;

  [[nodiscard]] bool terminal() const {
    return state == TaskState::kSucceeded || state == TaskState::kFailed ||
           state == TaskState::kCancelled;
  }
};

}  // namespace dobot_quad::contracts
