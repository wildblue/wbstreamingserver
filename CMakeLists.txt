cmake_minimum_required(VERSION 3.16)
project(FPVStreamer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Buildroot compatibility
if(BUILDROOT_TC_DIR)
    message(STATUS "Building for Buildroot cross-compilation")
    set(CMAKE_SYSTEM_NAME Linux)
    set(CMAKE_SYSTEM_PROCESSOR arm)
    set(CMAKE_C_COMPILER ${BUILDROOT_TC_DIR}/usr/bin/arm-linux-gnueabihf-gcc)
    set(CMAKE_CXX_COMPILER ${BUILDROOT_TC_DIR}/usr/bin/arm-linux-gnueabihf-g++)
    set(CMAKE_FIND_ROOT_PATH ${BUILDROOT_TC_DIR}/usr)
    set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
    set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
    set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
endif()

# Platform detection
if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
    set(TARGET_ARCH "arm64")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "arm")
    set(TARGET_ARCH "arm")
else()
    set(TARGET_ARCH "x86_64")
endif()

message(STATUS "Target architecture: ${TARGET_ARCH}")
message(STATUS "Compiler: ${CMAKE_C_COMPILER}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

# Pass system information to C++ code
add_definitions(-DCMAKE_SYSTEM_PROCESSOR="${CMAKE_SYSTEM_PROCESSOR}")

# Compiler optimization for embedded targets
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -Os -ffunction-sections -fdata-sections -fmerge-constants")
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -Wl,--gc-sections -Wl,--strip-all")
endif()

# Find required packages
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)

# Core dependencies - Buildroot compatible
pkg_check_modules(V4L2 libv4l2)
if(NOT V4L2_FOUND)
    pkg_check_modules(V4L2 REQUIRED v4l2)
endif()

pkg_check_modules(FFMPEG libavcodec libavformat libavutil)
if(NOT FFMPEG_FOUND)
    pkg_check_modules(FFMPEG REQUIRED ffmpeg)
endif()

pkg_check_modules(JSON json-c)
if(NOT JSON_FOUND)
    pkg_check_modules(JSON REQUIRED json-c)
endif()

# Dependencies for hardware acceleration and stereo processing
find_library(VCHIQ_LIBRARY vchiq)
find_library(MMAL_LIBRARY mmal)

# Rockchip MPP library detection
find_library(ROCKCHIP_MPP_LIBRARY rk_mpi)
if(NOT ROCKCHIP_MPP_LIBRARY)
    find_library(ROCKCHIP_MPP_LIBRARY rockchip-mpi)
endif()
if(NOT ROCKCHIP_MPP_LIBRARY)
    find_library(ROCKCHIP_MPP_LIBRARY rockchip-mpp)
endif()

# RGA library detection (Rockchip GPU)
find_library(RGA_LIBRARY rga)

# OpenCV is required for stereo compositing
find_package(OpenCV REQUIRED)

# Validate OpenCV installation
if(NOT OpenCV_FOUND)
    message(FATAL_ERROR "OpenCV is required for stereo compositing functionality")
endif()

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${V4L2_INCLUDE_DIRS}
    ${FFMPEG_INCLUDE_DIRS}
    ${JSON_INCLUDE_DIRS}
    ${OpenCV_INCLUDE_DIRS}
)

# Main executable
add_executable(fpv-streamer
    src/main.cpp
    src/server/server.cpp
    src/streaming/stream_manager.cpp
    src/video/capture.cpp
    src/video/pixel_converter.cpp
    src/video/encoder.cpp
    src/video/compression.cpp
    src/video/stereo_compositor.cpp
    src/recording/video_recorder.cpp
    src/recording/ffmpeg_recording_muxer.cpp
    src/detection/detection.cpp
    src/web/web_interface.cpp
    src/config/config_manager.cpp
    src/utils/logger.cpp
    src/utils/timer.cpp
)

