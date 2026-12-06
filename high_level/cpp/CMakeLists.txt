cmake_minimum_required(VERSION 3.16)
project(dobot_quad_cpp LANGUAGES CXX)

option(DOBOT_QUAD_WITH_GRPC "Build the gRPC high-level client examples" ON)
option(DOBOT_QUAD_BUILD_TESTS "Build the C++ capability tests" ON)
option(DOBOT_QUAD_BUILD_EXAMPLES "Build the C++ capability demos" ON)

# Keep the build tree easy to scan: libraries in lib/, executables in bin/<domain>/.
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(DOBOT_QUAD_BIN_DIR "${CMAKE_BINARY_DIR}/bin")

if(DOBOT_QUAD_WITH_GRPC)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GRPC REQUIRED grpc++ grpc)
pkg_check_modules(PROTOBUF REQUIRED protobuf)
# Homebrew protobuf (and newer Linux protobuf) require Abseil headers.
pkg_check_modules(ABSL absl_base)

find_package(Threads REQUIRED)
link_directories(${GRPC_LIBRARY_DIRS} ${PROTOBUF_LIBRARY_DIRS} ${ABSL_LIBRARY_DIRS})

find_program(GRPC_CPP_PLUGIN grpc_cpp_plugin REQUIRED)

# 全局 include，确保 compile_commands.json 包含所有路径
# CMake 会吞掉系统路径（如 /usr/local/include），所以用 add_compile_options 强制写入
include_directories(
    ${CMAKE_CURRENT_BINARY_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}
)
if(GRPC_INCLUDE_DIRS)
    add_compile_options("-I${GRPC_INCLUDE_DIRS}")
endif()
if(PROTOBUF_INCLUDE_DIRS)
    add_compile_options("-I${PROTOBUF_INCLUDE_DIRS}")
endif()
if(ABSL_INCLUDE_DIRS)
    add_compile_options("-I${ABSL_INCLUDE_DIRS}")
endif()

