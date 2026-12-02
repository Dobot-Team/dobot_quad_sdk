#include "dobot_quad/client/config.h"

#include "transport.h"

namespace dobot_quad::client {

bool Config::set_speed_ratio(int ratio) {
  return transport_.set_speed_ratio(ratio).success();
}

int Config::speed_ratio() { return transport_.state().current_speed_ratio(); }

bool Config::set_obstacle_avoidance(bool enable) {
  return transport_.set_obstacle_avoidance(enable).success();
}

bool Config::obstacle_avoidance() {
  return transport_.state().obstacle_avoidance_enabled();
}

}  // namespace dobot_quad::client
