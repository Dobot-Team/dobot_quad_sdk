// Example walk sequence: forward, turn left, forward, turn right, balance stand.
// Usage: ./walk_sequence [robot-ip:port]
// Requires gRPC and a robot/mock. Each call is a finite gRPC motion.
#include <iostream>
#include <string>

#include "common/progress.h"
#include "dobot_quad/robot.h"

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  robot.enable_safety_ready();
  robot.on_progress(PrintProgress);
  auto& motion = robot.motion();

  auto run = [&](const char* name, auto&& fn) {
    LogStep(std::string("start ") + name);
    const bool ok = fn();
    LogStep(std::string(name) + (ok ? " ok" : " failed"));
    return ok;
  };

  bool ok = true;
  ok = run("walk_forward 0.5m", [&] { return motion.walk_forward(0.5f); }) && ok;
  ok = run("rotate_left 90deg", [&] { return motion.rotate_left(90.0f); }) && ok;
  ok = run("walk_forward 0.3m", [&] { return motion.walk_forward(0.3f); }) && ok;
  ok = run("rotate_right 45deg", [&] { return motion.rotate_right(45.0f); }) && ok;
  ok = run("balance_stand", [&] { return motion.balance_stand(); }) && ok;

  LogStep(ok ? "walk sequence done" : "walk sequence failed");
  return ok ? 0 : 1;
}
