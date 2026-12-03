// Example velocity sequence: finite gRPC chunks, not a continuous stream.
// Usage: ./velocity_sequence <robot-ip:port> [1|2]
//   1 = walk gait (default), 2 = flying_trot
// Sequence format: "vx,vy,vyaw,duration;..."
// The call ends with stand_down by default.
#include <iostream>
#include <string>

#include "common/progress.h"
#include "dobot_quad/robot.h"

int main(int argc, char** argv) {
  dobot_quad::Robot robot(argc > 1 ? argv[1] : "192.168.5.2:50051");
  robot.enable_safety_ready();
  robot.on_progress(PrintProgress);

  const std::string gait = (argc > 2 && std::string(argv[2]) == "2") ? "flying_trot" : "walk";
  const std::string sequence = "0.5,0,0,2;0,0,0,1;";
  LogStep("velocity_sequence start");
  LogStep("gait=" + gait + " sequence=" + sequence);

  const bool ok = robot.motion().velocity_sequence(sequence, gait);
  LogStep(ok ? "velocity_sequence ok" : "velocity_sequence failed");
  return ok ? 0 : 1;
}
