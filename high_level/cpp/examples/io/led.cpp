// Example 11: multicolor blink on all leg LEDs.
#include <chrono>
#include <iostream>
#include <thread>

#include "dobot_quad/robot.h"

using dobot_quad::Color;

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  robot.enable_safety_ready();
  auto& led = robot.led();

  const Color colors[] = {Color::kRed, Color::kGreen, Color::kBlue, Color::kYellow,
                          Color::kCyan, Color::kPurple, Color::kWhite};
  for (int cycle = 0; cycle < 4; ++cycle) {
    for (Color color : colors) {
      led.set_all(color);
      std::this_thread::sleep_for(std::chrono::milliseconds(180));
    }
  }
  led.reset();
  std::cout << "LED multicolor blink complete (4 cycles).\n";
  return 0;
}
