// Example motion sequence: turn, walk, two dances, turn, then READY.
// Usage: ./motion_sequence <robot-ip:port>
// All commands use gRPC only.
#include <iostream>

#include "common/progress.h"
#include "dobot_quad/robot.h"

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  robot.enable_safety_ready();
  robot.on_progress(PrintProgress);

  LogStep("rotate 360deg (left)");
  bool ok = robot.motion().rotate(0, 360.0f);

  if (ok) {
    LogStep("walk forward 0.5m");
    ok = robot.motion().walk_forward(0.5f);
  }
  if (ok) {
    LogStep("dance: groove");
    ok = robot.motion().atomic("groove");
  }
  if (ok) {
    LogStep("dance: bounce");
    ok = robot.motion().atomic("bounce");
  }
  if (ok) {
    LogStep("rotate 360deg again (left)");
    ok = robot.motion().rotate(0, 360.0f);
  }
  if (ok) {
    LogStep("return to READY");
    ok = robot.motion().ready();
  }

  LogStep(ok ? "motion sequence done" : "motion sequence failed");
  return ok ? 0 : 1;
}
