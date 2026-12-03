// Example 12: start a camera stream and keep it open for a player.
#include <iostream>
#include <string>

#include "dobot_quad/robot.h"
#include "video/video_manager.h"

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  auto& video = robot.video().manager();
  try {
    const auto uri = video.open(robot::video::CameraId::FrontRgb);
    std::cout << "RTSP address: " << uri << "\n"
              << "Play it in another terminal, for example:\n"
              << "  ffplay -rtsp_transport tcp '" << uri << "'\n"
              << "or open the URI in VLC.\n"
              << "Press Enter to close the stream..." << std::endl;
    std::cin.get();
    video.close_all();
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "video error: " << error.what() << "\n";
    return 1;
  }
}
