#include "dobot_quad/client/robot.h"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <utility>

#include "transport.h"

namespace dobot_quad::client {
namespace {

volatile std::sig_atomic_t g_interrupted = 0;
thread_local bool g_safety_call = false;
std::atomic<bool> g_watchdog_started{false};
Robot* g_robot = nullptr;

void safety_handler(int) {
  // Only async-signal-safe work here; the watchdog does the gRPC call.
  g_interrupted = 1;
}

void safety_watchdog() {
  while (g_interrupted == 0) {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }
  if (g_robot != nullptr) {
    std::cerr << "\nSafety: returning to ready..." << std::endl;
    g_safety_call = true;
    g_robot->motion().ready();
    g_safety_call = false;
  }
  std::_Exit(130);
}

}  // namespace

bool interrupted() { return g_interrupted != 0; }
bool safety_call_active() { return g_safety_call; }

Robot::Robot(const std::string& address)
    : transport_(std::make_unique<Transport>(address)),
      state_(*transport_),
      motion_(*transport_),
      config_(*transport_),
      led_(*transport_),
      video_(transport_->host()) {}

Robot::~Robot() = default;

void Robot::enable_safety_ready() {
  g_robot = this;
  std::signal(SIGINT, safety_handler);
  if (!g_watchdog_started.exchange(true)) {
    std::thread(safety_watchdog).detach();
  }
}

void Robot::on_progress(std::function<void(const Progress&)> callback) {
  motion_.set_progress_callback(std::move(callback));
}

bool Robot::estop() { return motion_.passive(); }

Error Robot::last_error() const { return transport_->last_error(); }

bool Robot::clear_estop() {
  if (state_.name() != "PASSIVE") {
    return false;
  }
  return motion_.passive();
}

State& Robot::state() { return state_; }
Motion& Robot::motion() { return motion_; }
Config& Robot::config() { return config_; }
Led& Robot::led() { return led_; }
Video& Robot::video() { return video_; }

}  // namespace dobot_quad::client
