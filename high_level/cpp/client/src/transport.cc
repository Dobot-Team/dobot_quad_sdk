#include "transport.h"

#include <chrono>
#include <iostream>
#include <grpcpp/grpcpp.h>


namespace dobot_quad::client {

Transport::Transport(const std::string& address) : address_(address) {
  channel_ = grpc::CreateChannel(address, grpc::InsecureChannelCredentials());
  stub_ = grpc_comm::gRPCService::NewStub(channel_);
  const auto colon = address.rfind(':');
  host_ = colon == std::string::npos ? address : address.substr(0, colon);
}

Transport::~Transport() = default;

void Transport::set_error(ErrorCode code, const std::string& message,
                          const std::string& rpc_status) {
  last_error_ = Error{code, message, rpc_status, {}, {}};
}

namespace {
ErrorCode code_for_status(const grpc::Status& status) {
  if (status.error_code() == grpc::StatusCode::DEADLINE_EXCEEDED) return ErrorCode::kTimeout;
  if (status.error_code() == grpc::StatusCode::UNAVAILABLE) return ErrorCode::kNotConnected;
  return ErrorCode::kRpcFailed;
}
}  // namespace

bool Transport::wait_connected(bool update_error) {
  // Wrong IP/port should fail quickly instead of waiting for the long motion
  // deadline. The channel is created lazily by gRPC on the first wait.
  const bool waited
      = channel_->WaitForConnected(std::chrono::system_clock::now() + std::chrono::seconds(3));
  const bool ok = waited && channel_->GetState(true) == GRPC_CHANNEL_READY;
  if (!ok) {
    if (update_error) {
      set_error(ErrorCode::kNotConnected, "not connected to robot at " + address_);
      if (!connectivity_reported_) {
        std::cerr << "Not connected to robot at " << address_ << " (3s timeout)" << std::endl;
        connectivity_reported_ = true;
      }
    }
  } else {
    connectivity_reported_ = false;
  }
  return ok;
}

bool Transport::execute(grpc_comm::ExecuteSequenceRequest& request,
                        const ProgressCallback& on_progress) {
  if (interrupted() && !safety_call_active()) {
    set_error(ErrorCode::kMotionRejected, "interrupted");
    return false;
  }
  if (!wait_connected()) {
    return false;
  }
  grpc::ClientContext context;
  context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(600));
  auto reader = stub_->ExecuteSequence(&context, request);
  if (!reader) {
    set_error(ErrorCode::kRpcFailed, "failed to start ExecuteSequence");
    return false;
  }

  grpc_comm::SequenceProgress update;
  bool saw_final = false;
  bool success = false;
  while (reader->Read(&update)) {
    if (on_progress) {
      on_progress(Progress{update.current_index(), update.total_motions(),
                           update.current_motion_id(), update.current_state(),
                           update.is_final(), update.success(), update.message()});
    }
    if (update.is_final()) {
      saw_final = true;
      success = update.success();
      last_error_.motion_id = update.current_motion_id();
      last_error_.robot_state = update.current_state();
      if (!success) {
        last_error_.code = ErrorCode::kMotionFailed;
        last_error_.message = update.message();
      }
    }
  }
  const auto status = reader->Finish();
  if (!status.ok()) {
    set_error(code_for_status(status), status.error_message(), std::to_string(status.error_code()));
    return false;
  }
  if (!saw_final) {
    set_error(ErrorCode::kRpcFailed, "motion stream ended without a final progress");
    return false;
  }
  if (!success) {
    if (last_error_.motion_id.empty()) last_error_.motion_id = request.sequence().sequence_name();
    if (last_error_.code == ErrorCode::kOk) {
      last_error_.code = ErrorCode::kMotionFailed;
    }
    return false;
  }
  set_error(ErrorCode::kOk, "");
  return true;
}

