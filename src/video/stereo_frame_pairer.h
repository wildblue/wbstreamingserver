#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>

#include "video/video_frame.h"
#include "video/stereo_frame_pair_validator.h"

namespace fpv_streamer {

struct StereoFramePair {
    std::unique_ptr<VideoFrame> left;
    std::unique_ptr<VideoFrame> right;
    std::uint64_t absolute_skew_us = 0;
};

struct StereoFramePairerStats {
    std::uint64_t pairs_emitted = 0;
    std::uint64_t left_frames_dropped = 0;
    std::uint64_t right_frames_dropped = 0;
    std::uint64_t non_comparable_candidates = 0;
    std::size_t pending_left = 0;
    std::size_t pending_right = 0;
};

// Bounded, ownership-transferring candidate pairer. It selects only pairs whose
// source timestamps can be compared under StereoFramePairValidator's contract.
// It does not acquire frames, calibrate clocks or guarantee synchronized exposure.
class StereoFramePairer {
public:
    StereoFramePairer(std::uint64_t max_skew_us, std::size_t max_pending_per_camera)
        : validator_(max_skew_us), max_pending_per_camera_(max_pending_per_camera) {
        if (max_pending_per_camera_ == 0) {
            throw std::invalid_argument("StereoFramePairer queue capacity must be positive");
        }
    }

    bool push_left(std::unique_ptr<VideoFrame> frame) {
        return push(std::move(frame), left_frames_, true);
    }

    bool push_right(std::unique_ptr<VideoFrame> frame) {
        return push(std::move(frame), right_frames_, false);
    }

    std::optional<StereoFramePair> try_pop_pair() {
        std::lock_guard<std::mutex> lock(mutex_);
        while (!left_frames_.empty() && !right_frames_.empty()) {
            const VideoFrame& left = *left_frames_.front();
            const VideoFrame& right = *right_frames_.front();
            const auto result = validator_.evaluate(
                left.timestamp, left.timestamp_metadata,
                right.timestamp, right.timestamp_metadata);

            if (result.accepted()) {
                StereoFramePair pair;
                pair.left = std::move(left_frames_.front());
                pair.right = std::move(right_frames_.front());
                pair.absolute_skew_us = result.absolute_skew_us;
                left_frames_.pop_front();
                right_frames_.pop_front();
                ++stats_.pairs_emitted;
                return pair;
            }

            if (result.status == StereoFramePairingStatus::SkewExceeded) {
                // Keep the newer candidate and retry it against the next frame
                // from the older side on the next loop iteration.
                if (result.right_is_later) {
                    left_frames_.pop_front();
                    ++stats_.left_frames_dropped;
                } else {
                    right_frames_.pop_front();
                    ++stats_.right_frames_dropped;
                }
                continue;
            }

            // The clocks/capture points cannot be compared safely. Neither
            // candidate can be declared older, so reject this candidate pair.
            left_frames_.pop_front();
            right_frames_.pop_front();
            ++stats_.left_frames_dropped;
            ++stats_.right_frames_dropped;
            ++stats_.non_comparable_candidates;
        }
        return std::nullopt;
    }

    StereoFramePairerStats stats() const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto result = stats_;
        result.pending_left = left_frames_.size();
        result.pending_right = right_frames_.size();
        return result;
    }

private:
    bool push(std::unique_ptr<VideoFrame> frame,
              std::deque<std::unique_ptr<VideoFrame>>& queue,
              bool is_left) {
        if (!frame) {
            return false;
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue.size() >= max_pending_per_camera_) {
            queue.pop_front();
            if (is_left) {
                ++stats_.left_frames_dropped;
            } else {
                ++stats_.right_frames_dropped;
            }
        }
        queue.push_back(std::move(frame));
        return true;
    }

    StereoFramePairValidator validator_;
    const std::size_t max_pending_per_camera_;
    mutable std::mutex mutex_;
    std::deque<std::unique_ptr<VideoFrame>> left_frames_;
    std::deque<std::unique_ptr<VideoFrame>> right_frames_;
    StereoFramePairerStats stats_;
};

} // namespace fpv_streamer
