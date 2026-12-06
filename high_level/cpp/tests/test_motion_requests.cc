// Request-shape and argument-boundary tests for the motion client.
// No gRPC channel: the builders are pure functions.
#include <cmath>
#include <iostream>
#include <string>

#include "motion_request.h"
#include "test_util.h"

namespace detail = dobot_quad::client::detail;

namespace {

const grpc_comm::Parameter* find_param(const grpc_comm::Motion& motion, const std::string& key) {
  for (int i = 0; i < motion.parameters_size(); ++i) {
    if (motion.parameters(i).key() == key) {
      return &motion.parameters(i);
    }
  }
  return nullptr;
}

int int_param(const grpc_comm::Motion& motion, const std::string& key) {
  const auto* item = find_param(motion, key);
  CHECK(item != nullptr);
  CHECK(item->has_int_value());
  return item->int_value();
}

float float_param(const grpc_comm::Motion& motion, const std::string& key) {
  const auto* item = find_param(motion, key);
  CHECK(item != nullptr);
  CHECK(item->has_float_value());
  return item->float_value();
}

std::string string_param(const grpc_comm::Motion& motion, const std::string& key) {
  const auto* item = find_param(motion, key);
  CHECK(item != nullptr);
  CHECK(item->has_string_value());
  return item->string_value();
}

}  // namespace

int main() {
  // --- shared request shell -------------------------------------------------
  {
    const auto req = detail::sequence_request("demo");
    CHECK(req.sequence().sequence_id() == "demo");
    CHECK(req.sequence().sequence_name() == "demo");
    CHECK(req.immediate_start());
    CHECK(req.sequence().motions_size() == 0);

    auto built = detail::sequence_request("demo");
    auto* motion = detail::add_motion(built, "stand_down");
    CHECK(motion != nullptr);
    CHECK(built.sequence().motions_size() == 1);
    CHECK(built.sequence().motions(0).motion_id() == "stand_down");
    detail::add_int_param(motion, "direction", 2);
    detail::add_float_param(motion, "distance", 1.5f);
    detail::add_string_param(motion, "mode", "dynamic");
    CHECK(int_param(built.sequence().motions(0), "direction") == 2);
    CHECK_NEAR(float_param(built.sequence().motions(0), "distance"), 1.5, 1e-6);
    CHECK(string_param(built.sequence().motions(0), "mode") == "dynamic");
  }

  // --- line_walk ------------------------------------------------------------
  {
    const auto req = detail::line_walk_request(2, 1.25f);
    CHECK(req.sequence().sequence_id() == "line_walk");
    CHECK(req.immediate_start());
    CHECK(req.sequence().motions_size() == 1);
    const auto& motion = req.sequence().motions(0);
    CHECK(motion.motion_id() == "line_walk");
    CHECK(int_param(motion, "direction") == 2);
    CHECK_NEAR(float_param(motion, "distance"), 1.25, 1e-6);
  }
  CHECK_NEAR(float_param(detail::line_walk_request(0, 99.0f).sequence().motions(0), "distance"),
             3.0, 1e-6);
  CHECK_NEAR(float_param(detail::line_walk_request(0, -1.0f).sequence().motions(0), "distance"),
             0.0, 1e-6);
  CHECK_THROW(detail::line_walk_request(-1, 1.0f));
  CHECK_THROW(detail::line_walk_request(4, 1.0f));

  // --- rotation / circle ----------------------------------------------------
  {
    const auto req = detail::rotation_request(1, 4500.0f);
    CHECK(req.sequence().sequence_id() == "rotation");
    CHECK(req.sequence().motions_size() == 1);
    const auto& motion = req.sequence().motions(0);
    CHECK(motion.motion_id() == "rotation");
    CHECK(int_param(motion, "direction") == 1);
    CHECK_NEAR(float_param(motion, "angle"), 3600.0, 1e-6);
  }
  CHECK_NEAR(float_param(detail::rotation_request(0, -5.0f).sequence().motions(0), "angle"), 0.0,
             1e-6);
  CHECK_THROW(detail::rotation_request(2, 90.0f));

  CHECK(detail::resolve_rotate_name("left") == 0);
  CHECK(detail::resolve_rotate_name("RIGHT") == 1);
  CHECK(detail::resolve_rotate_name(" right ") == 1);
  CHECK_THROW(detail::resolve_rotate_name("up"));

  // --- velocity -------------------------------------------------------------
  {
    const auto req = detail::velocity_request("0.5,0,0,2;", "walk", true);
    CHECK(req.sequence().sequence_id() == "velocity_demo");
    CHECK(req.sequence().motions_size() == 2);
    CHECK(req.sequence().motions(0).motion_id() == "walk_velocity_seq");
    CHECK(string_param(req.sequence().motions(0), "velocity_sequence") == "0.5,0,0,2;");
    CHECK(req.sequence().motions(1).motion_id() == "stand_down");
  }
  {
    const auto req = detail::velocity_request("0.2,0,0,1;", "flying_trot", false);
    CHECK(req.sequence().motions_size() == 1);
    CHECK(req.sequence().motions(0).motion_id() == "flying_trot_velocity_seq");
  }
  CHECK_THROW(detail::velocity_request("0.2,0,0,1;", "hop", false));
  CHECK(detail::velocity_request("0.2,0,0,1;", "wheel_loco", false)
            .sequence()
            .motions(0)
            .motion_id() == "wheel_loco_velocity_seq");

  // --- numeric clamps -------------------------------------------------------
  CHECK_NEAR(detail::clamp_distance(-2.0f), 0.0, 1e-6);
  CHECK_NEAR(detail::clamp_distance(4.0f), 3.0, 1e-6);
  CHECK_NEAR(detail::clamp_angle(-1.0f), 0.0, 1e-6);
  CHECK_NEAR(detail::clamp_angle(4000.0f), 3600.0, 1e-6);
  CHECK_NEAR(detail::clamp_signed_angle(-200.0f), -180.0, 1e-6);
  CHECK(detail::clamp_turns(0) == 1);
  CHECK(detail::clamp_turns(11) == 10);
  CHECK(detail::clamp_ratio(5) == 10);
  CHECK(detail::clamp_ratio(101) == 100);
  CHECK_NEAR(detail::clamp_duration(0.0f), 0.5, 1e-6);
  CHECK_NEAR(detail::clamp_balance(20.0f, "roll"), 17.0, 1e-6);
  CHECK_NEAR(detail::clamp_balance(99.0f, "pitch"), 11.5, 1e-6);
  CHECK_NEAR(detail::clamp_balance(-1.0f, "height"), -0.08, 1e-6);

  std::cout << "test_motion_requests: ok\n";
  return 0;
}
