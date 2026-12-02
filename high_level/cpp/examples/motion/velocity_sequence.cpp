// Example 4: velocity sequence (walk / flying trot).
#include <iostream>
#include <string>

#include "dobot_quad/robot.h"
#include "common/progress.h"

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  robot.enable_safety_ready();
  robot.on_progress(PrintProgress);
  const std::string gait = (argc > 2 && std::string(argv[2]) == "2") ? "flying_trot" : "walk";
  const bool ok = robot.motion().velocity_sequence("0.5,0,0,2;0,0,0,1;", gait);
  std::cout << (ok ? "Done." : "Failed.") << "\n";
  return ok ? 0 : 1;
}
