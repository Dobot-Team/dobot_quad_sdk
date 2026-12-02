#include <cmath>
#include <iostream>
#include <string>
#include <variant>

#include "dobot_quad/contracts/command.h"
#include "dobot_quad/contracts/sensor.h"
#include "dobot_quad/contracts/state.h"
#include "dobot_quad/contracts/trajectory.h"
#include "dobot_quad/contracts/version.h"
#include "test_util.h"

using namespace dobot_quad::contracts;

int main() {
  MotionCommand cmd;
  cmd.id = "c1";
  cmd.source = Source::kVoice;
  cmd.action = "walk_forward";
  cmd.params.push_back(Param{"distance", 0.5});
  const auto* distance = cmd.param("distance");
  CHECK(distance != nullptr);
  CHECK(std::get<double>(*distance) == 0.5);
  CHECK(cmd.param("missing") == nullptr);

  Trajectory traj;
  traj.seq = 1;
  traj.points = {{0.0, 0.0, 0.0, 0.0}, {0.1, 0.05, 0.0, 0.0}};
  traj.validate();
  CHECK_NEAR(traj.duration_s(), 0.1, 1e-12);

  CHECK_THROW([]() {
    Trajectory empty;
    empty.validate();
  }());

  CHECK_THROW(([]() {
    Trajectory bad;
    bad.points.resize(1);
    bad.points[0].x_m = std::nan("");
    bad.validate();
  }()));

  Frame frame;
  frame.camera = CameraId::kFrontRgb;
  frame.format = "jpeg";
  frame.width = 1;
  frame.height = 1;
  CHECK(frame.camera == CameraId::kFrontRgb);

  StateHealth health;
  CHECK(!health.ok());
  health.state = HealthState::kOk;
  CHECK(health.ok());

  TaskInfo info;
  info.state = TaskState::kRunning;
  CHECK(!info.terminal());
  info.state = TaskState::kSucceeded;
  CHECK(info.terminal());

  CHECK(std::string(kContractVersion) == "1.0.0");
  std::cout << "test_contracts: ok\n";
  return 0;
}
