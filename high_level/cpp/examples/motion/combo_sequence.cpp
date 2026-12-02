// Example 9: sequential combo of state and motion calls.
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
  ok = run("ready", [&] { return motion.ready(); }) && ok;
  ok = run("walk_forward 1.0m", [&] { return motion.walk_forward(1.0f); }) && ok;
  ok = run("walk_backward 1.0m", [&] { return motion.walk_backward(1.0f); }) && ok;
  ok = run("move_left 1.0m", [&] { return motion.move_left(1.0f); }) && ok;
  ok = run("move_right 1.0m", [&] { return motion.move_right(1.0f); }) && ok;
  ok = run("rotate_left 90deg", [&] { return motion.rotate_left(90.0f); }) && ok;
  ok = run("rotate_right 90deg", [&] { return motion.rotate_right(90.0f); }) && ok;
  ok = run("circle left", [&] { return motion.circle("left", 1); }) && ok;
  ok = run("balance_pitch 15deg", [&] { return motion.balance_pitch(15.0f, 2.0f); }) && ok;
  ok = run("balance_neutral", [&] { return motion.balance_neutral(); }) && ok;
  ok = run("wave", [&] { return motion.wave(); }) && ok;
  ok = run("stand_down", [&] { return motion.stand_down(); }) && ok;

  LogStep(ok ? "combo done" : "combo failed");
  return ok ? 0 : 1;
}
