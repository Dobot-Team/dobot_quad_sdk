// Example 3: switch state or run an atomic action.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "common/progress.h"
#include "dobot_quad/robot.h"

namespace {

const std::vector<std::string> kStates = {
    "passive", "ready", "stand_down", "balance_stand", "walk", "rl", "flying_trot",
    "flat", "wave", "dance0", "dance_mimic", "recovery", "handstand", "track",
    "gongxi", "high_payload",
};

const std::vector<std::string> kAtomicActions = {
    "twirl_jump", "diag_step", "hop_step", "groove",
    "bounce", "body_wave", "hip_circle", "head_circle",
};

void PrintHelp(const char* program) {
  std::cout << "Usage: " << program << " <robot-ip:port> [state|action]\n\n"
            << "States:\n";
  for (const auto& s : kStates) {
    std::cout << "  " << s << "\n";
  }
  std::cout << "\nAtomic actions:\n";
  for (const auto& a : kAtomicActions) {
    std::cout << "  " << a << "\n";
  }
  std::cout << "\nDefault target: balance_stand\n"
            << "Examples:\n"
            << "  " << program << " 192.168.5.2:50051 balance_stand\n"
            << "  " << program << " 192.168.5.2:50051 wave\n"
            << "  " << program << " 192.168.5.2:50051 groove\n";
}

bool Contains(const std::vector<std::string>& values, const std::string& value) {
  return std::find(values.begin(), values.end(), value) != values.end();
}

}  // namespace

int main(int argc, char** argv) {
  const char* program = argv[0];
  if (argc >= 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
    PrintHelp(program);
    return 0;
  }
  if (argc < 2) {
    PrintHelp(program);
    return 2;
  }

  const std::string target = argc > 2 ? argv[2] : "balance_stand";
  if (!Contains(kStates, target) && !Contains(kAtomicActions, target)) {
    std::cerr << "Unknown state/action: " << target << "\n\n";
    PrintHelp(program);
    return 2;
  }

  dobot_quad::Robot robot(argv[1]);
  robot.enable_safety_ready();
  robot.on_progress(PrintProgress);

  const bool is_atomic = Contains(kAtomicActions, target);
  LogStep((is_atomic ? "action start: " : "state start: ") + target);
  const bool ok = is_atomic ? robot.motion().atomic(target) : robot.motion().set_state(target);
  LogStep((is_atomic ? "action " : "state ") + target + (ok ? " ok" : " failed"));
  return ok ? 0 : 1;
}