set(PROTO_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/proto")
set(PROTO_FILES grpc_service.proto)
set(PROTO_OUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/")
file(MAKE_DIRECTORY ${PROTO_OUT_DIR})

# cmake configure 时即生成 proto 文件，确保 clangd 能找到头文件
foreach(PROTO_FILE ${PROTO_FILES})
    get_filename_component(PROTO_NAME ${PROTO_FILE} NAME_WE)
    set(PROTO_SRC "${PROTO_OUT_DIR}/${PROTO_NAME}.pb.cc")
    set(PROTO_HDR "${PROTO_OUT_DIR}/${PROTO_NAME}.pb.h")
    set(GRPC_SRC "${PROTO_OUT_DIR}/${PROTO_NAME}.grpc.pb.cc")
    set(GRPC_HDR "${PROTO_OUT_DIR}/${PROTO_NAME}.grpc.pb.h")

    if(NOT EXISTS ${PROTO_HDR} OR NOT EXISTS ${GRPC_HDR})
        message(STATUS "Generating gRPC C++ code from ${PROTO_FILE} ...")
        execute_process(
            COMMAND protoc
                --cpp_out=${PROTO_OUT_DIR}
                --grpc_out=${PROTO_OUT_DIR}
                --plugin=protoc-gen-grpc=${GRPC_CPP_PLUGIN}
                -I${PROTO_SRC_DIR}
                ${PROTO_SRC_DIR}/${PROTO_FILE}
            RESULT_VARIABLE PROTO_RESULT
        )
        if(NOT PROTO_RESULT EQUAL 0)
            message(FATAL_ERROR "Failed to generate gRPC code from ${PROTO_FILE}")
        endif()
    endif()

    # 增量构建时仍通过 custom_command 自动重新生成
    add_custom_command(
        OUTPUT ${PROTO_SRC} ${PROTO_HDR} ${GRPC_SRC} ${GRPC_HDR}
        COMMAND protoc
        ARGS --cpp_out=${PROTO_OUT_DIR}
             --grpc_out=${PROTO_OUT_DIR}
             --plugin=protoc-gen-grpc=${GRPC_CPP_PLUGIN}
             -I${PROTO_SRC_DIR}
             ${PROTO_SRC_DIR}/${PROTO_FILE}
        DEPENDS ${PROTO_SRC_DIR}/${PROTO_FILE}
        COMMENT "Generating gRPC C++ code from ${PROTO_FILE}"
        VERBATIM
    )

    list(APPEND ALL_PROTO_SRCS ${PROTO_SRC} ${GRPC_SRC})
endforeach()

add_library(proto_lib STATIC ${ALL_PROTO_SRCS})
target_link_libraries(proto_lib PUBLIC
    ${GRPC_LIBRARIES}
    ${PROTOBUF_LIBRARIES}
    Threads::Threads
)

# Client-facing compiled library: transport + state/motion/config/led/video.
add_library(dobot_quad_client STATIC
  client/src/transport.cc
  client/src/state.cc
  client/src/motion.cc
  client/src/motion_request.cc
  client/src/config.cc
  client/src/led.cc
  client/src/video.cc
  client/src/robot.cc
)
target_include_directories(dobot_quad_client PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/client/include ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(dobot_quad_client PUBLIC proto_lib)
target_compile_features(dobot_quad_client PUBLIC cxx_std_17)

endif()

# ---------------------------------------------------------------------------
# Basic capabilities: contracts / IO / motion / robot (no arbiter yet).
# No gRPC or DDS: in-memory fakes keep it buildable on macOS and in CI.
# ---------------------------------------------------------------------------
add_library(dobot_quad_capabilities STATIC
  src/action_backend.cc
  src/trajectory.cc
  src/balance.cc
)
target_include_directories(dobot_quad_capabilities PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(dobot_quad_capabilities PUBLIC cxx_std_17)
target_compile_options(dobot_quad_capabilities PRIVATE -Wall -Wextra)

if(DOBOT_QUAD_BUILD_TESTS)
  enable_testing()
  foreach(name contracts io motion grpc_adapter polling_state)
    add_executable(test_${name} tests/test_${name}.cc)
    target_link_libraries(test_${name} PRIVATE dobot_quad_capabilities)
    set_target_properties(test_${name} PROPERTIES
      RUNTIME_OUTPUT_DIRECTORY "${DOBOT_QUAD_BIN_DIR}/tests")
    add_test(NAME test_${name} COMMAND test_${name})
  endforeach()

  # Request builders only exist in the gRPC client build; they need no network.
  if(DOBOT_QUAD_WITH_GRPC)
    add_executable(test_motion_requests tests/test_motion_requests.cc)
    target_include_directories(test_motion_requests PRIVATE client/src)
    target_link_libraries(test_motion_requests PRIVATE dobot_quad_client)
    set_target_properties(test_motion_requests PROPERTIES
      RUNTIME_OUTPUT_DIRECTORY "${DOBOT_QUAD_BIN_DIR}/tests")
    add_test(NAME test_motion_requests COMMAND test_motion_requests)
  endif()
endif()

if(DOBOT_QUAD_BUILD_EXAMPLES AND DOBOT_QUAD_WITH_GRPC)
  set(DOBOT_QUAD_EXAMPLES
    state/list_motions
    state/current_state
    state/switch_state
    state/telemetry
    state/config
    motion/walk_sequence
    motion/follow_trajectory
    motion/velocity_sequence
    motion/line_walk
    motion/rotation
    motion/motion_sequence
    motion/combo_sequence
    motion/balance_sequence
    motion/balance_monitor
    io/led
    io/video
    system/estop
    system/kill_robot
  )
  foreach(example ${DOBOT_QUAD_EXAMPLES})
    get_filename_component(name ${example} NAME)
    get_filename_component(domain ${example} DIRECTORY)
    add_executable(${name} examples/${example}.cpp)
    target_link_libraries(${name} PRIVATE
      dobot_quad_client
      dobot_quad_capabilities
      Threads::Threads)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/examples)
    set_target_properties(${name} PROPERTIES
      RUNTIME_OUTPUT_DIRECTORY "${DOBOT_QUAD_BIN_DIR}/${domain}")
  endforeach()
endif()
