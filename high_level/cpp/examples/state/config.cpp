// Example 10: speed ratio and obstacle-avoidance configuration.
#include <iostream>

#include "dobot_quad/robot.h"

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  robot.enable_safety_ready();
  auto& config = robot.config();

  std::cout << "speed ratio: " << config.speed_ratio() << "\n";
  config.set_speed_ratio(10);
  std::cout << "speed ratio after set: " << config.speed_ratio() << "\n";

  config.set_obstacle_avoidance(true);
  std::cout << "obstacle avoidance: " << (config.obstacle_avoidance() ? "on" : "off") << "\n";
  return 0;
}
