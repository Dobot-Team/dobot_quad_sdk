#include "motion_request.h"

#include <algorithm>
#include <stdexcept>

namespace dobot_quad::client::detail {
namespace {

std::string normalize(std::string value) {
  const auto first = value.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return {};
  const auto last = value.find_last_not_of(" \t\r\n");
  value = value.substr(first, last - first + 1);
  std::transform(value.begin(), value.end(), value.begin(), ::tolower);
  return value;
}

}  // namespace

grpc_comm::ExecuteSequenceRequest sequence_request(const std::string& name) {
  grpc_comm::ExecuteSequenceRequest out;
  auto* sequence = out.mutable_sequence();
  sequence->set_sequence_id(name);
  sequence->set_sequence_name(name);
  out.set_immediate_start(true);
  return out;
}

grpc_comm::Motion* add_motion(grpc_comm::ExecuteSequenceRequest& request,
                              const std::string& motion_id) {
  auto* motion = request.mutable_sequence()->add_motions();
  motion->set_motion_id(motion_id);
  return motion;
}

void add_float_param(grpc_comm::Motion* motion, const std::string& key, float value) {
  auto* item = motion->add_parameters();
  item->set_key(key);
  item->set_float_value(value);
}

void add_int_param(grpc_comm::Motion* motion, const std::string& key, int value) {
  auto* item = motion->add_parameters();
  item->set_key(key);
  item->set_int_value(value);
}

void add_string_param(grpc_comm::Motion* motion, const std::string& key,
                      const std::string& value) {
  auto* item = motion->add_parameters();
  item->set_key(key);
  item->set_string_value(value);
}

int resolve_line_direction(int direction) {
  if (direction < 0 || direction > 3) {
    throw std::invalid_argument(
        "line_walk direction must be 0(front), 1(back), 2(left) or 3(right), got " +
        std::to_string(direction));
  }
  return direction;
}

int resolve_rotate_direction(int direction) {
  if (direction != 0 && direction != 1) {
    throw std::invalid_argument(
        "rotate direction must be 0(left) or 1(right), got " + std::to_string(direction));
  }
  return direction;
}

int resolve_rotate_name(const std::string& direction) {
  const auto norm = normalize(direction);
  if (norm == "left") return 0;
  if (norm == "right") return 1;
  throw std::invalid_argument("rotate direction must be \"left\" or \"right\", got \"" +
                              direction + "\"");
}

float clamp_distance(float value) { return std::max(0.0f, std::min(3.0f, value)); }
float clamp_angle(float value) { return std::max(0.0f, std::min(3600.0f, value)); }
float clamp_signed_angle(float value) { return std::max(-180.0f, std::min(180.0f, value)); }
int clamp_turns(int value) { return std::max(1, std::min(10, value)); }
int clamp_ratio(int value) { return std::max(10, std::min(100, value)); }
float clamp_duration(float value) { return std::max(0.5f, std::min(5.0f, value)); }

float clamp_balance(float value, const std::string& axis) {
  if (axis == "height") return std::max(-0.08f, std::min(0.0f, value));
  if (axis == "yaw") return std::max(-11.5f, std::min(11.5f, value));
  if (axis == "roll") return std::max(-17.0f, std::min(17.0f, value));
  return std::max(-11.5f, std::min(11.5f, value));
}

grpc_comm::ExecuteSequenceRequest line_walk_request(int direction, float distance_m) {
  const int resolved = resolve_line_direction(direction);
  auto req = sequence_request("line_walk");
  auto* motion = add_motion(req, "line_walk");
  add_int_param(motion, "direction", resolved);
  add_float_param(motion, "distance", clamp_distance(distance_m));
  return req;
}

grpc_comm::ExecuteSequenceRequest rotation_request(int direction, float angle_deg) {
  const int resolved = resolve_rotate_direction(direction);
  auto req = sequence_request("rotation");
  auto* motion = add_motion(req, "rotation");
  add_int_param(motion, "direction", resolved);
  add_float_param(motion, "angle", clamp_angle(angle_deg));
  return req;
}

grpc_comm::ExecuteSequenceRequest velocity_request(const std::string& steps,
                                                  const std::string& gait,
                                                  bool stand_down_after) {
  if (gait != "walk" && gait != "flying_trot" && gait != "wheel_loco") {
    throw std::invalid_argument("unknown gait: " + gait +
                                " (expected walk, flying_trot or wheel_loco)");
  }
  auto req = sequence_request("velocity_demo");
  auto* motion = add_motion(req, gait + "_velocity_seq");
  add_string_param(motion, "velocity_sequence", steps);
  if (stand_down_after) {
    add_motion(req, "stand_down");
  }
  return req;
}

}  // namespace dobot_quad::client::detail
