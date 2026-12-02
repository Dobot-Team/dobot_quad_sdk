// Leg LED protocol.
#pragma once

#include <string>

namespace dobot_quad::io {

class Led {
 public:
  virtual ~Led() = default;
  virtual bool set_leg(const std::string& leg, int r, int g, int b, int brightness = -1) = 0;
  virtual bool set_all(const std::string& color, int brightness = 255) = 0;
  virtual bool off() = 0;
};

}  // namespace dobot_quad::io
