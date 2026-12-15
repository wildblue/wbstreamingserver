#pragma once

#include <cstdint>
#include <vector>

#include "video/frame_timestamp.h"

namespace fpv_streamer {

// Owned raw frame payload and source timing metadata. Kept independent of
// camera capture, OpenCV conversion and device configuration.
struct VideoFrame {
    std::vector<std::uint8_t> data;
    int width;
    int height;
    int pixel_format;
    // Timestamp value is in microseconds; metadata identifies its V4L2 timestamp kind
    // domain and capture point. Unknown is preserved rather than inferred.
    std::uint64_t timestamp;
    FrameTimestampMetadata timestamp_metadata;
    std::uint32_t sequence;
    bool is_keyframe;

    VideoFrame()
        : width(0), height(0), pixel_format(0), timestamp(0), sequence(0), is_keyframe(false) {}

    VideoFrame(int w, int h, int fmt, std::uint64_t ts, std::uint32_t seq)
        : width(w), height(h), pixel_format(fmt), timestamp(ts), sequence(seq), is_keyframe(false) {}
};

} // namespace fpv_streamer
