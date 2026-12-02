#include <atomic>
#include <chrono>
#include <memory>
#include <optional>
#include <iostream>
#include <thread>

#include "dobot_quad/clock.h"
#include "dobot_quad/io/polling_state_source.h"
#include "support/io_fakes.h"
#include "test_util.h"

using namespace dobot_quad;
using namespace dobot_quad::contracts;

int main() {
  std::atomic<int> produced{0};
  auto source = std::make_shared<io::PollingStateSource>(
      [&produced]() -> std::optional<RobotState> {
        const int seq = ++produced;
        return io::MakeRobotState(static_cast<uint64_t>(seq), NowNs());
      },
      200.0);
  source->start();

  for (int i = 0; i < 100 && !source->latest(); ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  CHECK(source->latest().has_value());
  CHECK(source->history(1).size() == 1);
  CHECK(source->health().ok());

  std::atomic<int> callbacks{0};
  auto subscription = source->subscribe(50.0, [&callbacks](const RobotState&) { ++callbacks; });
  for (int i = 0; i < 100 && callbacks.load() == 0; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  CHECK(callbacks.load() >= 1);
  subscription->close();
  source->close();

  std::cout << "test_polling_state: ok\n";
  return 0;
}
