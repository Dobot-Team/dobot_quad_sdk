// app_balance_monitor: poll IMU and correct tilt with balance_roll.
// Usage: ./app_balance_monitor <robot-ip:port>
#include <chrono>
#include <iostream>
#include <thread>
#include <variant>

#include "dobot_quad/robot.h"
#include "dobot_quad/clock.h"
#include "dobot_quad/contracts/state.h"
#include "dobot_quad/motion/balance.h"

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "usage: app_balance_monitor <robot-ip:port>\n";
    return 2;
  }
  dobot_quad::Robot robot(argv[1]);
  dobot_quad::motion::BalanceConfig config;
  config.kp = 0.8;
  config.trigger_deg = 3.0;
  config.cooldown_s = 0.5;
  dobot_quad::motion::BalanceController controller(config);

  for (int i = 0; i < 20; ++i) {
    const auto telemetry = robot.state().telemetry();
    dobot_quad::contracts::RobotState state;
    state.stamp_ns = dobot_quad::NowNs();
    state.imu.rpy_rad = {telemetry.rpy[0], telemetry.rpy[1], telemetry.rpy[2]};
    const auto command = controller.tick(state, dobot_quad::NowNs());
    if (command) {
      const auto value = std::get<double>(*command->param("value"));
      const auto duration = std::get<double>(*command->param("duration"));
      const bool ok = command->action == "balance_roll"
                          ? robot.motion().balance_roll(static_cast<float>(value),
                                                        static_cast<float>(duration))
                          : robot.motion().balance_pitch(static_cast<float>(value),
                                                         static_cast<float>(duration));
      std::cout << command->action << " value=" << value << " -> " << (ok ? "ok" : "failed")
                << "\n";
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  return 0;
}
