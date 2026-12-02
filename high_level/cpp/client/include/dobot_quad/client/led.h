// Leg LED output API.
#pragma once

#include <map>
#include <vector>

#include "dobot_quad/client/types.h"

namespace dobot_quad::client {

class Transport;

class Led {
 public:
  explicit Led(Transport& transport) : transport_(transport) {}

  bool set_leg(Leg leg, uint8_t r, uint8_t g, uint8_t b, uint8_t brightness = 255);
  bool set_leg(Leg leg, Color color, uint8_t brightness = 255);
  bool set_legs(const std::vector<LegColor>& colors);
  bool set_all(Color color, uint8_t brightness = 255);
  bool set_brightness(Leg leg, uint8_t brightness);
  bool turn_off(Leg leg);
  bool reset(const std::vector<Leg>& legs = {});

 private:
  Transport& transport_;
  std::map<Leg, LegColor> cache_;
};

}  // namespace dobot_quad::client
