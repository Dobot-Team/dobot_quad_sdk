#include <cmath>
#include <iostream>
#include <memory>
#include <variant>

#include "support/io_fakes.h"
#include "dobot_quad/motion/action_backend.h"
#include "dobot_quad/motion/balance.h"
#include "support/motion_fakes.h"
#include "dobot_quad/motion/trajectory.h"
#include "test_util.h"

using namespace dobot_quad;
using namespace dobot_quad::contracts;
using namespace dobot_quad::motion;

int main() {
  Trajectory traj;
  traj.seq = 1;
  traj.points = {{0.0, 0.0, 0.0, 0.0}, {0.2, 0.5, 0.0, 0.0}};

  WaypointFollower follower;
  MotionLimits fast;
  fast.max_accel = 100.0;
  auto steps = follower.follow(traj, fast);
  CHECK(steps.size() == 1);
  CHECK_NEAR(steps[0].vx, 0.5, 1e-9);
  CHECK_NEAR(steps[0].duration_s, 0.2, 1e-9);

  MotionLimits slow;
  slow.max_vx = 10.0;
  slow.max_accel = 1.0;
  steps = follower.follow(traj, slow);
  CHECK_NEAR(steps[0].vx, 0.2, 1e-9);

  Trajectory invalid;
  invalid.valid = false;
  CHECK(follower.follow(invalid, fast).empty());

  const auto command = follower.to_command(traj, fast);
  CHECK(command.has_value());
  CHECK(command->action == "velocity_sequence");
  CHECK(command->param("steps") != nullptr);

  auto state = io::MakeRobotState(1, NowNs(), 5.0 * M_PI / 180.0);
  BalanceConfig config;
  config.kp = 0.8;
  config.ki = 0.0;
  config.kd = 0.0;
  config.trigger_deg = 3.0;
  BalanceController balance(config);
  const auto balance_cmd = balance.tick(state, 0);
  CHECK(balance_cmd.has_value());
  CHECK(balance_cmd->action == "balance_roll");
  CHECK_NEAR(std::get<double>(*balance_cmd->param("value")), -4.0, 1e-6);

  auto client = std::make_shared<FakeActionClient>();
  ActionBackend backend(client);
  MotionCommand walk;
  walk.id = "walk-1";
  walk.source = Source::kDemo;
  walk.action = "walk_forward";
  walk.params.push_back(Param{"distance", 0.7});
  const auto info = backend.start(walk);
  CHECK(info.state == TaskState::kSucceeded);
  CHECK(client->calls.size() == 1);
  CHECK(client->calls[0].rfind("walk_forward:", 0) == 0);
  CHECK(!backend.status().busy);



  std::cout << "test_motion: ok\n";
  return 0;
}
