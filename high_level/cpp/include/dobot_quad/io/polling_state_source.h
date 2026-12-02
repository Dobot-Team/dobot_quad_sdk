// Polling state source: a transport-agnostic thread that samples a callable.
//
// The sampler is supplied by the application (for example a gRPC get_state()
// wrapper). The source owns the latest-value ring buffer and the callbacks.
#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

#include "dobot_quad/clock.h"
#include "dobot_quad/contracts/state.h"
#include "dobot_quad/io/state_source.h"

namespace dobot_quad::io {

class PollingStateSource : public StateSource {
 public:
  using Sampler = std::function<std::optional<contracts::RobotState>()>;

  explicit PollingStateSource(Sampler sampler, double hz = 50.0, std::size_t capacity = 500,
                              double stale_after_ms = 200.0)
      : sampler_(std::move(sampler)),
        period_ns_(hz > 0.0 ? static_cast<int64_t>(1e9 / hz) : 20'000'000),
        capacity_(capacity),
        stale_ns_(static_cast<int64_t>(stale_after_ms * 1e6)) {}

  ~PollingStateSource() override { close(); }

  void start() {
    if (running_) {
      return;
    }
    running_ = true;
    worker_ = std::thread([this]() { run(); });
  }

  std::optional<contracts::RobotState> latest() const override {
    std::lock_guard<std::mutex> lock(mutex_);
    if (samples_.empty()) {
      return std::nullopt;
    }
    return samples_.back();
  }

  std::vector<contracts::RobotState> history(std::size_t n) const override {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto count = std::min(n, samples_.size());
    return std::vector<contracts::RobotState>(samples_.end() - static_cast<std::ptrdiff_t>(count),
                                              samples_.end());
  }

  std::shared_ptr<Subscription> subscribe(
      double hz, std::function<void(const contracts::RobotState&)> callback) override {
    const int id = next_id_++;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      subs_.push_back(Sub{id, hz, std::move(callback), -1});
    }
    return std::make_shared<PollingSubscription>([this, id]() { unsubscribe(id); });
  }

  contracts::StateHealth health() const override {
    std::lock_guard<std::mutex> lock(mutex_);
    contracts::StateHealth health;
    if (samples_.empty()) {
      health.state = contracts::HealthState::kLost;
      return health;
    }
    health.last_stamp_ns = samples_.back().stamp_ns;
    const auto age = dobot_quad::NowNs() - health.last_stamp_ns;
    health.state = age > stale_ns_ ? contracts::HealthState::kStale : contracts::HealthState::kOk;
    return health;
  }

  void close() override {
    if (!running_.exchange(false)) {
      return;
    }
    cv_.notify_all();
    if (worker_.joinable()) {
      worker_.join();
    }
    std::lock_guard<std::mutex> lock(mutex_);
    subs_.clear();
  }

 private:
  class PollingSubscription : public Subscription {
   public:
    explicit PollingSubscription(std::function<void()> close) : close_(std::move(close)) {}
    void close() override {
      if (close_) {
        auto fn = std::move(close_);
        close_ = nullptr;
        fn();
      }
    }

   private:
    std::function<void()> close_;
  };

  struct Sub {
    int id;
    double hz;
    std::function<void(const contracts::RobotState&)> callback;
    int64_t last_stamp_ns;
  };

  void run() {
    std::unique_lock<std::mutex> lock(mutex_);
    while (running_) {
      lock.unlock();
      auto sample = sampler_();
      lock.lock();
      if (sample) {
        samples_.push_back(*sample);
        if (samples_.size() > capacity_) {
          samples_.pop_front();
        }
        for (auto& sub : subs_) {
          if (sub.hz <= 0.0) {
            continue;
          }
          const auto period = static_cast<int64_t>(1e9 / sub.hz);
          if (sample->stamp_ns - sub.last_stamp_ns >= period) {
            sub.last_stamp_ns = sample->stamp_ns;
            auto callback = sub.callback;
            lock.unlock();
            callback(*sample);
            lock.lock();
          }
        }
      }
      cv_.wait_for(lock, std::chrono::nanoseconds(period_ns_),
                   [this]() { return !running_.load(); });
    }
  }

  void unsubscribe(int id) {
    std::lock_guard<std::mutex> lock(mutex_);
    subs_.erase(std::remove_if(subs_.begin(), subs_.end(),
                               [id](const Sub& sub) { return sub.id == id; }),
                subs_.end());
  }

  Sampler sampler_;
  int64_t period_ns_;
  std::size_t capacity_;
  int64_t stale_ns_;

  mutable std::mutex mutex_;
  std::condition_variable cv_;
  std::deque<contracts::RobotState> samples_;
  std::vector<Sub> subs_;
  int next_id_ = 1;

  std::atomic<bool> running_{false};
  std::thread worker_;
};

}  // namespace dobot_quad::io
