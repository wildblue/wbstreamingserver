#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

#include "video/ivideo_frame_source.h"
#include "video/stereo_frame_pairer.h"

namespace fpv_streamer {

// Synchronous orchestration boundary for two non-blocking frame sources.
// poll_once() is called by one owning worker thread; this class creates no
// threads and leaves scheduling, timeout and shutdown policy to its caller.
class StereoCaptureCoordinator {
public:
    StereoCaptureCoordinator(IVideoFrameSource& left_source,
                             IVideoFrameSource& right_source,
                             std::uint64_t max_pair_skew_us,
                             std::size_t max_pending_per_camera)
        : left_source_(left_source),
          right_source_(right_source),
          pairer_(max_pair_skew_us, max_pending_per_camera) {}

    std::optional<StereoFramePair> poll_once() {
        // Poll both sides on every pass. A missing frame on one side must not
        // prevent the other source from making progress.
        auto left = left_source_.try_capture_frame();
        auto right = right_source_.try_capture_frame();

        if (left) {
            pairer_.push_left(std::move(left));
        }
        if (right) {
            pairer_.push_right(std::move(right));
        }
        return pairer_.try_pop_pair();
    }

    StereoFramePairerStats stats() const {
        return pairer_.stats();
    }

private:
    IVideoFrameSource& left_source_;
    IVideoFrameSource& right_source_;
    StereoFramePairer pairer_;
};

} // namespace fpv_streamer
