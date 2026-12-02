// Example 6: batch balance motions in one RPC.
#include <iostream>

#include "dobot_quad/robot.h"
#include "common/progress.h"

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  robot.enable_safety_ready();
  robot.on_progress(PrintProgress);
  const bool ok = robot.motion().balance_sequence({
      {"balance_pitch", 15.0f, 2.0f, "dynamic"},
      {"balance_pitch", -15.0f, 2.5f, "static"},
      {"balance_yaw", 20.0f, 2.0f, "dynamic"},
      {"balance_roll", 15.0f, 2.0f, "dynamic"},
      {"balance_height", -0.05f, 2.0f, "dynamic"},
      {"balance_neutral", 0.0f, 0.5f, "dynamic"},
  });
  std::cout << (ok ? "Done." : "Failed.") << "\n";
  return ok ? 0 : 1;
}
