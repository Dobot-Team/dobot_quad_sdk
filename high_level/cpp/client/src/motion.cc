#include "dobot_quad/client/motion.h"

#include <algorithm>
#include <chrono>
#include <map>
#include <stdexcept>
#include <thread>

#include "transport.h"

namespace dobot_quad::client {
namespace {

grpc_comm::ExecuteSequenceRequest request(const std::string& name) {
  grpc_comm::ExecuteSequenceRequest out;
  auto* sequence = out.mutable_sequence();
  sequence->set_sequence_id(name);
  sequence->set_sequence_name(name);
  out.set_immediate_start(true);
  return out;
}

void param(grpc_comm::Motion* motion, const std::string& key, float value) {
  auto* item = motion->add_parameters();
  item->set_key(key);
  item->set_float_value(value);
}

void param(grpc_comm::Motion* motion, const std::string& key, int value) {
  auto* item = motion->add_parameters();
  item->set_key(key);
  item->set_int_value(value);
}

void param(grpc_comm::Motion* motion, const std::string& key, const std::string& value) {
  auto* item = motion->add_parameters();
  item->set_key(key);
  item->set_string_value(value);
}

float clamp_distance(float value) { return std::max(0.0f, std::min(3.0f, value)); }
float clamp_angle(float value) { return std::max(0.0f, std::min(3600.0f, value)); }
float clamp_signed_angle(float value) { return std::max(-180.0f, std::min(180.0f, value)); }
int clamp_turns(int value) { return std::max(1, std::min(10, value)); }
int clamp_ratio(int value) { return std::max(10, std::min(100, value)); }

float clamp_balance(float value, const std::string& axis) {
  if (axis == "height") return std::max(-0.08f, std::min(0.0f, value));
  if (axis == "yaw") return std::max(-11.5f, std::min(11.5f, value));
  if (axis == "roll") return std::max(-17.0f, std::min(17.0f, value));
  return std::max(-11.5f, std::min(11.5f, value));
}

float clamp_duration(float value) { return std::max(0.5f, std::min(5.0f, value)); }

std::string make_velocity_string(const std::vector<VelocityStep>& steps) {
  std::string result;
  for (const auto& step : steps) {
    result += std::to_string(step.vx) + "," + std::to_string(step.vy) + "," +
              std::to_string(step.vyaw) + "," + std::to_string(step.duration) + ";";
  }
  return result;
}

std::string normalize(std::string value) {
  std::transform(value.begin(), value.end(), value.begin(), ::tolower);
  return value;
}

}  // namespace

bool Motion::set_state(const std::string& state) {
  const auto resolved = state == "emergency" ? std::string("passive") : state;
  auto req = request("switch_to_" + resolved);
  req.mutable_sequence()->add_motions()->set_motion_id(resolved);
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
bool Motion::handstand() { return set_state_delay("handstand", 2.0); }
bool Motion::change_mode() { return set_state("change_mode"); }
bool Motion::gongxi() { return set_state_delay("gongxi", 11.5); }
bool Motion::dance(int duration_sec) { return set_state_delay("dance0", std::max(1, std::min(14, duration_sec))); }
bool Motion::wave(int duration_sec) { return set_state_delay("wave", std::max(0, duration_sec)); }
bool Motion::wave_hand(int duration_sec) { return wave(duration_sec); }
bool Motion::jump() { return set_state_delay("jump", 3.0); }
bool Motion::backflip() { return set_state_delay("backflip", 2.0); }
bool Motion::recovery() { return set_state_delay("recovery", 4.0); }

bool Motion::atomic(const std::string& action) {
  static const std::map<std::string, double> sleeps = {
      {"twirl_jump", 2.0}, {"diag_step", 7.0}, {"hop_step", 4.0}, {"groove", 9.0},
      {"bounce", 7.0},     {"body_wave", 9.0}, {"hip_circle", 9.0}, {"head_circle", 9.0}};
  const auto name = normalize(action);
  const auto it = sleeps.find(name);
  if (it == sleeps.end()) {
    throw std::invalid_argument("unknown atomic action: " + action);
  }
  return set_state_delay(name, it->second);
}

bool Motion::velocity_sequence(const std::string& steps, const std::string& gait,
                               int speed_ratio, bool stand_down_after) {
  if (gait != "walk" && gait != "flying_trot" && gait != "wheel_loco") {
    throw std::invalid_argument("unknown gait: " + gait);
  }
  int previous = -1;
  if (speed_ratio >= 0) {
    previous = transport_.state().current_speed_ratio();
    if (previous <= 0) previous = -1;
    transport_.set_speed_ratio(clamp_ratio(speed_ratio));
  }
  auto req = request("velocity_demo");
  auto* motion = req.mutable_sequence()->add_motions();
  motion->set_motion_id(gait + "_velocity_seq");
  param(motion, "velocity_sequence", steps);
  if (stand_down_after) {
    req.mutable_sequence()->add_motions()->set_motion_id("stand_down");
  }
  const bool ok = transport_.execute(req, progress_);
  if (previous >= 0) {
    transport_.set_speed_ratio(previous);
  }
  return ok;
}

bool Motion::velocity_sequence(const std::vector<VelocityStep>& steps, const std::string& gait,
                               int speed_ratio, bool stand_down_after) {
  return velocity_sequence(make_velocity_string(steps), gait, speed_ratio, stand_down_after);
}

bool Motion::line_walk(int direction, float distance_m, int speed_ratio) {
  int previous = -1;
  if (speed_ratio >= 0) {
    previous = transport_.state().current_speed_ratio();
    if (previous <= 0) previous = -1;
    transport_.set_speed_ratio(clamp_ratio(speed_ratio));
  }
  auto req = request("line_walk");
  auto* motion = req.mutable_sequence()->add_motions();
  motion->set_motion_id("line_walk");
  param(motion, "direction", direction);
  param(motion, "distance", clamp_distance(distance_m));
  const bool ok = transport_.execute(req, progress_);
  if (previous >= 0) {
    transport_.set_speed_ratio(previous);
  }
  return ok;
}

bool Motion::walk_forward(float distance_m, int speed_ratio) { return line_walk(0, distance_m, speed_ratio); }
bool Motion::walk_backward(float distance_m, int speed_ratio) { return line_walk(1, distance_m, speed_ratio); }
bool Motion::move_left(float distance_m, int speed_ratio) { return line_walk(2, distance_m, speed_ratio); }
bool Motion::move_right(float distance_m, int speed_ratio) { return line_walk(3, distance_m, speed_ratio); }

bool Motion::rotate(int direction, float angle_deg) {
  auto req = request("rotation");
  auto* motion = req.mutable_sequence()->add_motions();
  motion->set_motion_id("rotation");
  param(motion, "direction", direction == 1 ? 1 : 0);
  param(motion, "angle", clamp_angle(angle_deg));
  return transport_.execute(req, progress_);
}

bool Motion::rotate(const std::string& direction, float angle_deg) {
  const auto norm = normalize(direction);
  if (norm == "left") return rotate(0, angle_deg);
  if (norm == "right") return rotate(1, angle_deg);
  throw std::invalid_argument("rotate direction must be \"left\" or \"right\"");
}
bool Motion::rotate_left(float angle_deg) { return rotate(0, angle_deg); }
bool Motion::rotate_right(float angle_deg) { return rotate(1, angle_deg); }

bool Motion::circle(const std::string& direction, int turns) {
  const auto norm = normalize(direction);
  return rotate(norm == "right" ? 1 : 0, 360.0f * clamp_turns(turns));
}

bool Motion::rotate_walk(float angle_deg, float distance_m) {
  const auto angle = clamp_signed_angle(angle_deg);
  const bool turned = angle >= 0.0f ? rotate(1, angle) : rotate(0, -angle);
  return turned && walk_forward(clamp_distance(distance_m));
}

bool Motion::balance_motion(const std::string& id, float value, float duration,
                            const std::string& mode) {
  std::string axis = "pitch";
  if (id == "balance_height") axis = "height";
  else if (id == "balance_roll") axis = "roll";
  else if (id == "balance_yaw") axis = "yaw";
  else if (id == "balance_neutral") axis = "neutral";
  else if (id != "balance_pitch") throw std::invalid_argument("unknown balance motion: " + id);

  auto req = request("balance");
  auto* sequence = req.mutable_sequence();
  sequence->add_motions()->set_motion_id("balance_stand");
  auto* motion = sequence->add_motions();
  motion->set_motion_id(id);
  float clamped = id == "balance_neutral" ? 0.0f : clamp_balance(value, axis);
  if (axis == "yaw") clamped = -clamped;
  param(motion, "value", clamped);
  param(motion, "duration", clamp_duration(duration));
  param(motion, "mode", mode);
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
  auto req = request("balance_seq");
  auto* sequence = req.mutable_sequence();
  sequence->add_motions()->set_motion_id("balance_stand");
  for (const auto& step : steps) {
    std::string axis = "pitch";
    if (step.id == "balance_height") axis = "height";
    else if (step.id == "balance_roll") axis = "roll";
    else if (step.id == "balance_yaw") axis = "yaw";
    else if (step.id == "balance_neutral") axis = "neutral";
    else if (step.id != "balance_pitch") throw std::invalid_argument("unknown balance motion: " + step.id);

    auto* motion = sequence->add_motions();
    motion->set_motion_id(step.id);
    float value = step.id == "balance_neutral" ? 0.0f : clamp_balance(step.value, axis);
    if (axis == "yaw") value = -value;
    param(motion, "value", value);
    param(motion, "duration", clamp_duration(step.duration));
    param(motion, "mode", step.mode);
  }
  return transport_.execute(req, progress_);
}

bool Motion::pose_motion(const std::string& id, float duration, float roll, float pitch, float yaw,
                         float height) {
  auto req = request("pose");
  auto* sequence = req.mutable_sequence();
  sequence->add_motions()->set_motion_id("balance_stand");
  auto* motion = sequence->add_motions();
  motion->set_motion_id(id);
  param(motion, "roll", clamp_balance(roll, "roll"));
  param(motion, "pitch", clamp_balance(pitch, "pitch"));
  param(motion, "yaw", -clamp_balance(yaw, "yaw"));
  param(motion, "height", clamp_balance(height, "height"));
  param(motion, "duration", std::max(1.0f, std::min(5.0f, duration)));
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
  auto req = request("kill");
  req.mutable_sequence()->add_motions()->set_motion_id("kill_robot");
  return transport_.execute(req, progress_);
}

}  // namespace dobot_quad::client
