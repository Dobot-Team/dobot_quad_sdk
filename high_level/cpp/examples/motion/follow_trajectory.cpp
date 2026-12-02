// app_follow_trajectory: 8-point trajectory -> velocity chunks -> client.
// Usage: ./app_follow_trajectory <robot-ip:port>
#include <iomanip>
#include <iostream>

#include "dobot_quad/robot.h"
#include "dobot_quad/motion/trajectory.h"

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "usage: app_follow_trajectory <robot-ip:port>\n";
    return 2;
  }
  dobot_quad::contracts::Trajectory trajectory;
  trajectory.seq = 1;
  for (int i = 0; i < 8; ++i) {
    trajectory.points.push_back({i * 0.1, i * 0.05, 0.0, 0.0});
  }

  dobot_quad::motion::WaypointFollower follower;
  const auto steps = follower.follow(trajectory, {});
  std::cout << "trajectory: " << trajectory.points.size() << " points, "
            << trajectory.duration_s() << "s\n";
  for (const auto& step : steps) {
    std::cout << "  vx=" << std::fixed << std::setprecision(2) << step.vx
              << " dt=" << step.duration_s << "\n";
  }

  std::vector<dobot_quad::VelocityStep> commands;
  commands.reserve(steps.size());
  for (const auto& step : steps) {
    commands.push_back({static_cast<float>(step.vx), static_cast<float>(step.vy),
                        static_cast<float>(step.vyaw), static_cast<float>(step.duration_s)});
  }

  dobot_quad::Robot robot(argv[1]);
  const bool ok = robot.motion().velocity_sequence(commands);
  std::cout << (ok ? "trajectory done" : "trajectory failed") << "\n";
  return ok ? 0 : 1;
}
