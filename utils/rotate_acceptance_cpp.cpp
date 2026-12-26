// In-place rotation acceptance tool (C++), internal use - not an SDK example.
//
// The public examples live in high_level/cpp (e13_rotate_closed_loop.cpp shows
// the API usage). This program is the acceptance / data-collection harness: it
// reproduces the field matrix and records how far the robot really turned.
//
// Build (the SDK examples must be configured once so that the protobuf/gRPC
// glue exists in high_level/cpp/build):
//
//   cd high_level/cpp && cmake -S . -B build && cmake --build build --target proto_lib
//   g++ -std=c++14 -O2 ../../utils/rotate_acceptance_cpp.cpp \
//       -I. -Ibuild \
//       build/libproto_lib.a \
//       $(pkg-config --cflags --libs grpc++ grpc protobuf) -lpthread \
//       -o build/rotate_acceptance_cpp
//
// Reproduces the field acceptance matrix (angles x speed ratios x directions)
// and, for every run, records:
//   * how far the robot actually turned (integrated yaw, robust for multi-turn)
//   * how much of the turn happened AFTER the command returned (creep)
//   * the resulting error against the target
//
// It runs two implementations so the two can be compared side by side:
//   legacy  - rotate(direction, angle): fire and forget, open loop
//   closed  - rotate_deg(angle): closed loop with residual correction
//
// Usage:
//   ./rotate_acceptance_cpp [addr] [--angles 18.5,30,90] [--speeds 10,50,100]
//                           [--dirs both|left|right] [--modes both|legacy|closed]
//                           [--tol 0.1] [--settle 0.35] [--post 1.0]
//                           [--warmup 60] [--repeat N] [--trace]
//                           [--ladder 1,2,3,5,8,10] [--csv out.csv]
//
// Defaults follow the field test: 18.5/30/90/110.9/180/360/450/720/1800 deg,
// speed ratios 10/50/100, both directions, both implementations.
//
// WARNING: the full matrix is 9 x 3 x 2 x 2 = 108 runs and takes a long time
// (multi-turn runs alone are tens of seconds each). Use the filters.
#include "robot_client.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr float kPi = 3.14159265358979323846f;

float wrap_pi(float a) { return std::atan2(std::sin(a), std::cos(a)); }

/// Reads the yaw once (no median filter) - cheap enough for a sampling thread.
bool read_yaw_once(robot::Client& client, float& yaw)
{
    auto res = client.get_state();
    if (!res.success() || res.robot_state().ori_body_size() < 3)
        return false;
    yaw = res.robot_state().ori_body(2);
    return true;
}

/// Integrates the yaw while a blocking call runs, so multi-turn rotations are
/// measured correctly and post-return creep is visible.
class YawTracker
{
public:
    explicit YawTracker(robot::Client& client)
        : client_(client)
    {
    }

    void start(float period_s = 0.04f)
    {
        float yaw = 0.0f;
        if (!read_yaw_once(client_, yaw))
            valid_ = false;
        last_ = yaw;
        accum_ = 0.0f;
        t0_ = std::chrono::steady_clock::now();
        running_ = true;
        thread_ = std::thread([this, period_s]() {
            while (running_.load()) {
                std::this_thread::sleep_for(std::chrono::duration<float>(period_s));
                float y = 0.0f;
                if (!read_yaw_once(client_, y))
                    continue;
                accum_ += wrap_pi(y - last_);
                last_ = y;
                const auto ms = std::chrono::duration<double, std::milli>(
                                    std::chrono::steady_clock::now() - t0_)
                                    .count();
                samples_.emplace_back(ms, accum_);
            }
        });
    }

    /// Stops sampling and returns the integrated turn (rad).
    float stop()
    {
        running_ = false;
        if (thread_.joinable())
            thread_.join();
        return valid_ ? accum_ : 0.0f;
    }

    /// Integrated turn at a given moment (ms since start), for the creep report.
    float at(double ms) const
    {
        if (samples_.empty())
            return 0.0f;
        for (const auto& s : samples_) {
            if (s.first >= ms)
                return s.second;
        }
        return samples_.back().second;
    }

    double now_ms() const
    {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0_)
            .count();
    }

    bool valid() const { return valid_; }

