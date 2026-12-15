#pragma once

#include <atomic>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>

#include "video/frame_queue.h"

namespace fpv_streamer {

struct FrameConsumerWorkerStats {
    uint64_t processed_frames = 0;
    uint64_t failed_frames = 0;
    uint32_t last_sequence = 0;
    bool started = false;
    bool stopped = false;
};

// Runs one sink callback away from the producer thread.
//
// The worker owns a reference to one consumer queue. stop() closes that queue,
// drains frames already accepted, and joins the worker. A callback must return
// in bounded time; C++ cannot safely cancel arbitrary sink code during stop().
class FrameConsumerWorker {
public:
    using FrameHandler = std::function<void(const FrameSnapshotRef&)>;
    using ErrorHandler = std::function<void(uint32_t sequence, std::exception_ptr error)>;

    FrameConsumerWorker(std::shared_ptr<BoundedFrameQueue> queue,
                        FrameHandler handler,
                        ErrorHandler error_handler = {})
        : queue_(std::move(queue)),
          handler_(std::move(handler)),
          error_handler_(std::move(error_handler)) {
        if (!queue_) {
            throw std::invalid_argument("frame consumer worker requires a queue");
        }
        if (!handler_) {
            throw std::invalid_argument("frame consumer worker requires a handler");
        }
    }

    ~FrameConsumerWorker() {
        stop();
    }

    FrameConsumerWorker(const FrameConsumerWorker&) = delete;
    FrameConsumerWorker& operator=(const FrameConsumerWorker&) = delete;

    // A worker is intentionally one-shot. Create a new worker and queue when a
    // consumer is restarted, so lifecycle and queue ownership stay explicit.
    bool start() {
        std::lock_guard<std::mutex> lock(lifecycle_mutex_);
        if (state_.load() != State::Created) {
            return false;
        }

        state_.store(State::Running);
        try {
            thread_ = std::thread(&FrameConsumerWorker::run, this);
        } catch (...) {
            state_.store(State::Stopped);
            queue_->close();
            throw;
        }
        started_.store(true);
        return true;
    }

    // Idempotent. Accepted queue entries are processed before this returns.
    // The callback must not destroy this worker from its own worker thread.
    void stop() {
        std::lock_guard<std::mutex> lock(lifecycle_mutex_);
        const State current = state_.load();
        if (current == State::Created) {
            state_.store(State::Stopped);
            queue_->close();
            return;
        }

        if (current != State::Stopped) {
            state_.store(State::Stopping);
            queue_->close();
        }

        if (thread_.joinable() && thread_.get_id() != std::this_thread::get_id()) {
            thread_.join();
        }
    }

    FrameConsumerWorkerStats stats() const {
        FrameConsumerWorkerStats result;
        result.processed_frames = processed_frames_.load();
        result.failed_frames = failed_frames_.load();
        result.last_sequence = last_sequence_.load();
        result.started = started_.load();
        result.stopped = state_.load() == State::Stopped;
        return result;
    }

private:
    enum class State {
        Created,
        Running,
        Stopping,
        Stopped
    };

    void run() noexcept {
        while (const FrameSnapshotRef frame = queue_->wait_pop()) {
            try {
                handler_(frame);
                last_sequence_.store(frame->sequence);
                processed_frames_.fetch_add(1);
            } catch (...) {
                failed_frames_.fetch_add(1);
                const std::exception_ptr error = std::current_exception();
                if (error_handler_) {
                    try {
                        error_handler_(frame->sequence, error);
                    } catch (...) {
                        // An error observer must never terminate the worker.
                    }
                }
            }
        }
        state_.store(State::Stopped);
    }

    std::shared_ptr<BoundedFrameQueue> queue_;
    FrameHandler handler_;
    ErrorHandler error_handler_;
    mutable std::mutex lifecycle_mutex_;
    std::thread thread_;
    std::atomic<State> state_{State::Created};
    std::atomic<bool> started_{false};
    std::atomic<uint64_t> processed_frames_{0};
    std::atomic<uint64_t> failed_frames_{0};
    std::atomic<uint32_t> last_sequence_{0};
};

} // namespace fpv_streamer
