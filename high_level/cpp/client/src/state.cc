#include "dobot_quad/client/state.h"

#include <sstream>

#include "transport.h"

namespace dobot_quad::client {
namespace {

std::string value_to_string(const grpc_comm::Parameter& parameter) {
  std::ostringstream out;
  switch (parameter.value_case()) {
    case grpc_comm::Parameter::kFloatValue: out << parameter.float_value(); break;
    case grpc_comm::Parameter::kIntValue: out << parameter.int_value(); break;
    case grpc_comm::Parameter::kBoolValue: out << (parameter.bool_value() ? "true" : "false"); break;
    case grpc_comm::Parameter::kStringValue: out << '"' << parameter.string_value() << '"'; break;
    default: out << "(unset)";
  }
  return out.str();
}

}  // namespace

std::vector<MotionInfo> State::motions() {
  const auto response = transport_.motions();
  std::vector<MotionInfo> result;
  if (!response.success()) {
    return result;
  }
  result.reserve(static_cast<std::size_t>(response.motions_size()));
  for (const auto& motion : response.motions()) {
    MotionInfo info;
    info.id = motion.motion_id();
    const auto description = response.descriptions().find(info.id);
    if (description != response.descriptions().end()) {
      info.description = description->second;
    }
    for (const auto& parameter : motion.parameters()) {
      info.parameters.push_back(ParameterInfo{parameter.key(), value_to_string(parameter)});
    }
    result.push_back(std::move(info));
  }
  return result;
}

std::string State::name() { return transport_.state().current_state(); }

std::string State::robot_type() { return transport_.state().robot_type(); }
bool State::is_quad() { return robot_type() == "miniQuad"; }
bool State::is_quad_wheel() { return robot_type() == "miniQuadW"; }

Telemetry State::telemetry() {
  const auto response = transport_.state();
  Telemetry out;
  if (!response.success()) {
    return out;
  }
  const auto& source = response.robot_state();
  out.state = response.current_state();
  out.speed_ratio = response.current_speed_ratio();
  out.obstacle_avoidance = response.obstacle_avoidance_enabled();
  out.robot_type = response.robot_type();

  const auto assign = [](std::vector<float>& target, const auto& field) {
    target.assign(field.begin(), field.end());
  };
  assign(out.jpos, source.jpos_leg());
  assign(out.jpos_des, source.jpos_leg_des());
  assign(out.jvel, source.jvel_leg());
  assign(out.jvel_des, source.jvel_leg_des());
  assign(out.jtau, source.jtau_leg());
  assign(out.jtau_des, source.jtau_leg_des());
  assign(out.pos_body, source.pos_body());
  assign(out.vel_body, source.vel_body());
  assign(out.acc_body, source.acc_body());
  assign(out.omega_body, source.omega_body());
  assign(out.contact_left, source.grf_left());
  assign(out.contact_right, source.grf_right());
  assign(out.contact_vertical, source.grf_vertical_filtered());

  const auto& rpy = source.ori_body();
  if (rpy.size() >= 3) {
    out.rpy = std::array<float, 3>{rpy[0], rpy[1], rpy[2]};
  }
  return out;
}

}  // namespace dobot_quad::client
