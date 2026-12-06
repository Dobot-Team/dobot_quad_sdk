// Motion API: state switching, locomotion, velocity, balance, choreography.
//
// Argument contract:
//   - direction / gait / action names: invalid values throw std::invalid_argument;
//   - distance, angle, speed ratio, turns, duration: clamped to the documented
//     range, never rejected;
//   - a false return means the transport or the robot failed; see Robot::last_error().
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "dobot_quad/client/types.h"

namespace dobot_quad::client {

class Transport;

class Motion {
 public:
  explicit Motion(Transport& transport) : transport_(transport) {}

  // State switching.
  bool set_state(const std::string& state);
  bool passive();
  bool ready();
  bool stand_down();
  bool balance_stand();
  bool walk();
  bool rl();
  bool flying_trot();
  bool wheel_loco();
  bool drift();
  bool change_mode();
  bool gongxi();
  bool dance(int duration_sec = 13);
  bool wave(int duration_sec = 5);
  bool wave_hand(int duration_sec = 5);
  bool jump();
  bool recovery();

  // Choreography.
  bool atomic(const std::string& action);

  // Velocity / locomotion.
  bool velocity_sequence(const std::string& steps, const std::string& gait = "walk",
                         int speed_ratio = -1, bool stand_down_after = true);
  bool velocity_sequence(const std::vector<VelocityStep>& steps, const std::string& gait = "walk",
                         int speed_ratio = -1, bool stand_down_after = true);
  bool line_walk(int direction, float distance_m, int speed_ratio = -1);
  bool walk_forward(float distance_m, int speed_ratio = -1);
  bool walk_backward(float distance_m, int speed_ratio = -1);
  bool move_left(float distance_m, int speed_ratio = -1);
  bool move_right(float distance_m, int speed_ratio = -1);
  bool rotate(int direction, float angle_deg);
  bool rotate(const std::string& direction, float angle_deg);
  bool rotate_left(float angle_deg);
  bool rotate_right(float angle_deg);
  bool circle(const std::string& direction, int turns);
  bool rotate_walk(float angle_deg, float distance_m);

  // Balance / pose.
  bool balance_pitch(float value, float duration = 2.0f, const std::string& mode = "dynamic");
  bool balance_yaw(float value, float duration = 2.0f, const std::string& mode = "dynamic");
  bool balance_roll(float value, float duration = 2.0f, const std::string& mode = "dynamic");
  bool balance_height(float value, float duration = 2.0f, const std::string& mode = "dynamic");
  bool balance_neutral(float duration = 0.5f);
  bool balance_sequence(const std::vector<BalanceStep>& steps);
  bool dynamic_pose(float duration, float roll_deg, float pitch_deg, float yaw_deg, float height_m);
  bool static_pose(float duration, float roll_deg, float pitch_deg, float yaw_deg, float height_m);

  // Test/maintenance.
  bool kill();

  // Called for each ExecuteSequence progress update (same thread).
  void set_progress_callback(std::function<void(const Progress&)> callback);

 private:
  bool set_state_delay(const std::string& state, double delay_s);
  bool balance_motion(const std::string& id, float value, float duration, const std::string& mode);
  bool pose_motion(const std::string& id, float duration, float roll, float pitch, float yaw,
                   float height);

  Transport& transport_;
  std::function<void(const Progress&)> progress_;
};

}  // namespace dobot_quad::client
