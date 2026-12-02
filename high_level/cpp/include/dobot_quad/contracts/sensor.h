// Capability contracts: camera frames and utterances.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace dobot_quad::contracts {

enum class CameraId { kFrontRgb, kRearRgb, kFrontDepth, kRearDepth };

struct Frame {
  CameraId camera = CameraId::kFrontRgb;
  uint64_t seq = 0;
  int64_t stamp_ns = 0;
  std::string format;
  uint32_t width = 0;
  uint32_t height = 0;
  std::vector<uint8_t> payload;
};

struct Utterance {
  uint64_t seq = 0;
  int64_t stamp_ns = 0;
  std::string text;
  double duration_s = 0.0;
  std::vector<uint8_t> pcm;
};

}  // namespace dobot_quad::contracts
