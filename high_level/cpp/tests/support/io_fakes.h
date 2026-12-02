// In-memory IO implementations for demos and tests.
#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "dobot_quad/clock.h"
#include "dobot_quad/contracts/sensor.h"
#include "dobot_quad/contracts/state.h"
#include "dobot_quad/io/audio_source.h"
#include "dobot_quad/io/camera_source.h"
#include "dobot_quad/io/led.h"
#include "dobot_quad/io/state_source.h"
#include "dobot_quad/io/video.h"

namespace dobot_quad::io {

inline contracts::RobotState MakeRobotState(uint64_t seq = 1, int64_t stamp_ns = 0,
                                            double roll_rad = 0.0, double pitch_rad = 0.0,
                                            double yaw_rad = 0.0, int joints = 12) {
  contracts::RobotState state;
  state.seq = seq;
  state.stamp_ns = stamp_ns == 0 ? NowNs() : stamp_ns;
  state.imu.seq = seq;
  state.imu.stamp_ns = state.stamp_ns;
  state.imu.rpy_rad = {roll_rad, pitch_rad, yaw_rad};
  state.joints.seq = seq;
  state.joints.stamp_ns = state.stamp_ns;
  state.joints.q_rad.assign(joints, 0.0);
  state.joints.dq_rad_s.assign(joints, 0.0);
  state.joints.tau_nm.assign(joints, 0.0);
  state.battery.seq = seq;
  state.battery.stamp_ns = state.stamp_ns;
  state.battery.percent = 80.0;
  return state;
}

inline contracts::Frame MakeFrame(contracts::CameraId camera = contracts::CameraId::kFrontRgb,
                                  uint64_t seq = 1, int64_t stamp_ns = 0) {
  contracts::Frame frame;
  frame.camera = camera;
  frame.seq = seq;
  frame.stamp_ns = stamp_ns == 0 ? NowNs() : stamp_ns;
  frame.format = "jpeg";
  frame.width = 1;
  frame.height = 1;
  frame.payload = {0xFF, 0xD8, 0xFF, 0xD9};
  return frame;
}


class FakeStateSubscription : public Subscription {
 public:
  FakeStateSubscription(std::function<void()> close) : close_(std::move(close)) {}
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

class FakeStateSource : public StateSource {
 public:
  explicit FakeStateSource(std::size_t capacity = 2000, double stale_after_ms = 200.0)
      : capacity_(capacity), stale_ns_(static_cast<int64_t>(stale_after_ms * 1e6)) {}

  void push(const contracts::RobotState& state) {
    if (closed_) {
      return;
    }
    samples_.push_back(state);
    if (samples_.size() > capacity_) {
      samples_.pop_front();
    }
    for (auto& sub : subs_) {
      if (sub.hz <= 0.0) {
        continue;
      }
      const auto period = static_cast<int64_t>(1e9 / sub.hz);
      if (state.stamp_ns - sub.last_stamp_ns >= period) {
        sub.last_stamp_ns = state.stamp_ns;
        sub.callback(state);
      }
    }
  }

  void mark_stale(bool stale = true) { forced_stale_ = stale; }

  std::optional<contracts::RobotState> latest() const override {
    if (samples_.empty()) {
      return std::nullopt;
    }
    return samples_.back();
  }

  std::vector<contracts::RobotState> history(std::size_t n) const override {
    std::vector<contracts::RobotState> out;
    const auto count = std::min(n, samples_.size());
    out.reserve(count);
    for (auto it = samples_.end() - static_cast<std::ptrdiff_t>(count); it != samples_.end();
         ++it) {
      out.push_back(*it);
    }
    return out;
  }

  std::shared_ptr<Subscription> subscribe(
      double hz, std::function<void(const contracts::RobotState&)> callback) override {
    const int id = next_id_++;
    subs_.push_back(Sub{id, hz, std::move(callback), -1});
    return std::make_shared<FakeStateSubscription>([this, id]() { unsubscribe(id); });
  }

