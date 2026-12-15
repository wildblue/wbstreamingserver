#pragma once

#include <atomic>
#include <chrono>
#include <optional>
#include <stdexcept>
#include <thread>

#include "video/stereo_capture_coordinator.h"

namespace fpv_streamer {

// Caller-owned bounded wait policy around the synchronous coordinator.
// This object owns no camera, queue, worker thread or shutdown lifecycle.
class StereoCaptureWaiter {
public:
    explicit StereoCaptureWaiter(std::chrono::milliseconds poll_interval = std::chrono::milliseconds(1))
        : poll_interval_(poll_interval) {
        if (poll_interval_.count() <= 0) {
            throw std::invalid_argument("StereoCaptureWaiter poll interval must be positive");
        }
    }

    std::optional<StereoFramePair> wait_for_pair(
        StereoCaptureCoordinator& coordinator,
        std::chrono::milliseconds timeout,
        const std::atomic<bool>& stop_requested) const {
        const auto effective_timeout = timeout.count() < 0
            ? std::chrono::milliseconds(0) : timeout;
        const auto deadline = std::chrono::steady_clock::now() + effective_timeout;
        do {
            if (stop_requested.load()) return std::nullopt;
            auto pair = coordinator.poll_once();
            if (stop_requested.load()) return std::nullopt;
            if (pair.has_value()) return pair;
            if (std::chrono::steady_clock::now() >= deadline) break;
            std::this_thread::sleep_for(poll_interval_);
        } while (!stop_requested.load());
        return std::nullopt;
    }

private:
    const std::chrono::milliseconds poll_interval_;
};

} // namespace fpv_streamer
