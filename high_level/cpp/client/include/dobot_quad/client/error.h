// Stable SDK error codes shared by all client domains.
#pragma once

#include <string>

namespace dobot_quad::client {

enum class ErrorCode {
  kOk,
  kInvalidArgument,
  kNotConnected,
  kTimeout,
  kRpcFailed,
  kStateNotReady,
  kMotionRejected,
  kMotionFailed,
  kUnsupported,
  kVideoUnavailable,
  kInternal,
};

inline const char* to_string(ErrorCode code) {
  switch (code) {
    case ErrorCode::kOk: return "OK";
    case ErrorCode::kInvalidArgument: return "INVALID_ARGUMENT";
    case ErrorCode::kNotConnected: return "NOT_CONNECTED";
    case ErrorCode::kTimeout: return "TIMEOUT";
    case ErrorCode::kRpcFailed: return "RPC_FAILED";
    case ErrorCode::kStateNotReady: return "STATE_NOT_READY";
    case ErrorCode::kMotionRejected: return "MOTION_REJECTED";
    case ErrorCode::kMotionFailed: return "MOTION_FAILED";
    case ErrorCode::kUnsupported: return "UNSUPPORTED";
    case ErrorCode::kVideoUnavailable: return "VIDEO_UNAVAILABLE";
    case ErrorCode::kInternal: return "INTERNAL";
  }
  return "INTERNAL";
}

struct Error {
  ErrorCode code = ErrorCode::kOk;
  std::string message;
  std::string rpc_status;
  std::string motion_id;
  std::string robot_state;

  [[nodiscard]] bool ok() const { return code == ErrorCode::kOk; }
};

}  // namespace dobot_quad::client
