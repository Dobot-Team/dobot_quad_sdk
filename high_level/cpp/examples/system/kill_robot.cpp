// Emergency shutdown: ask for confirmation, then send the kill sequence.
#include <iostream>
#include <string>

#include "dobot_quad/robot.h"

int main(int argc, char** argv) {
  std::cout << "Kill robot controller? (y/N): ";
  std::string confirm;
  std::cin >> confirm;
  if (confirm != "y" && confirm != "Y") {
    std::cout << "Aborted.\n";
    return 0;
  }
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  return robot.motion().kill() ? 0 : 1;
}
