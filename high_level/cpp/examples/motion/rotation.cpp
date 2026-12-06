// Example 8: rotate in place and circle.
#include <exception>
#include <iostream>

#include "dobot_quad/robot.h"
#include "common/progress.h"

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  robot.enable_safety_ready();
  robot.on_progress(PrintProgress);
  const int direction = argc > 2 ? std::stoi(argv[2]) : 0;
  const float angle = argc > 3 ? std::stof(argv[3]) : 90.0f;

  try {
    const bool rotated = robot.motion().rotate(direction, angle);
    const bool circled = rotated && robot.motion().circle(direction == 0 ? "left" : "right", 1);
    std::cout << (rotated ? "rotate ok" : "rotate failed") << "\n"
              << (circled ? "circle ok" : "circle failed") << "\n";
    return circled ? 0 : 1;
  } catch (const std::exception& e) {
    std::cerr << "rotation: " << e.what() << "\n";
    return 2;
  }
}
