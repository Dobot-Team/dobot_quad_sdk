#include "dobot_quad/client/video.h"

#include "video/video_manager.h"

namespace dobot_quad::client {

Video::Video(std::string host) : host_(std::move(host)) {}
Video::~Video() = default;

robot::video::Manager& Video::manager() {
  if (!manager_) {
    manager_ = std::make_unique<robot::video::Manager>(host_);
  }
  return *manager_;
}

}  // namespace dobot_quad::client
