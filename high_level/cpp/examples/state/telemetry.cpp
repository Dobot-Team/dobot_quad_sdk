// Example 5: print full robot telemetry.
#include <iomanip>
#include <iostream>
#include <vector>

#include "dobot_quad/robot.h"

namespace {

void print(const char* label, const std::vector<float>& values) {
  std::cout << label << ": [";
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i) std::cout << ", ";
    std::cout << std::fixed << std::setprecision(2) << values[i];
  }
  std::cout << "]\n";
}

}  // namespace

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  const auto t = robot.state().telemetry();
  std::cout << "Current state: " << t.state << "\n"
            << "Speed ratio: " << t.speed_ratio << "\n"
            << "Obstacle avoidance: " << (t.obstacle_avoidance ? "enabled" : "disabled") << "\n\n";
  print("Leg pos", t.jpos);
  print("Leg vel", t.jvel);
  print("Leg tau", t.jtau);
  print("Body pos", t.pos_body);
  print("Body vel", t.vel_body);
  print("Body acc", t.acc_body);
  print("Body omega", t.omega_body);
  std::cout << "Body rpy: [" << t.rpy[0] << ", " << t.rpy[1] << ", " << t.rpy[2] << "]\n";
  print("Contact left", t.contact_left);
  print("Contact right", t.contact_right);
  print("Contact vertical", t.contact_vertical);
  return 0;
}
