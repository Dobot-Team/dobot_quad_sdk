// Internal transport: owns the legacy gRPC channel and exposes raw RPCs.
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "dobot_quad/client/error.h"
#include "dobot_quad/client/types.h"
#include <grpcpp/grpcpp.h>

#include "grpc_service.grpc.pb.h"

namespace dobot_quad::client {

// True after SIGINT; the safety watchdog may still issue its one ready() call.
bool interrupted();
bool safety_call_active();

class Transport {
 public:
  explicit Transport(const std::string& address);
  ~Transport();

  Transport(const Transport&) = delete;
  Transport& operator=(const Transport&) = delete;

  using ProgressCallback = std::function<void(const Progress&)>;
  bool execute(grpc_comm::ExecuteSequenceRequest& request,
               const ProgressCallback& on_progress = {});
  grpc_comm::GetMotionsResponse motions();
  grpc_comm::GetRobotStateResponse state();
  // update_error=false is for restoring a temporary value: it must not
  // overwrite the result of the motion that just ran.
  grpc_comm::SetSpeedRatioResponse set_speed_ratio(int ratio, bool update_error = true);
  grpc_comm::SetObstacleAvoidanceResponse set_obstacle_avoidance(bool enable);
  bool set_leds(const grpc_comm::SetLedsRequest& request);
  bool reset_leds(const grpc_comm::ResetLedsRequest& request);

  [[nodiscard]] const std::string& host() const { return host_; }
  [[nodiscard]] const Error& last_error() const { return last_error_; }

 private:
  bool wait_connected(bool update_error = true);

  std::string address_;
  std::string host_;
  void set_error(ErrorCode code, const std::string& message,
                 const std::string& rpc_status = {});
  std::shared_ptr<grpc::Channel> channel_;
  std::unique_ptr<grpc_comm::gRPCService::Stub> stub_;
  bool connectivity_reported_ = false;
  Error last_error_;
};

}  // namespace dobot_quad::client