  contracts::StateHealth health() const override {
    contracts::StateHealth health;
    if (closed_ || samples_.empty()) {
      health.state = contracts::HealthState::kLost;
      return health;
    }
    const auto& last = samples_.back();
    health.last_stamp_ns = last.stamp_ns;
    const auto begin = samples_.size() > 20 ? samples_.size() - 20 : 0;
    if (samples_.size() >= 2 && begin + 1 < samples_.size()) {
      const auto span = samples_.back().stamp_ns - samples_[begin].stamp_ns;
      if (span > 0) {
        health.rate_hz = static_cast<double>(samples_.size() - 1 - begin) * 1e9 / span;
      }
    }
    const auto age = NowNs() - last.stamp_ns;
    const bool stale = forced_stale_ || (last.stamp_ns > 0 && age > stale_ns_);
    health.state = stale ? contracts::HealthState::kStale : contracts::HealthState::kOk;
    return health;
  }

  void close() override {
    closed_ = true;
    subs_.clear();
  }

 private:
  struct Sub {
    int id;
    double hz;
    std::function<void(const contracts::RobotState&)> callback;
    int64_t last_stamp_ns;
  };

  void unsubscribe(int id) {
    subs_.erase(std::remove_if(subs_.begin(), subs_.end(),
                               [id](const Sub& sub) { return sub.id == id; }),
                subs_.end());
  }

  std::size_t capacity_;
  int64_t stale_ns_;
  std::deque<contracts::RobotState> samples_;
  std::vector<Sub> subs_;
  int next_id_ = 1;
  bool closed_ = false;
  bool forced_stale_ = false;
};

class FakeCameraSource : public CameraSource {
 public:
  void push(const contracts::Frame& frame) { frames_[frame.camera] = frame; }

  std::optional<contracts::Frame> latest(contracts::CameraId camera) const override {
    const auto it = frames_.find(camera);
    if (it == frames_.end()) {
      return std::nullopt;
    }
    return it->second;
  }

  std::optional<contracts::Frame> snapshot(contracts::CameraId camera,
                                           double /*timeout_s*/ = 1.0) override {
    return latest(camera);
  }

  std::vector<contracts::CameraId> list_cameras() const override {
    std::vector<contracts::CameraId> out;
    out.reserve(frames_.size());
    for (const auto& item : frames_) {
      out.push_back(item.first);
    }
    return out;
  }

  void close() override { frames_.clear(); }

 private:
  std::map<contracts::CameraId, contracts::Frame> frames_;
};

class FakeMicrophone : public Microphone {
 public:
  void push(const contracts::Utterance& utterance) { queue_.push_back(utterance); }

  std::optional<contracts::Utterance> listen(double /*timeout_s*/ = 5.0) override {
    if (queue_.empty()) {
      return std::nullopt;
    }
    auto value = queue_.front();
    queue_.pop_front();
    return value;
  }

  void close() override { queue_.clear(); }

 private:
  std::deque<contracts::Utterance> queue_;
};

class FakeSpeaker : public Speaker {
 public:
  void play(const std::vector<uint8_t>& pcm) override { played.push_back(pcm); }
  std::vector<std::vector<uint8_t>> played;
};

class FakeVideo : public Video {
 public:
  std::string open(contracts::CameraId camera) override {
    open_[camera] = true;
    return "rtsp://fake:8554/" + std::to_string(static_cast<int>(camera));
  }

  void close(contracts::CameraId camera) override {
    open_[camera] = false;
    closed.push_back(camera);
  }

  bool is_streaming(contracts::CameraId camera) const override {
    const auto it = open_.find(camera);
    return it != open_.end() && it->second;
  }

  std::string uri(contracts::CameraId camera) const override {
    return "rtsp://fake:8554/" + std::to_string(static_cast<int>(camera));
  }

  std::vector<contracts::CameraId> closed;

 private:
  std::map<contracts::CameraId, bool> open_;
};

class FakeLed : public Led {
 public:
  bool set_leg(const std::string& leg, int r, int g, int b, int brightness = -1) override {
    calls.push_back("leg:" + leg + ":" + std::to_string(r) + "," + std::to_string(g) + "," +
                    std::to_string(b) + "," + std::to_string(brightness));
    return true;
  }

  bool set_all(const std::string& color, int brightness = 255) override {
    calls.push_back("all:" + color + ":" + std::to_string(brightness));
    return true;
  }

  bool off() override {
    calls.push_back("off");
    return true;
  }

  std::vector<std::string> calls;
};

}  // namespace dobot_quad::io
