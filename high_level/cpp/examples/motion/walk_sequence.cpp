// app_walk_sequence: fixed motion script over the client API.
// Usage: ./app_walk_sequence <robot-ip:port>
#include <iostream>

#include "dobot_quad/robot.h"

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "usage: app_walk_sequence <robot-ip:port>\n";
    return 2;
  }
  dobot_quad::Robot robot(argv[1]);
  auto& motion = robot.motion();

  bool ok = motion.walk_forward(0.5f);
  ok = ok && motion.rotate_left(90.0f);
  ok = ok && motion.walk_forward(0.3f);
  ok = ok && motion.rotate_right(45.0f);
  ok = ok && motion.balance_stand();
  std::cout << (ok ? "walk sequence done" : "walk sequence failed") << "\n";
  return ok ? 0 : 1;
}
