// Software stop and recovery; this is not a hardware e-stop.
// Usage: ./estop <robot-ip:port>
#include <iostream>

#include "dobot_quad/robot.h"

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "usage: estop <robot-ip:port>\n";
    return 2;
  }
  dobot_quad::Robot robot(argv[1]);

  const bool stopped = robot.estop();
  std::cout << "estop -> " << (stopped ? "ok" : "failed")
            << " state=" << robot.state().name() << "\n";

  const bool cleared = robot.clear_estop();
  std::cout << "clear_estop -> " << (cleared ? "ok" : "failed")
            << " state=" << robot.state().name() << "\n";

  if (cleared) {
    const bool ready = robot.motion().set_state("ready");
    std::cout << "ready -> " << (ready ? "ok" : "failed")
              << " state=" << robot.state().name() << "\n";
  }
  return (stopped && cleared) ? 0 : 1;
}
