// Example 11: leg LED color and brightness.
#include <iostream>

#include "dobot_quad/robot.h"

using dobot_quad::Color;
using dobot_quad::Leg;

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  robot.enable_safety_ready();
  auto& led = robot.led();

  led.set_leg(Leg::kFl, Color::kRed);
  led.set_legs({{Leg::kFl, 255, 0, 0, 255},
                {Leg::kFr, 0, 255, 0, 255},
                {Leg::kRl, 0, 0, 255, 255},
                {Leg::kRr, 255, 255, 0, 255}});
  led.set_all(Color::kCyan, 128);
  led.set_brightness(Leg::kFr, 32);
  led.turn_off(Leg::kRl);
  led.reset();
  std::cout << "LED demo complete." << "\n";
  return 0;
}
