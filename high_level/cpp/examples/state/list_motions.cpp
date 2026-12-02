// Example 1: list available motions and parameters.
#include <iostream>

#include "dobot_quad/robot.h"

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  const auto motions = robot.state().motions();
  if (motions.empty()) {
    const auto error = robot.last_error();
    std::cerr << "Failed to get motions: " << dobot_quad::to_string(error.code);
    if (!error.message.empty()) std::cerr << " - " << error.message;
    std::cerr << "\n";
    return 1;
  }
  std::cout << "Available motions (" << motions.size() << "):\n";
  for (const auto& motion : motions) {
    std::cout << "  [" << motion.id << "]";
    if (!motion.description.empty()) {
      std::cout << " - " << motion.description;
    }
    std::cout << "\n";
    for (const auto& parameter : motion.parameters) {
      std::cout << "      " << parameter.key << ": " << parameter.value << "\n";
    }
  }
  return 0;
}
