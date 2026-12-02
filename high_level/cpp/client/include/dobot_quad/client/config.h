// Runtime configuration: speed ratio and obstacle avoidance.
#pragma once

namespace dobot_quad::client {

class Transport;

class Config {
 public:
  explicit Config(Transport& transport) : transport_(transport) {}

  bool set_speed_ratio(int ratio);
  int speed_ratio();
  bool set_obstacle_avoidance(bool enable);
  bool obstacle_avoidance();

 private:
  Transport& transport_;
};

}  // namespace dobot_quad::client
