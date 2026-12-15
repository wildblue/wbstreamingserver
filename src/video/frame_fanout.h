#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <vector>

#include "video/frame_queue.h"

namespace fpv_streamer {

struct FrameFanoutStats {
    size_t active_consumers = 0;
    uint64_t snapshot_copies = 0;
    uint64_t snapshot_failures = 0;
    uint64_t accepted_deliveries = 0;
    uint64_t delivery_failures = 0;
};

// Publishes one immutable frame snapshot to independent bounded consumer queues.
//
// Each consumer owns its queue and worker. A slow consumer can only overflow
// its own queue. No pixel copy is made when there are no active consumers.
// Snapshot creation and queue delivery failures are contained here so optional
// fan-out cannot throw through the live frame-processing loop.
class FrameFanout {
public:
    using ConsumerQueue = std::shared_ptr<BoundedFrameQueue>;

    FrameFanout() = default;
    ~FrameFanout() { close(); }

    FrameFanout(const FrameFanout&) = delete;
    FrameFanout& operator=(const FrameFanout&) = delete;

    ConsumerQueue subscribe(size_t max_frames, size_t max_bytes,
                            FrameQueueOverflowPolicy overflow_policy) {
        auto queue = std::make_shared<BoundedFrameQueue>(
            max_frames, max_bytes, overflow_policy);

        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) {
            queue->close();
            throw std::logic_error("cannot subscribe to a closed frame fan-out");
        }
        consumers_.push_back(queue);
        return queue;
    }

    // Returns the number of consumer queues that accepted this frame.
    // The single snapshot is shared by all consumers; each queue applies its
    // own capacity and overflow policy without waiting for queue space.
    size_t publish(const VideoFrame& frame) {
        std::vector<ConsumerQueue> targets;
        try {
            targets = collect_active_consumers();
        } catch (...) {
            return 0;
        }
        if (targets.empty()) {
            return 0;
        }

        FrameSnapshotRef snapshot;
        try {
            snapshot = FrameSnapshot::copy_from(frame);
        } catch (...) {
            std::lock_guard<std::mutex> lock(mutex_);
            ++stats_.snapshot_failures;
            return 0;
        }

        size_t accepted = 0;
        uint64_t failures = 0;
        for (const auto& queue : targets) {
            try {
                if (queue->try_push(snapshot)) {
                    ++accepted;
                }
            } catch (...) {
                ++failures;
            }
        }

        {
            std::lock_guard<std::mutex> lock(mutex_);
            ++stats_.snapshot_copies;
            stats_.accepted_deliveries += accepted;
            stats_.delivery_failures += failures;
        }
        return accepted;
    }

    FrameFanoutStats stats() const {
        std::lock_guard<std::mutex> lock(mutex_);
        FrameFanoutStats result = stats_;
        for (const auto& weak_queue : consumers_) {
            if (const auto queue = weak_queue.lock()) {
                if (!queue->stats().closed) {
                    ++result.active_consumers;
                }
            }
        }
        return result;
    }

    // Closes all current consumer queues but permits new subscriptions.
    // The server calls this after its producer thread has stopped so waiting
    // consumer workers can drain accepted frames and exit. It is restart-safe.
    void close_consumers() {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& weak_queue : consumers_) {
            if (const auto queue = weak_queue.lock()) {
                queue->close();
            }
        }
        consumers_.clear();
    }

    // Permanently closes this fan-out. Accepted frames remain drainable.
    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) return;
        closed_ = true;
        for (const auto& weak_queue : consumers_) {
            if (const auto queue = weak_queue.lock()) {
                queue->close();
            }
        }
        consumers_.clear();
    }

private:
    std::vector<ConsumerQueue> collect_active_consumers() {
        std::vector<ConsumerQueue> active;
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) return active;

        auto out = consumers_.begin();
        for (auto it = consumers_.begin(); it != consumers_.end(); ++it) {
            if (auto queue = it->lock()) {
                if (!queue->stats().closed) {
                    active.push_back(queue);
                    *out++ = *it;
                }
            }
        }
        consumers_.erase(out, consumers_.end());
        return active;
    }

    mutable std::mutex mutex_;
    std::vector<std::weak_ptr<BoundedFrameQueue>> consumers_;
    FrameFanoutStats stats_;
    bool closed_ = false;
};

} // namespace fpv_streamer
