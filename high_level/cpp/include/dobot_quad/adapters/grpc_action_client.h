// gRPC action adapter: binds a RobotClient-like object to ActionClient.
//
// Template so the adapter can be unit-tested with a recording mock without
// linking gRPC; production instantiates it with robot::Client.
#pragma once

#include <string>

#include "dobot_quad/motion/action_backend.h"

namespace dobot_quad::adapters {

template <typename ClientT>
class GrpcActionClient : public motion::ActionClient {
 public:
  explicit GrpcActionClient(ClientT& client) : client_(client) {}

  bool walk_forward(double distance) override {
    return client_.walk_forward(static_cast<float>(distance));
  }
  bool walk_backward(double distance) override {
    return client_.walk_backward(static_cast<float>(distance));
  }
  bool move_left(double distance) override { return client_.move_left(static_cast<float>(distance)); }
  bool move_right(double distance) override { return client_.move_right(static_cast<float>(distance)); }
  bool rotate_left(double angle) override { return client_.rotate_left(static_cast<float>(angle)); }
  bool rotate_right(double angle) override { return client_.rotate_right(static_cast<float>(angle)); }
  bool balance_stand() override { return client_.balance_stand(); }
  bool passive() override { return client_.passive(); }
  bool wave() override { return client_.wave(); }
  bool velocity_sequence(const std::string& steps, bool stand_down_after) override {
    return client_.velocity_sequence(steps, "walk", -1, stand_down_after);
  }
  bool balance_roll(double value, double duration) override {
    return client_.balance_roll(static_cast<float>(value), static_cast<float>(duration));
  }
  bool balance_pitch(double value, double duration) override {
    return client_.balance_pitch(static_cast<float>(value), static_cast<float>(duration));
  }
  bool atomic_action(const std::string& action) override {
    return client_.atomic_action(action);
  }

 private:
  ClientT& client_;
};

}  // namespace dobot_quad::adapters