target_link_libraries(fpv-streamer
    ${V4L2_LIBRARIES}
    ${FFMPEG_LIBRARIES}
    swscale  # Add libswscale explicitly
    ${JSON_LIBRARIES}
    ${OpenCV_LIBS}
    Threads::Threads
    m
    pthread
    dl
)

# Hardware-specific libraries
if(VCHIQ_LIBRARY)
    target_link_libraries(fpv-streamer ${VCHIQ_LIBRARY})
    target_compile_definitions(fpv-streamer HAVE_VCHIQ)
endif()

if(MMAL_LIBRARY)
    target_link_libraries(fpv-streamer ${MMAL_LIBRARY})
    target_compile_definitions(fpv-streamer HAVE_MMAL)
endif()

if(ROCKCHIP_MPP_LIBRARY)
    target_link_libraries(fpv-streamer ${ROCKCHIP_MPP_LIBRARY})
    target_compile_definitions(fpv-streamer HAVE_ROCKCHIP_MPP)
    message(STATUS "Found Rockchip MPP library: ${ROCKCHIP_MPP_LIBRARY}")
else()
    message(STATUS "Rockchip MPP library not found - will use software fallback")
endif()

if(RGA_LIBRARY)
    target_link_libraries(fpv-streamer ${RGA_LIBRARY})
    target_compile_definitions(fpv-streamer HAVE_RGA)
    message(STATUS "Found RGA library: ${RGA_LIBRARY}")
else()
    message(STATUS "RGA library not found - will use software fallback")
endif()

# Test runner executable
add_executable(fpv-test-runner
    src/testing/test_runner.cpp
    src/testing/latency_tester.cpp
    src/video/stereo_compositor.cpp
    src/video/capture.cpp
    src/video/encoder.cpp
    src/web/web_interface.cpp
    src/config/config_manager.cpp
    src/utils/logger.cpp
    src/utils/timer.cpp
)

target_link_libraries(fpv-test-runner
    ${V4L2_LIBRARIES}
    ${FFMPEG_LIBRARIES}
    swscale  # Add libswscale explicitly
    ${JSON_LIBRARIES}
    ${OpenCV_LIBS}
    Threads::Threads
    m
    pthread
    dl
)

# Add hardware-specific libraries to test runner
if(ROCKCHIP_MPP_LIBRARY)
    target_link_libraries(fpv-test-runner ${ROCKCHIP_MPP_LIBRARY})
endif()

if(RGA_LIBRARY)
    target_link_libraries(fpv-test-runner ${RGA_LIBRARY})
endif()

if(VCHIQ_LIBRARY)
    target_link_libraries(fpv-test-runner ${VCHIQ_LIBRARY})
endif()

if(MMAL_LIBRARY)
    target_link_libraries(fpv-test-runner ${MMAL_LIBRARY})
endif()

# Platform-specific optimizations
if(TARGET_ARCH STREQUAL "arm64")
    target_compile_options(fpv-streamer PRIVATE -march=native -mtune=native)
elseif(TARGET_ARCH STREQUAL "arm")
    target_compile_options(fpv-streamer PRIVATE -march=armv7-a -mfpu=neon -mfloat-abi=hard)
endif()

# Binary size optimization
set_target_properties(fpv-streamer PROPERTIES
    CMAKE_INTERPROCEDURAL_OPTIMIZATION ON
    COMPILE_FLAGS "-flto"
    LINK_FLAGS "-flto -Wl,--gc-sections"
)

install(TARGETS fpv-streamer fpv-test-runner DESTINATION bin)

enable_testing()

# Adaptive saliency mask type and compression pipeline regression tests.
add_executable(fpv-video-compression-test
    tests/test_video_compression.cpp
    src/video/compression.cpp
    src/utils/logger.cpp
)
target_include_directories(fpv-video-compression-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${OpenCV_INCLUDE_DIRS})
target_link_libraries(fpv-video-compression-test ${OpenCV_LIBS} Threads::Threads)
add_test(NAME video-compression-saliency-mask COMMAND fpv-video-compression-test)

# Focused, dependency-light RTP/H.264 packetizer unit tests.

