// Shared timestamped progress/step logger for the gRPC examples.
#pragma once

#include <chrono>
#include <ctime>
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "dobot_quad/client/types.h"

inline std::string LogTimestamp() {
  const auto now = std::chrono::system_clock::now();
  const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
  const std::time_t t = std::chrono::system_clock::to_time_t(now);
  std::tm local{};
  localtime_r(&t, &local);

  std::ostringstream out;
  out << std::put_time(&local, "%H:%M:%S") << "." << std::setfill('0') << std::setw(3)
      << ms.count();
  return out.str();
}

inline void LogStep(const std::string& message) {
  std::cout << "[" << LogTimestamp() << "] " << message << std::endl;
}

inline void PrintProgress(const dobot_quad::client::Progress& progress) {
  // The controller may publish the same progress several times per state;
  // print only when the visible line changes to avoid flooding the terminal.
  static std::string last_key;
  std::ostringstream key;
  key << progress.current_index << "/" << progress.total_motions << " " << progress.motion_id << " "
      << progress.state << " " << progress.is_final << " " << progress.success;
  if (key.str() == last_key) {
    return;
  }
  last_key = key.str();

  std::cout << "[" << LogTimestamp() << "] ";
  if (progress.total_motions > 0) {
    const int shown_index = std::min(progress.current_index + 1, progress.total_motions);
    std::cout << "[" << shown_index << "/" << progress.total_motions << "] ";
  } else {
    std::cout << "[final] ";
  }
  std::cout << progress.motion_id << " (" << progress.state << ")"
            << (progress.is_final && progress.total_motions > 0 ? " final" : "")
            << (progress.is_final && !progress.success ? " FAILED: " + progress.message : "")
            << std::endl;
}
