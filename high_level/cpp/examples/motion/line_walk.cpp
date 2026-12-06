// Example 7: walk in a straight line only.
#include <exception>
#include <iostream>

#include "common/progress.h"
#include "dobot_quad/robot.h"

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  robot.enable_safety_ready();
  robot.on_progress(PrintProgress);
  const int direction = argc > 2 ? std::stoi(argv[2]) : 0;
  const float distance = argc > 3 ? std::stof(argv[3]) : 0.5f;

  LogStep("line_walk start");
  try {
    const bool walked = robot.motion().line_walk(direction, distance);
    LogStep(walked ? "line_walk ok" : "line_walk failed");
    return walked ? 0 : 1;
  } catch (const std::exception& e) {
    std::cerr << "line_walk: " << e.what() << "\n";
    return 2;
  }
}