# Web management security and HTTP request regression tests.
add_executable(fpv-web-security-test
    tests/test_web_interface_security.cpp
    src/web/web_interface.cpp
    src/config/config_manager.cpp
    src/utils/logger.cpp
)
target_include_directories(fpv-web-security-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(fpv-web-security-test Threads::Threads)
add_test(NAME web-interface-security COMMAND fpv-web-security-test)


# Camera-independent V4L2 pixel-format conversion tests.
add_executable(fpv-pixel-converter-test
    tests/test_pixel_converter.cpp
    src/video/pixel_converter.cpp
)
target_include_directories(fpv-pixel-converter-test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(fpv-pixel-converter-test ${OpenCV_LIBS})
add_test(NAME v4l2-pixel-conversion COMMAND fpv-pixel-converter-test)

# Immutable owned snapshot adapter for the legacy mutable VideoFrame API.
add_executable(fpv-frame-snapshot-test tests/test_frame_snapshot.cpp)
target_include_directories(fpv-frame-snapshot-test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${OpenCV_INCLUDE_DIRS}
)
add_test(NAME immutable-frame-snapshot COMMAND fpv-frame-snapshot-test)

add_executable(fpv-frame-timestamp-test tests/test_frame_timestamp.cpp)
target_include_directories(fpv-frame-timestamp-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
add_test(NAME frame-timestamp-metadata COMMAND fpv-frame-timestamp-test)

add_executable(fpv-stereo-frame-timing-test tests/test_stereo_frame_timing.cpp)
target_include_directories(fpv-stereo-frame-timing-test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(fpv-stereo-frame-timing-test PRIVATE Threads::Threads ${OpenCV_LIBS})
add_test(NAME stereo-frame-timing COMMAND fpv-stereo-frame-timing-test)

add_executable(fpv-stereo-frame-pair-validator-test tests/test_stereo_frame_pair_validator.cpp)
target_include_directories(fpv-stereo-frame-pair-validator-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
add_test(NAME stereo-frame-pair-validator COMMAND fpv-stereo-frame-pair-validator-test)

# Bounded timestamp-based stereo candidate pairing, independent of camera capture.
add_executable(fpv-stereo-frame-pairer-test tests/test_stereo_frame_pairer.cpp)
target_include_directories(fpv-stereo-frame-pairer-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(fpv-stereo-frame-pairer-test PRIVATE Threads::Threads)
add_test(NAME stereo-frame-pairer COMMAND fpv-stereo-frame-pairer-test)

# Synchronous coordinator over injectable non-blocking frame sources.
add_executable(fpv-stereo-capture-coordinator-test tests/test_stereo_capture_coordinator.cpp)
target_include_directories(fpv-stereo-capture-coordinator-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(fpv-stereo-capture-coordinator-test PRIVATE Threads::Threads)
add_test(NAME stereo-capture-coordinator COMMAND fpv-stereo-capture-coordinator-test)

# Stereo pairing configuration defaults and key-value file round-trip.
add_executable(fpv-stereo-pairing-config-test
    tests/test_stereo_pairing_config.cpp
    src/config/config_manager.cpp
    src/utils/logger.cpp
)
target_include_directories(fpv-stereo-pairing-config-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(fpv-stereo-pairing-config-test PRIVATE Threads::Threads)
add_test(NAME stereo-pairing-configuration COMMAND fpv-stereo-pairing-config-test)

# Bounded consumer wait/cancellation policy for stereo pairing.
add_executable(fpv-stereo-capture-waiter-test tests/test_stereo_capture_waiter.cpp)
target_include_directories(fpv-stereo-capture-waiter-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(fpv-stereo-capture-waiter-test PRIVATE Threads::Threads)
add_test(NAME stereo-capture-waiter COMMAND fpv-stereo-capture-waiter-test)

# Timestamp pairing must reject successful sample-image fallback initialization.
add_executable(fpv-stereo-capture-policy-test tests/test_stereo_capture_policy.cpp)
target_include_directories(fpv-stereo-capture-policy-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
add_test(NAME stereo-capture-source-eligibility COMMAND fpv-stereo-capture-policy-test)

# Manager-level regression: initialize() succeeds via sample fallback, but
# timestamp-pairing startup must reject the synthetic sources.
add_executable(fpv-stereo-manager-fallback-test
    tests/test_stereo_manager_fallback.cpp
    src/video/capture.cpp
    src/video/pixel_converter.cpp
    src/config/config_manager.cpp
    src/utils/logger.cpp
)
target_include_directories(fpv-stereo-manager-fallback-test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${V4L2_INCLUDE_DIRS}
    ${JSON_INCLUDE_DIRS}
    ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(fpv-stereo-manager-fallback-test
    ${V4L2_LIBRARIES}
    ${JSON_LIBRARIES}
    ${OpenCV_LIBS}
    Threads::Threads
    m pthread dl
)
add_test(NAME stereo-manager-sample-fallback COMMAND fpv-stereo-manager-fallback-test)

# Bounded per-consumer queue for immutable frame references.
add_executable(fpv-frame-queue-test tests/test_frame_queue.cpp)
target_include_directories(fpv-frame-queue-test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(fpv-frame-queue-test PRIVATE Threads::Threads)
add_test(NAME bounded-frame-queue COMMAND fpv-frame-queue-test)

# Shared immutable raw/processed frame fan-out.
add_executable(fpv-frame-fanout-test tests/test_frame_fanout.cpp)
target_include_directories(fpv-frame-fanout-test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(fpv-frame-fanout-test PRIVATE Threads::Threads)
add_test(NAME raw-frame-fanout COMMAND fpv-frame-fanout-test)

# Generic worker for isolated, bounded frame-sink callbacks.
add_executable(fpv-frame-consumer-worker-test tests/test_frame_consumer_worker.cpp)
target_include_directories(fpv-frame-consumer-worker-test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(fpv-frame-consumer-worker-test PRIVATE Threads::Threads)
add_test(NAME frame-consumer-worker COMMAND fpv-frame-consumer-worker-test)

# Diagnostic benchmark for producer-side immutable frame fan-out overhead.
add_executable(fpv-frame-fanout-benchmark tools/benchmark_frame_fanout.cpp)
target_include_directories(fpv-frame-fanout-benchmark PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(fpv-frame-fanout-benchmark PRIVATE Threads::Threads)
add_executable(fpv-rtp-packetizer-test tests/test_rtp_packetizer.cpp)
target_include_directories(fpv-rtp-packetizer-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
add_test(NAME rtp-h264-packetizer COMMAND fpv-rtp-packetizer-test)
add_executable(fpv-hevc-rtp-packetizer-test tests/test_h265_rtp_packetizer.cpp)
target_include_directories(fpv-hevc-rtp-packetizer-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
add_test(NAME rtp-hevc-packetizer COMMAND fpv-hevc-rtp-packetizer-test)

# Python standard-library tests for RTP impairment and sequence accounting.
find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_test(NAME rtp-transport-impairment-unit
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_rtp_impairment.py)
add_test(NAME lowlight-cpu-benchmark-harness
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_lowlight_benchmark.py)

# Synthetic encoded-stream recording tests. No camera or writable system path required.
add_executable(fpv-video-recorder-test
    tests/test_video_recorder.cpp
    src/recording/video_recorder.cpp
    src/recording/ffmpeg_recording_muxer.cpp
    src/video/encoder.cpp
    src/utils/logger.cpp
)
target_include_directories(fpv-video-recorder-test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${FFMPEG_INCLUDE_DIRS}
    ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(fpv-video-recorder-test
    ${FFMPEG_LIBRARIES}
    swscale
    ${OpenCV_LIBS}
    Threads::Threads
)
add_test(NAME video-recorder-muxing COMMAND fpv-video-recorder-test)

# Exercise recording through the real Server startup/frame/shutdown path using
# its deterministic synthetic capture fallback. FFprobe verifies the file.
add_test(NAME server-recording-e2e
    COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_server_recording.py
            $<TARGET_FILE:fpv-streamer>)
