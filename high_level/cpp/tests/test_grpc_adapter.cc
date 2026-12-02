#include <string>
#include <vector>

#include "dobot_quad/adapters/grpc_action_client.h"
#include "test_util.h"

namespace {

struct MockClient {
  std::vector<std::string> calls;

  bool walk_forward(float d) { calls.push_back("walk_forward:" + std::to_string(d));  return true; }
  bool walk_backward(float d) { calls.push_back("walk_backward:" + std::to_string(d));  return true; }
  bool move_left(float d) { calls.push_back("move_left:" + std::to_string(d));  return true; }
  bool move_right(float d) { calls.push_back("move_right:" + std::to_string(d));  return true; }
  bool rotate_left(float a) { calls.push_back("rotate_left:" + std::to_string(a));  return true; }
  bool rotate_right(float a) { calls.push_back("rotate_right:" + std::to_string(a));  return true; }
  bool balance_stand() { calls.push_back("balance_stand");  return true; }
  bool passive() { calls.push_back("passive");  return true; }
  bool wave() { calls.push_back("wave");  return true; }
  bool velocity_sequence(const std::string& steps, const std::string&, int, bool after) {
    calls.push_back("velocity_sequence:" + steps + ":" + (after ? "1" : "0"));
    return true;
  }
  bool balance_roll(float value, float duration) {
    calls.push_back("balance_roll:" + std::to_string(value) + ":" + std::to_string(duration));
    return true;
  }
  bool balance_pitch(float value, float duration) {
    calls.push_back("balance_pitch:" + std::to_string(value) + ":" + std::to_string(duration));
    return true;
  }
  bool atomic_action(const std::string& action) {
    calls.push_back("atomic:" + action);
    return true;
  }
};

}  // namespace

int main() {
  MockClient client;
  dobot_quad::adapters::GrpcActionClient<MockClient> adapter(client);

  adapter.walk_forward(0.7);
  adapter.rotate_left(90.0);
  adapter.velocity_sequence("0.2,0,0,0.5;", false);
  adapter.balance_roll(3.0, 1.5);
  adapter.passive();

  CHECK(client.calls.size() == 5);
  CHECK(client.calls[0].rfind("walk_forward:", 0) == 0);
  CHECK(client.calls[2] == "velocity_sequence:0.2,0,0,0.5;:0");
  CHECK(client.calls[4] == "passive");
  std::cout << "test_grpc_adapter: ok\n";
  return 0;
}
