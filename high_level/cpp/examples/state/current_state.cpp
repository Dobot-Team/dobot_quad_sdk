// Example 2: get the current FSM state.
#include <iostream>

#include "dobot_quad/robot.h"

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  const auto state = robot.state().name();
  if (state.empty()) {
    const auto error = robot.last_error();
    std::cerr << "Failed to get state: " << dobot_quad::to_string(error.code);
    if (!error.message.empty()) std::cerr << " - " << error.message;
    std::cerr << "\n";
    return 1;
  }
  std::cout << "Current state: " << state << "\n";
  return 0;
}
