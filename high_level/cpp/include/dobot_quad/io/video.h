// Video control-plane protocol (RTSP address; media stays outside the SDK).
#pragma once

#include <string>

#include "dobot_quad/contracts/sensor.h"

namespace dobot_quad::io {

class Video {
 public:
  virtual ~Video() = default;
  virtual std::string open(contracts::CameraId camera) = 0;
  virtual void close(contracts::CameraId camera) = 0;
  virtual bool is_streaming(contracts::CameraId camera) const = 0;
  virtual std::string uri(contracts::CameraId camera) const = 0;
};

}  // namespace dobot_quad::io
