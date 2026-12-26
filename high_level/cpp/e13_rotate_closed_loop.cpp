// Example 13: In-place rotation with angle feedback (closed loop).
//
// Usage: ./e13_rotate_closed_loop [server_address] [angle_deg] [--tol 0.1]
//   angle_deg: signed, positive = clockwise / right (default 90)
//
// What this example shows:
//   * get_yaw_rad() reads the yaw from GetRobotState (median of 5 frames)
//   * rotate_deg() sends the command, measures the achieved angle after the
//     robot settles and keeps correcting until |error| <= tol
//   * rotate_rad() is the same thing in radians
//   * rotate_to(target_rad) turns to an absolute heading (shortest path)
//
// The result is a RotateResult: target / achieved / error / delta / attempts /
// elapsed / message. Compare with rotate(): it only sends the command and
// cannot tell you how far the robot actually turned.

#include "robot_client.h"

#include <cstdlib>
#include <string>

int main(int argc, char** argv)
{
    std::string addr = "192.168.5.2:50051";
    float angle_deg = 90.0f;
    float tol = robot::kRotateTolRad;

    int positional = 0;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--tol" && i + 1 < argc) {
            tol = std::stof(argv[++i]);
            continue;
        }
        if (positional == 0) {
            addr = arg;
        } else if (positional == 1) {
            angle_deg = std::stof(arg);
        }
        ++positional;
    }

    robot::Client client(addr);
    robot::enable_safety_ready(client);

    float yaw0 = 0.0f;
    if (!client.get_yaw_rad(yaw0)) {
        std::cerr << "No yaw feedback; check the connection and the robot state." << std::endl;
        return 1;
    }
    std::cout << "Start yaw: " << yaw0 << " rad" << std::endl;

    // 1) Turn by a signed angle (positive = right/clockwise).
    robot::RotateResult res = client.rotate_deg(angle_deg, tol, -1, robot::kRotateSettleSeconds, 0, -1.0f, true);
    std::cout << "rotate_deg(" << angle_deg << "): ok=" << (res.ok ? "true" : "false")
              << "  target=" << res.target_rad << " rad"
              << "  achieved=" << res.achieved_rad << " rad"
              << "  delta=" << res.delta_rad * 180.0f / robot::kPi << " deg"
              << "  error=" << res.error_rad << " rad"
              << "  attempts=" << res.attempts
              << "  elapsed=" << res.elapsed_s << " s"
              << "  message=" << res.message << std::endl;
    if (!res.ok)
        return 1;

    // 2) The same thing in radians.
    robot::RotateResult back
        = client.rotate_rad(-angle_deg * robot::kPi / 180.0f, tol, -1, robot::kRotateSettleSeconds, 0, -1.0f, false);
    std::cout << "rotate_rad(back): ok=" << (back.ok ? "true" : "false")
              << "  delta=" << back.delta_rad * 180.0f / robot::kPi << " deg"
              << "  message=" << back.message << std::endl;

    // 3) Absolute heading: turn to 0 rad along the shortest path.
    //    robot::RotateResult home = client.rotate_to(0.0f);
    //    Use rotate_rad()/rotate_deg() when you really want several turns:
    //    rotate_to() always takes the shortest path, so 1800 deg == 0 deg there.

    return 0;
}