private:
    robot::Client& client_;
    std::atomic<bool> running_ {false};
    std::thread thread_;
    std::chrono::steady_clock::time_point t0_;
    std::vector<std::pair<double, float>> samples_;
    float last_ = 0.0f;
    float accum_ = 0.0f;
    bool valid_ = true;
};

std::vector<float> parse_floats(const std::string& text)
{
    std::vector<float> out;
    std::stringstream ss(text);
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (!item.empty())
            out.push_back(std::stof(item));
    }
    return out;
}

struct Row
{
    std::string mode;
    int speed = 0;
    float target = 0.0f;
    float delta_return = 0.0f;
    float delta_final = 0.0f;
    float error = 0.0f;
    bool ok = false;
    int attempts = 0;
    double elapsed = 0.0;
    std::string message;
};

void print_row(const Row& r, float tol_rad)
{
    const float creep = r.delta_final - r.delta_return;
    std::printf("%-7s %3d%% %8.1f  %9.2f %9.2f %7.2f %8.2f  %-6s %4d %7.2f  %s\n", r.mode.c_str(),
        r.speed, r.target, r.delta_return * 180.0f / kPi, r.delta_final * 180.0f / kPi,
        creep * 180.0f / kPi, r.error * 180.0f / kPi, r.ok ? "PASS" : "FAIL", r.attempts,
        r.elapsed, r.message.c_str());
    (void)tol_rad;
}

} // namespace

