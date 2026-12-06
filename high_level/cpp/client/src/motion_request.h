// Pure request builders for the motion client.
//
// Kept out of motion.cc so request contents and argument boundaries can be
// tested without a gRPC channel. Rules:
//   - enum-like arguments (direction, gait, balance axis) throw
//     std::invalid_argument when they are not one of the documented values;
//   - numeric arguments are clamped to their documented range.
#pragma once

#include <string>

#include "grpc_service.pb.h"

namespace dobot_quad::client::detail {

grpc_comm::ExecuteSequenceRequest sequence_request(const std::string& name);
grpc_comm::Motion* add_motion(grpc_comm::ExecuteSequenceRequest& request,
                              const std::string& motion_id);
void add_float_param(grpc_comm::Motion* motion, const std::string& key, float value);
void add_int_param(grpc_comm::Motion* motion, const std::string& key, int value);
void add_string_param(grpc_comm::Motion* motion, const std::string& key,
                      const std::string& value);

// Direction: 0=front, 1=back, 2=left, 3=right.
int resolve_line_direction(int direction);
// Direction: 0=left, 1=right.
int resolve_rotate_direction(int direction);
// Direction name: "left" / "right" (case-insensitive, surrounding spaces ignored).
int resolve_rotate_name(const std::string& direction);

float clamp_distance(float value);       // [0, 3] m
float clamp_angle(float value);          // [0, 3600] deg
float clamp_signed_angle(float value);   // [-180, 180] deg
int clamp_turns(int value);              // [1, 10]
int clamp_ratio(int value);              // [10, 100]
float clamp_duration(float value);       // [0.5, 5] s
// axis: "pitch" / "yaw" / "roll" / "height".
float clamp_balance(float value, const std::string& axis);

grpc_comm::ExecuteSequenceRequest line_walk_request(int direction, float distance_m);
grpc_comm::ExecuteSequenceRequest rotation_request(int direction, float angle_deg);
// gait: walk / flying_trot / wheel_loco.
grpc_comm::ExecuteSequenceRequest velocity_request(const std::string& steps,
                                                  const std::string& gait,
                                                  bool stand_down_after);

}  // namespace dobot_quad::client::detail
