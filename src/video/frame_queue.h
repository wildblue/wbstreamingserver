#pragma once

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <stdexcept>
#include <utility>

#include "video/frame_snapshot.h"

namespace fpv_streamer {

enum class FrameQueueOverflowPolicy {
    DropNewest,
    DropOldest
};

struct FrameQueueStats {
    size_t queued_frames = 0;
    size_t queued_bytes = 0;
    size_t high_watermark_frames = 0;
    size_t high_watermark_bytes = 0;
    uint64_t accepted_frames = 0;
    uint64_t popped_frames = 0;
    uint64_t dropped_frames = 0;
    uint64_t rejected_frames = 0;
    bool closed = false;
};

// A bounded, thread-safe FIFO for one frame consumer.
//
// The queue owns references, not pixel copies. A caller should create one
// queue per consumer so a slow sink cannot consume another sink's budget.
// try_push() never waits for capacity: overflow is handled by the selected
// policy. wait_pop() is intended for that consumer's worker thread. The byte
// budget counts pixel payload bytes only; it excludes metadata and allocator overhead.
class BoundedFrameQueue {
public:
    BoundedFrameQueue(size_t max_frames, size_t max_bytes,
                      FrameQueueOverflowPolicy overflow_policy)
        : max_frames_(max_frames),
          max_bytes_(max_bytes),
          overflow_policy_(overflow_policy) {
        if (max_frames_ == 0 || max_bytes_ == 0) {
            throw std::invalid_argument("frame queue limits must be greater than zero");
        }
    }

    BoundedFrameQueue(const BoundedFrameQueue&) = delete;
    BoundedFrameQueue& operator=(const BoundedFrameQueue&) = delete;

    bool try_push(FrameSnapshotRef frame) {
        if (!frame || !frame->pixels || frame->pixels->empty()) {
            std::lock_guard<std::mutex> lock(mutex_);
            ++stats_.rejected_frames;
            return false;
        }

        const size_t frame_bytes = frame->pixels->size();
        std::unique_lock<std::mutex> lock(mutex_);

        if (stats_.closed) {
            ++stats_.rejected_frames;
            return false;
        }
        if (frame_bytes > max_bytes_) {
            ++stats_.dropped_frames;
            return false;
        }

        if (would_overflow(frame_bytes) &&
            overflow_policy_ == FrameQueueOverflowPolicy::DropNewest) {
            ++stats_.dropped_frames;
            return false;
        }

        while (would_overflow(frame_bytes)) {
            stats_.queued_bytes -= queue_.front().bytes;
            queue_.pop_front();
            ++stats_.dropped_frames;
        }

        queue_.push_back(Entry{std::move(frame), frame_bytes});
        stats_.queued_bytes += frame_bytes;
        ++stats_.accepted_frames;
        stats_.queued_frames = queue_.size();
        if (stats_.queued_frames > stats_.high_watermark_frames) {
            stats_.high_watermark_frames = stats_.queued_frames;
        }
        if (stats_.queued_bytes > stats_.high_watermark_bytes) {
            stats_.high_watermark_bytes = stats_.queued_bytes;
        }

        lock.unlock();
        condition_.notify_one();
        return true;
    }

    FrameSnapshotRef try_pop() {
        std::lock_guard<std::mutex> lock(mutex_);
        return pop_locked();
    }

    // Returns an empty reference only when the queue is closed and drained.
    FrameSnapshotRef wait_pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait(lock, [this] { return stats_.closed || !queue_.empty(); });
        return pop_locked();
    }

    // Closing rejects future pushes but permits the consumer to drain frames
    // already accepted. Once drained, wait_pop() returns an empty reference.
    void close() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stats_.closed = true;
        }
        condition_.notify_all();
    }

    FrameQueueStats stats() const {
        std::lock_guard<std::mutex> lock(mutex_);
        FrameQueueStats result = stats_;
        result.queued_frames = queue_.size();
        return result;
    }

private:
    struct Entry {
        FrameSnapshotRef frame;
        size_t bytes;
    };

    bool would_overflow(size_t incoming_bytes) const {
        return queue_.size() >= max_frames_ ||
               incoming_bytes > max_bytes_ - stats_.queued_bytes;
    }

    FrameSnapshotRef pop_locked() {
        if (queue_.empty()) {
            return {};
        }
        Entry entry = std::move(queue_.front());
        queue_.pop_front();
        stats_.queued_bytes -= entry.bytes;
        stats_.queued_frames = queue_.size();
        ++stats_.popped_frames;
        return std::move(entry.frame);
    }

    const size_t max_frames_;
    const size_t max_bytes_;
    const FrameQueueOverflowPolicy overflow_policy_;
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    std::deque<Entry> queue_;
    FrameQueueStats stats_;
};

} // namespace fpv_streamer
