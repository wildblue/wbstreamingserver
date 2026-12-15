#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "video/capture.h"

namespace fpv_streamer {

// Immutable, owned copy of one captured VideoFrame.
//
// This is the first migration seam toward FrameRef. It deliberately copies
// pixels because the current VideoCapture/VideoFrame API does not expose a
// reference-counted V4L2 buffer lifetime. A future zero-copy adapter must prove
// that the driver buffer cannot be re-queued while any consumer still owns it.
struct FrameSnapshot {
    int width = 0;
    int height = 0;
    int pixel_format = 0;
    uint64_t capture_timestamp = 0;
    FrameTimestampMetadata timestamp_metadata;
    uint32_t sequence = 0;
    bool is_keyframe = false;
    std::shared_ptr<const std::vector<uint8_t>> pixels;

    static std::shared_ptr<const FrameSnapshot> copy_from(const VideoFrame& frame) {
        auto snapshot = std::make_shared<FrameSnapshot>();
        snapshot->width = frame.width;
        snapshot->height = frame.height;
        snapshot->pixel_format = frame.pixel_format;
        snapshot->capture_timestamp = frame.timestamp;
        snapshot->timestamp_metadata = frame.timestamp_metadata;
        snapshot->sequence = frame.sequence;
        snapshot->is_keyframe = frame.is_keyframe;
        snapshot->pixels =
            std::make_shared<const std::vector<uint8_t>>(frame.data);
        return snapshot;
    }
};

using FrameSnapshotRef = std::shared_ptr<const FrameSnapshot>;

} // namespace fpv_streamer
