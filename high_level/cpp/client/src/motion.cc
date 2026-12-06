#include "dobot_quad/client/motion.h"

#include <algorithm>
#include <chrono>
#include <map>
#include <optional>
#include <stdexcept>
#include <thread>

#include "motion_request.h"
#include "transport.h"

namespace dobot_quad::client {
namespace {

// Applies a temporary speed ratio and restores the previous one on scope exit,
// including when the motion throws. Restoring is quiet: it must not overwrite
// the motion result stored in Transport::last_error().
class SpeedRatioScope {
 public:
  SpeedRatioScope(Transport& transport, int ratio) : transport_(transport) {
    previous_ = transport_.state().current_speed_ratio();
    if (previous_ <= 0) previous_ = -1;
    transport_.set_speed_ratio(detail::clamp_ratio(ratio));
  }

  ~SpeedRatioScope() {
    if (previous_ > 0) transport_.set_speed_ratio(previous_, /*update_error=*/false);
  }

  SpeedRatioScope(const SpeedRatioScope&) = delete;
  SpeedRatioScope& operator=(const SpeedRatioScope&) = delete;

 private:
  Transport& transport_;
  int previous_ = -1;
};

std::string make_velocity_string(const std::vector<VelocityStep>& steps) {
  std::string result;
  for (const auto& step : steps) {
    result += std::to_string(step.vx) + "," + std::to_string(step.vy) + "," +
              std::to_string(step.vyaw) + "," + std::to_string(step.duration) + ";";
  }
  return result;
}

std::string lowercase(std::string value) {
  std::transform(value.begin(), value.end(), value.begin(), ::tolower);
  return value;
}

std::string balance_axis(const std::string& id) {
  if (id == "balance_height") return "height";
  if (id == "balance_roll") return "roll";
  if (id == "balance_yaw") return "yaw";
  if (id == "balance_neutral") return "neutral";
  if (id == "balance_pitch") return "pitch";
  throw std::invalid_argument("unknown balance motion: " + id);
}

}  // namespace

bool Motion::set_state(const std::string& state) {
  const auto resolved = state == "emergency" ? std::string("passive") : state;
  auto req = detail::sequence_request("switch_to_" + resolved);
  detail::add_motion(req, resolved);
  return transport_.execute(req, progress_);
}

bool Motion::set_state_delay(const std::string& state, double delay_s) {
  if (!set_state(state)) {
    return false;
  }
  std::this_thread::sleep_for(std::chrono::duration<double>(delay_s));
  return true;
}

bool Motion::passive() { return set_state_delay("passive", 2.0); }
bool Motion::ready() { return set_state_delay("ready", 2.0); }
bool Motion::stand_down() { return set_state_delay("stand_down", 2.0); }
bool Motion::balance_stand() { return set_state_delay("balance_stand", 2.0); }
bool Motion::walk() { return set_state_delay("walk", 2.0); }
bool Motion::rl() { return set_state_delay("rl", 2.0); }
bool Motion::flying_trot() { return set_state_delay("flying_trot", 2.0); }
bool Motion::wheel_loco() { return set_state_delay("wheel_loco", 2.0); }
bool Motion::drift() { return set_state_delay("drift", 2.0); }
bool Motion::change_mode() { return set_state("change_mode"); }
bool Motion::gongxi() { return set_state_delay("gongxi", 11.5); }
bool Motion::dance(int duration_sec) { return set_state_delay("dance0", std::max(1, std::min(14, duration_sec))); }
bool Motion::wave(int duration_sec) { return set_state_delay("wave", std::max(0, duration_sec)); }
bool Motion::wave_hand(int duration_sec) { return wave(duration_sec); }
bool Motion::jump() { return set_state_delay("jump", 3.0); }
bool Motion::recovery() { return set_state_delay("recovery", 4.0); }

bool Motion::atomic(const std::string& action) {
  static const std::map<std::string, double> sleeps = {
      {"twirl_jump", 2.0}, {"diag_step", 7.0}, {"hop_step", 4.0}, {"groove", 9.0},
      {"bounce", 7.0},     {"body_wave", 9.0}, {"hip_circle", 9.0}, {"head_circle", 9.0}};
  const auto name = lowercase(action);
  const auto it = sleeps.find(name);
  if (it == sleeps.end()) {
    throw std::invalid_argument("unknown atomic action: " + action);
  }
  return set_state_delay(name, it->second);
}

bool Motion::velocity_sequence(const std::string& steps, const std::string& gait,
                               int speed_ratio, bool stand_down_after) {
  auto req = detail::velocity_request(steps, gait, stand_down_after);
  std::optional<SpeedRatioScope> speed_scope;
  if (speed_ratio >= 0) {
    speed_scope.emplace(transport_, speed_ratio);
  }
  return transport_.execute(req, progress_);
}

bool Motion::velocity_sequence(const std::vector<VelocityStep>& steps, const std::string& gait,
                               int speed_ratio, bool stand_down_after) {
  return velocity_sequence(make_velocity_string(steps), gait, speed_ratio, stand_down_after);
}

bool Motion::line_walk(int direction, float distance_m, int speed_ratio) {
  auto req = detail::line_walk_request(direction, distance_m);
  std::optional<SpeedRatioScope> speed_scope;
  if (speed_ratio >= 0) {
    speed_scope.emplace(transport_, speed_ratio);
  }
  return transport_.execute(req, progress_);
}

bool Motion::walk_forward(float distance_m, int speed_ratio) { return line_walk(0, distance_m, speed_ratio); }
bool Motion::walk_backward(float distance_m, int speed_ratio) { return line_walk(1, distance_m, speed_ratio); }
bool Motion::move_left(float distance_m, int speed_ratio) { return line_walk(2, distance_m, speed_ratio); }
bool Motion::move_right(float distance_m, int speed_ratio) { return line_walk(3, distance_m, speed_ratio); }

bool Motion::rotate(int direction, float angle_deg) {
  auto req = detail::rotation_request(direction, angle_deg);
  return transport_.execute(req, progress_);
}

bool Motion::rotate(const std::string& direction, float angle_deg) {
  return rotate(detail::resolve_rotate_name(direction), angle_deg);
}
bool Motion::rotate_left(float angle_deg) { return rotate(0, angle_deg); }
bool Motion::rotate_right(float angle_deg) { return rotate(1, angle_deg); }

bool Motion::circle(const std::string& direction, int turns) {
  return rotate(detail::resolve_rotate_name(direction),
                360.0f * static_cast<float>(detail::clamp_turns(turns)));
}

bool Motion::rotate_walk(float angle_deg, float distance_m) {
  const auto angle = detail::clamp_signed_angle(angle_deg);
  const bool turned = angle >= 0.0f ? rotate(1, angle) : rotate(0, -angle);
  return turned && walk_forward(detail::clamp_distance(distance_m));
}

bool Motion::balance_motion(const std::string& id, float value, float duration,
                            const std::string& mode) {
  const auto axis = balance_axis(id);

  auto req = detail::sequence_request("balance");
  detail::add_motion(req, "balance_stand");
  auto* motion = detail::add_motion(req, id);
  float clamped = id == "balance_neutral" ? 0.0f : detail::clamp_balance(value, axis);
  if (axis == "yaw") clamped = -clamped;
  detail::add_float_param(motion, "value", clamped);
  detail::add_float_param(motion, "duration", detail::clamp_duration(duration));
  detail::add_string_param(motion, "mode", mode);
  return transport_.execute(req, progress_);
}

bool Motion::balance_pitch(float value, float duration, const std::string& mode) {
  return balance_motion("balance_pitch", value, duration, mode);
}
bool Motion::balance_yaw(float value, float duration, const std::string& mode) {
  return balance_motion("balance_yaw", value, duration, mode);
}
bool Motion::balance_roll(float value, float duration, const std::string& mode) {
  return balance_motion("balance_roll", value, duration, mode);
}
bool Motion::balance_height(float value, float duration, const std::string& mode) {
  return balance_motion("balance_height", value, duration, mode);
}
bool Motion::balance_neutral(float duration) {
  return balance_motion("balance_neutral", 0.0f, duration, "dynamic");
}

bool Motion::balance_sequence(const std::vector<BalanceStep>& steps) {
  auto req = detail::sequence_request("balance_seq");
  detail::add_motion(req, "balance_stand");
  for (const auto& step : steps) {
    const auto axis = balance_axis(step.id);

    auto* motion = detail::add_motion(req, step.id);
    float value = step.id == "balance_neutral" ? 0.0f : detail::clamp_balance(step.value, axis);
    if (axis == "yaw") value = -value;
    detail::add_float_param(motion, "value", value);
    detail::add_float_param(motion, "duration", detail::clamp_duration(step.duration));
    detail::add_string_param(motion, "mode", step.mode);
  }
  return transport_.execute(req, progress_);
}

bool Motion::pose_motion(const std::string& id, float duration, float roll, float pitch, float yaw,
                         float height) {
  auto req = detail::sequence_request("pose");
  detail::add_motion(req, "balance_stand");
  auto* motion = detail::add_motion(req, id);
  detail::add_float_param(motion, "roll", detail::clamp_balance(roll, "roll"));
  detail::add_float_param(motion, "pitch", detail::clamp_balance(pitch, "pitch"));
  detail::add_float_param(motion, "yaw", -detail::clamp_balance(yaw, "yaw"));
  detail::add_float_param(motion, "height", detail::clamp_balance(height, "height"));
  detail::add_float_param(motion, "duration", std::max(1.0f, std::min(5.0f, duration)));
  return transport_.execute(req, progress_);
}

bool Motion::dynamic_pose(float duration, float roll, float pitch, float yaw, float height) {
  return pose_motion("dynamic_pose", duration, roll, pitch, yaw, height);
}
bool Motion::static_pose(float duration, float roll, float pitch, float yaw, float height) {
  return pose_motion("static_pose", duration, roll, pitch, yaw, height);
}

void Motion::set_progress_callback(std::function<void(const Progress&)> callback) {
  progress_ = std::move(callback);
}

bool Motion::kill() {
  auto req = detail::sequence_request("kill");
  detail::add_motion(req, "kill_robot");
  return transport_.execute(req, progress_);
}

}  // namespace dobot_quad::client
