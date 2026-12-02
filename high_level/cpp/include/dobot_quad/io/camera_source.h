// Camera source protocol: latest frame + on-demand snapshot.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "dobot_quad/contracts/sensor.h"

namespace dobot_quad::io {

class CameraSource {
 public:
  virtual ~CameraSource() = default;

  virtual std::optional<contracts::Frame> latest(contracts::CameraId camera) const = 0;
  virtual std::optional<contracts::Frame> snapshot(contracts::CameraId camera,
                                                   double timeout_s = 1.0) = 0;
  virtual std::vector<contracts::CameraId> list_cameras() const = 0;
  virtual void close() {}
};

}  // namespace dobot_quad::io
