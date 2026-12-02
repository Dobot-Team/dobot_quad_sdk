// Microphone / speaker protocols.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "dobot_quad/contracts/sensor.h"

namespace dobot_quad::io {

class Microphone {
 public:
  virtual ~Microphone() = default;
  virtual std::optional<contracts::Utterance> listen(double timeout_s = 5.0) = 0;
  virtual void close() {}
};

class Speaker {
 public:
  virtual ~Speaker() = default;
  virtual void play(const std::vector<uint8_t>& pcm) = 0;
  virtual void close() {}
};

}  // namespace dobot_quad::io
