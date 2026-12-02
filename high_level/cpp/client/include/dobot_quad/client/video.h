// Camera video API: RTSP address control (no media decoding).
#pragma once

#include <memory>
#include <string>

namespace robot::video {
class Manager;
}

namespace dobot_quad::client {

class Transport;

class Video {
 public:
  explicit Video(std::string host);
  ~Video();

  robot::video::Manager& manager();

 private:
  std::string host_;
  std::unique_ptr<robot::video::Manager> manager_;
};

}  // namespace dobot_quad::client