grpc_comm::GetMotionsResponse Transport::motions() {
  if (!wait_connected()) {
    grpc_comm::GetMotionsResponse response;
    response.set_success(false);
    response.set_message("not connected");
    return response;
  }
  grpc::ClientContext context;
  context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(10));
  grpc_comm::GetMotionsRequest request;
  grpc_comm::GetMotionsResponse response;
  const auto status = stub_->GetAvailableMotions(&context, request, &response);
  if (!status.ok()) {
    response.set_success(false);
    response.set_message(status.error_message());
    set_error(code_for_status(status), status.error_message(), std::to_string(status.error_code()));
  } else {
    set_error(ErrorCode::kOk, "");
  }
  return response;
}

grpc_comm::GetRobotStateResponse Transport::state() {
  if (!wait_connected()) {
    grpc_comm::GetRobotStateResponse response;
    response.set_success(false);
    response.set_message("not connected");
    return response;
  }
  grpc::ClientContext context;
  context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(10));
  grpc_comm::GetRobotStateRequest request;
  grpc_comm::GetRobotStateResponse response;
  const auto status = stub_->GetRobotState(&context, request, &response);
  if (!status.ok()) {
    response.set_success(false);
    response.set_message(status.error_message());
    set_error(code_for_status(status), status.error_message(), std::to_string(status.error_code()));
  } else {
    set_error(ErrorCode::kOk, "");
  }
  return response;
}

grpc_comm::SetSpeedRatioResponse Transport::set_speed_ratio(int ratio, bool update_error) {
  if (!wait_connected(update_error)) {
    grpc_comm::SetSpeedRatioResponse response;
    response.set_success(false);
    response.set_message("not connected");
    return response;
  }
  grpc::ClientContext context;
  context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(10));
  grpc_comm::SetSpeedRatioRequest request;
  request.set_speed_ratio(ratio);
  grpc_comm::SetSpeedRatioResponse response;
  const auto status = stub_->SetSpeedRatio(&context, request, &response);
  if (!status.ok()) {
    response.set_success(false);
    response.set_message(status.error_message());
    if (update_error) {
      set_error(code_for_status(status), status.error_message(),
                std::to_string(status.error_code()));
    }
  } else if (update_error) {
    set_error(ErrorCode::kOk, "");
  }
  return response;
}

grpc_comm::SetObstacleAvoidanceResponse Transport::set_obstacle_avoidance(bool enable) {
  if (!wait_connected()) {
    grpc_comm::SetObstacleAvoidanceResponse response;
    response.set_success(false);
    response.set_message("not connected");
    return response;
  }
  grpc::ClientContext context;
  context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(10));
  grpc_comm::SetObstacleAvoidanceRequest request;
  request.set_enable(enable);
  grpc_comm::SetObstacleAvoidanceResponse response;
  const auto status = stub_->SetObstacleAvoidance(&context, request, &response);
  if (!status.ok()) {
    response.set_success(false);
    response.set_message(status.error_message());
    set_error(code_for_status(status), status.error_message(), std::to_string(status.error_code()));
  } else {
    set_error(ErrorCode::kOk, "");
  }
  return response;
}

bool Transport::set_leds(const grpc_comm::SetLedsRequest& request) {
  if (!wait_connected()) {
    return false;
  }
  grpc::ClientContext context;
  context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(10));
  grpc_comm::SetLedsResponse response;
  const auto status = stub_->SetLeds(&context, request, &response);
  if (!status.ok()) {
    set_error(code_for_status(status), status.error_message(), std::to_string(status.error_code()));
    return false;
  }
  if (!response.accepted()) {
    set_error(ErrorCode::kRpcFailed, response.message());
    return false;
  }
  set_error(ErrorCode::kOk, "");
  return true;
}

bool Transport::reset_leds(const grpc_comm::ResetLedsRequest& request) {
  if (!wait_connected()) {
    return false;
  }
  grpc::ClientContext context;
  context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(10));
  grpc_comm::ResetLedsResponse response;
  const auto status = stub_->ResetLeds(&context, request, &response);
  if (!status.ok()) {
    set_error(code_for_status(status), status.error_message(), std::to_string(status.error_code()));
    return false;
  }
  if (!response.accepted()) {
    set_error(ErrorCode::kRpcFailed, response.message());
    return false;
  }
  set_error(ErrorCode::kOk, "");
  return true;
}

}  // namespace dobot_quad::client
