// One-stop client facade: transport + state + motion + config + LED + video.
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "dobot_quad/client/config.h"
#include "dobot_quad/client/error.h"
#include "dobot_quad/client/led.h"
#include "dobot_quad/client/motion.h"
#include "dobot_quad/client/state.h"
#include "dobot_quad/client/video.h"

namespace dobot_quad::client {

class Transport;

class Robot {
 public:
  explicit Robot(const std::string& address);
  ~Robot();

  Robot(const Robot&) = delete;
  Robot& operator=(const Robot&) = delete;

  // Software emergency stop: one passive call -> PASSIVE.
  // This is NOT a hardware e-stop; use the physical e-stop for safety.
  bool estop();

  // Second passive call leaves PASSIVE and returns to READY.
  // Only valid while the robot is in PASSIVE; returns false otherwise.
  bool clear_estop();

  // Last operation error; valid after any bool-returning call returns false.
  Error last_error() const;

  State& state();
  Motion& motion();
  Config& config();
  Led& led();
  Video& video();

  // Install Ctrl+C handler: on interrupt, return to ready before exit.
  void enable_safety_ready();
  void on_progress(std::function<void(const Progress&)> callback);

 private:
  std::unique_ptr<Transport> transport_;
  State state_;
  Motion motion_;
  Config config_;
  Led led_;
  Video video_;
};

}  // namespace dobot_quad::client
