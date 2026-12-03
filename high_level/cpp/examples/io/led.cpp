// Example 11: blink all leg LEDs.
#include <chrono>
#include <iostream>
#include <thread>

#include "dobot_quad/robot.h"

using dobot_quad::Color;

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  robot.enable_safety_ready();
  auto& led = robot.led();

  for (int i = 0; i < 5; ++i) {
    led.set_all(Color::kRed);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    led.set_all(Color::kBlue);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
  }
  led.reset();
  std::cout << "LED blink complete (5 cycles).\n";
  return 0;
}