int main(int argc, char** argv)
{
    std::string addr = "192.168.5.2:50051";
    std::vector<float> angles = {18.5f, 30.0f, 90.0f, 110.9f, 180.0f, 360.0f, 450.0f, 720.0f, 1800.0f};
    std::vector<int> speeds = {10, 50, 100};
    std::string dirs = "both";
    std::string modes = "both";
    float tol = robot::kRotateTolRad;
    float settle = robot::kRotateSettleSeconds;
    float post = 1.0f;
    int warmup_ms = 60;
    bool trace = false;
    int repeat = 1;
    std::vector<float> ladder;
    std::string csv_path;

    bool positional_used = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&](const char* name) {
            if (i + 1 >= argc)
                throw std::invalid_argument(std::string(name) + " needs a value");
            return std::string(argv[++i]);
        };
        if (a == "--angles")
            angles = parse_floats(next("--angles"));
        else if (a == "--speeds") {
            speeds.clear();
            for (float f : parse_floats(next("--speeds")))
                speeds.push_back(static_cast<int>(f));
        } else if (a == "--dirs")
            dirs = next("--dirs");
        else if (a == "--modes")
            modes = next("--modes");
        else if (a == "--tol")
            tol = std::stof(next("--tol"));
        else if (a == "--settle")
            settle = std::stof(next("--settle"));
        else if (a == "--post")
            post = std::stof(next("--post"));
        else if (a == "--warmup")
            warmup_ms = std::stoi(next("--warmup"));
        else if (a == "--trace")
            trace = true;
        else if (a == "--repeat")
            repeat = std::max(1, std::stoi(next("--repeat")));
        else if (a == "--ladder")
            ladder = parse_floats(next("--ladder"));
        else if (a == "--csv")
            csv_path = next("--csv");
        else if (!a.empty() && a[0] != '-' && !positional_used) {
            addr = a;
            positional_used = true;
        } else {
            std::cerr << "unknown argument: " << a << std::endl;
            return 2;
        }
    }

    robot::Client client(addr);
    robot::enable_safety_ready(client);

    // Enter a state that allows rotation. The leg lights / FSM differ by model.
    if (client.is_quad_wheel()) {
        std::cout << "Wheel-legged robot: switching to wheel_loco ..." << std::endl;
        if (!client.wheel_loco())
            std::cerr << "warning: wheel_loco() failed; rotation may be rejected" << std::endl;
    } else {
        std::cout << "Legged robot: switching to balance_stand ..." << std::endl;
        if (!client.balance_stand())
            std::cerr << "warning: balance_stand() failed; rotation may be rejected" << std::endl;
    }

    std::vector<int> ratios;
    for (int s : speeds)
        ratios.push_back(robot::clamp_speed_ratio(s));
    const int base_ratio = client.get_speed_ratio();

    // Let the state machine settle and check the yaw estimate is stable before the
    // first measurement: the estimator can jump right after a state transition and
    // a jump is exactly what corrupts the first run of a batch.
    std::this_thread::sleep_for(std::chrono::seconds(2));
    {
        float y1 = 0.0f;
        float y2 = 0.0f;
        if (client.get_yaw_rad(y1)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            if (client.get_yaw_rad(y2) && std::fabs(wrap_pi(y2 - y1)) > 0.01f)
                std::cerr << "warning: yaw is still moving (" << (y2 - y1) * 180.0f / kPi
                          << " deg); wait for the robot to be still" << std::endl;
            else
                std::printf("yaw stable at %.2f deg\n", y2 * 180.0f / kPi);
        }
    }

    if (!ladder.empty()) {
        // Smallest rotation the robot really performs: command a tiny angle and
        // see what comes back. This quantifies the granularity that any closed
        // loop is ultimately limited by.
        const int ladder_ratio = robot::clamp_speed_ratio(speeds.empty() ? 10 : speeds.front());
        client.set_speed_ratio(ladder_ratio);
        std::printf("\nGranularity ladder at speed_ratio=%d%% (legacy command -> achieved)\n", ladder_ratio);
        std::printf("%-6s %8s %10s %10s\n", "dir", "cmd", "d@final", "overshoot");
        for (int dir : {0, 1}) {
            std::vector<std::pair<float, float>> pts;
            for (float cmd : ladder) {
                float yaw0 = 0.0f;
                float yaw1 = 0.0f;
                if (!client.get_yaw_rad(yaw0))
                    break;
                if (!client.rotate(dir, cmd, false))
                    break;
                std::this_thread::sleep_for(std::chrono::duration<float>(settle + post));
                if (!client.get_yaw_rad(yaw1))
                    break;
                const float d = wrap_pi(yaw1 - yaw0);
                const float mag = std::fabs(d) * 180.0f / kPi;
                pts.emplace_back(cmd, mag);
                std::printf("%-6s %8.2f %10.2f %10.2f\n", dir == 1 ? "right" : "left", cmd, mag, mag - cmd);
            }
            // A single motion always costs a start/stop transient, so the useful
            // model is achieved ~= intercept + slope * cmd. The intercept is the
            // per-motion floor: no command can move less than that.
            if (pts.size() >= 2) {
                const double n = static_cast<double>(pts.size());
                double sx = 0, sy = 0, sxx = 0, sxy = 0;
                for (const auto& p : pts) {
                    sx += p.first;
                    sy += p.second;
                    sxx += static_cast<double>(p.first) * p.first;
                    sxy += static_cast<double>(p.first) * p.second;
                }
                const double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx);
                const double icept = (sy - slope * sx) / n;
                std::printf("  %s: achieved ~= %.2f + %.2f * cmd   (floor %.2f deg per motion)\n",
                    dir == 1 ? "right" : "left", icept, slope, icept);
            }
        }
        client.set_speed_ratio(base_ratio);
        return 0;
    }

    std::cout << "\nangle matrix: ";
    for (float a : angles)
        std::cout << a << " ";
    std::cout << "\nspeed ratios: ";
    for (int s : ratios)
        std::cout << s << "% ";
    std::cout << "\ntol = " << tol << " rad (" << tol * 180.0f / kPi << " deg), settle = " << settle
              << " s, post = " << post << " s, modes = " << modes << ", dirs = " << dirs << std::endl;

    std::printf("\n%-7s %4s %8s  %9s %9s %7s %8s  %-6s %4s %7s  %s\n", "mode", "spd", "target",
        "d@ret", "d@final", "creep", "error", "result", "cmd", "time", "message");
    std::printf("%s\n", std::string(110, '-').c_str());

    std::vector<Row> rows;
    const bool do_legacy = (modes == "both" || modes == "legacy");
    const bool do_closed = (modes == "both" || modes == "closed");

    for (int rep = 0; rep < repeat; ++rep) {
    for (int ratio : ratios) {
        for (float angle : angles) {
            for (int dir : {0, 1}) { // 0 = left, 1 = right
                if (dirs == "left" && dir != 0)
                    continue;
                if (dirs == "right" && dir != 1)
                    continue;
                const float signed_deg = (dir == 1) ? angle : -angle;
                const float step_rad = angle * kPi / 180.0f;
                client.set_speed_ratio(ratio);

                if (do_legacy) {
                    YawTracker tracker(client);
                    tracker.start();
                    std::this_thread::sleep_for(std::chrono::milliseconds(warmup_ms));
                    const auto t0 = std::chrono::steady_clock::now();
                    const bool sent = client.rotate(dir, angle, false);
                    const double ret_ms = tracker.now_ms();
                    const float delta_ret = tracker.at(ret_ms);
                    std::this_thread::sleep_for(std::chrono::duration<float>(settle + post));
                    const float delta_final = tracker.stop();
                    const auto elapsed
                        = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

                    Row r;
                    r.mode = "legacy";
                    r.speed = ratio;
                    r.target = signed_deg;
                    r.delta_return = delta_ret;
                    r.delta_final = delta_final;
                    // Field-test convention: compare magnitudes. The yaw sign of a
                    // right turn differs between legged and wheel-legged robots, so a
                    // signed comparison would report nonsense like 3600 deg.
                    r.error = std::fabs(delta_final) - step_rad;
                    r.ok = sent && std::fabs(r.error) <= tol;
                    r.attempts = sent ? 1 : 0;
                    r.elapsed = elapsed;
                    r.message = sent ? "" : "command rejected";
                    rows.push_back(r);
                    print_row(r, tol);
                }

                if (do_closed) {
                    // rotate_deg() measures internally; the tracker verifies it and
                    // also shows how much of the turn happened after the call returned.
                    client.set_speed_ratio(ratio);
                    YawTracker tracker(client);
                    tracker.start();
                    std::this_thread::sleep_for(std::chrono::milliseconds(warmup_ms));
                    robot::RotateResult res = client.rotate_deg(signed_deg, tol, ratio, settle, 0, -1.0f, trace);
                    const double ret_ms = tracker.now_ms();
                    const float delta_ret = tracker.at(ret_ms);
                    std::this_thread::sleep_for(std::chrono::duration<float>(post));
                    const float delta_final = tracker.stop();

                    Row r;
                    r.mode = "closed";
                    r.speed = ratio;
                    r.target = signed_deg;
                    r.delta_return = delta_ret;
                    r.delta_final = delta_final;
                    r.error = std::fabs(delta_final) - step_rad;
                    r.ok = res.ok;
                    r.attempts = res.attempts;
                    r.elapsed = res.elapsed_s;
                    r.message = res.message;
                    rows.push_back(r);
                    print_row(r, tol);
                }
            }
        }
    }

    }

    client.set_speed_ratio(base_ratio);

    // ---------------------------------------------------------------- summary
    auto summarise = [&](const std::string& mode) {
        int n = 0, pass = 0;
        double sum_abs = 0.0;
        double max_abs = 0.0;
        for (const auto& r : rows) {
            if (r.mode != mode)
                continue;
            ++n;
            pass += r.ok ? 1 : 0;
            const double e = std::fabs(r.error * 180.0f / kPi);
            sum_abs += e;
            max_abs = std::max(max_abs, e);
        }
        if (n == 0)
            return;
        std::printf("\n%-7s passed %d/%d  MAE %.2f deg  max %.2f deg\n", mode.c_str(), pass, n,
            sum_abs / n, max_abs);
    };
    std::printf("\n%s\n", std::string(110, '=').c_str());
    summarise("legacy");
    summarise("closed");

    if (!csv_path.empty()) {
        std::ofstream out(csv_path);
        out << "mode,speed_ratio,target_deg,delta_at_return_deg,delta_final_deg,creep_deg,"
               "error_deg,result,commands,elapsed_s,message\n";
        out << std::fixed << std::setprecision(3);
        for (const auto& r : rows) {
            out << r.mode << ',' << r.speed << ',' << r.target << ',' << r.delta_return * 180.0f / kPi
                << ',' << r.delta_final * 180.0f / kPi << ','
                << (r.delta_final - r.delta_return) * 180.0f / kPi << ',' << r.error * 180.0f / kPi
                << ',' << (r.ok ? "PASS" : "FAIL") << ',' << r.attempts << ',' << r.elapsed << ','
                << r.message << '\n';
        }
        std::cout << "\nCSV written to " << csv_path << std::endl;
    }

    return 0;
}
