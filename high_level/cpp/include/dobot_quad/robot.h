// Unified public robot facade: one Robot, one State/Motion/Config/Led/Video set.
#pragma once

#include <functional>
#include <string>

#include "dobot_quad/client/config.h"
#include "dobot_quad/client/error.h"
#include "dobot_quad/client/led.h"
#include "dobot_quad/client/motion.h"
#include "dobot_quad/client/robot.h"
#include "dobot_quad/client/state.h"
#include "dobot_quad/client/video.h"

namespace dobot_quad {

using State = client::State;
using Motion = client::Motion;
using Config = client::Config;
using Led = client::Led;
using Video = client::Video;
using Progress = client::Progress;
using Error = client::Error;
using ErrorCode = client::ErrorCode;
using client::to_string;
using Telemetry = client::Telemetry;
using MotionInfo = client::MotionInfo;
using VelocityStep = client::VelocityStep;
using BalanceStep = client::BalanceStep;
using Leg = client::Leg;
using Color = client::Color;
using LegColor = client::LegColor;

class Robot {
 public:
  explicit Robot(const std::string& address) : impl_(address) {}

  bool estop() { return impl_.estop(); }
  bool clear_estop() { return impl_.clear_estop(); }

  Error last_error() const { return impl_.last_error(); }

  State& state() { return impl_.state(); }
  Motion& motion() { return impl_.motion(); }
  Config& config() { return impl_.config(); }
  Led& led() { return impl_.led(); }
  Video& video() { return impl_.video(); }

  void enable_safety_ready() { impl_.enable_safety_ready(); }
  void on_progress(std::function<void(const Progress&)> callback) {
    impl_.on_progress(std::move(callback));
  }

 private:
  client::Robot impl_;
};

}  // namespace dobot_quad
