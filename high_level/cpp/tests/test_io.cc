#include <iostream>

#include "dobot_quad/contracts/sensor.h"
#include "support/io_fakes.h"
#include "test_util.h"

using namespace dobot_quad;
using namespace dobot_quad::contracts;

int main() {
  const auto base = NowNs();
  io::FakeStateSource state;
  CHECK(!state.latest().has_value());
  state.push(io::MakeRobotState(1, base + 10'000'000));
  state.push(io::MakeRobotState(2, base + 20'000'000));
  CHECK(state.latest()->seq == 2);
  CHECK(state.history(1).size() == 1);
  CHECK(state.history(1)[0].seq == 2);
  CHECK(state.health().ok());

  int callbacks = 0;
  auto sub = state.subscribe(10.0, [&](const RobotState&) { ++callbacks; });
  state.push(io::MakeRobotState(3, base + 200'000'000));
  CHECK(callbacks >= 1);
  sub->close();
  const int after_close = callbacks;
  state.push(io::MakeRobotState(4, base + 400'000'000));
  CHECK(callbacks == after_close);

  state.mark_stale();
  CHECK(!state.health().ok());

  io::FakeCameraSource camera;
  camera.push(io::MakeFrame(CameraId::kFrontDepth, 3, base));
  CHECK(camera.snapshot(CameraId::kFrontDepth).has_value());
  CHECK(!camera.snapshot(CameraId::kFrontRgb).has_value());
  CHECK(camera.list_cameras().size() == 1);

  io::FakeMicrophone mic;
  Utterance utterance;
  utterance.text = "hello";
  mic.push(utterance);
  CHECK(mic.listen()->text == "hello");
  CHECK(!mic.listen().has_value());

  io::FakeSpeaker speaker;
  speaker.play({1, 2, 3});
  CHECK(speaker.played.size() == 1);

  io::FakeVideo video;
  const auto uri = video.open(CameraId::kFrontRgb);
  CHECK(uri.rfind("rtsp://", 0) == 0);
  CHECK(video.is_streaming(CameraId::kFrontRgb));
  video.close(CameraId::kFrontRgb);
  CHECK(!video.is_streaming(CameraId::kFrontRgb));

  io::FakeLed led;
  CHECK(led.set_leg("FL", 1, 2, 3));
  CHECK(led.set_all("GREEN"));
  CHECK(led.off());
  CHECK(led.calls.size() == 3);

  std::cout << "test_io: ok\n";
  return 0;
}
