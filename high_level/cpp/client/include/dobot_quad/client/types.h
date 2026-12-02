// Public value types for the client-facing API.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace dobot_quad::client {

struct ParameterInfo {
  std::string key;
  std::string value;
};

struct MotionInfo {
  std::string id;
  std::string description;
  std::vector<ParameterInfo> parameters;
};

struct Telemetry {
  std::string state;
  int speed_ratio = 0;
  bool obstacle_avoidance = false;
  std::string robot_type;

  std::vector<float> jpos;
  std::vector<float> jpos_des;
  std::vector<float> jvel;
  std::vector<float> jvel_des;
  std::vector<float> jtau;
  std::vector<float> jtau_des;

  std::array<float, 3> rpy{0.0f, 0.0f, 0.0f};
  std::vector<float> pos_body;
  std::vector<float> vel_body;
  std::vector<float> acc_body;
  std::vector<float> omega_body;

  std::vector<float> contact_left;
  std::vector<float> contact_right;
  std::vector<float> contact_vertical;
};

enum class Leg { kFl = 1, kFr = 2, kRl = 3, kRr = 4, kFillFront = 5, kFillBack = 6 };

enum class Color { kOff, kRed, kOrange, kYellow, kGreen, kCyan, kBlue, kPurple, kWhite };

struct Progress {
  int current_index = 0;
  int total_motions = 0;
  std::string motion_id;
  std::string state;
  bool is_final = false;
  bool success = false;
  std::string message;
};

struct VelocityStep {
  float vx = 0.0f;
  float vy = 0.0f;
  float vyaw = 0.0f;
  float duration = 1.0f;
};

struct BalanceStep {
  std::string id;
  float value = 0.0f;
  float duration = 2.0f;
  std::string mode = "dynamic";
};

struct LegColor {
  Leg leg = Leg::kFl;
  uint8_t r = 0;
  uint8_t g = 0;
  uint8_t b = 0;
  uint8_t brightness = 255;
};

}  // namespace dobot_quad::client
