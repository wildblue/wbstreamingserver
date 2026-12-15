#pragma once

#include <cstdint>
#include <linux/videodev2.h>

namespace fpv_streamer {

// The raw VideoFrame timestamp remains in microseconds. These enums describe
// the clock/source advertised by the capture API; Unknown is never guessed.
enum class FrameTimestampClockDomain : uint8_t {
    Unknown,
    Monotonic,
    Copied
};

enum class FrameTimestampSource : uint8_t {
    Unknown,
    EndOfFrame,
    StartOfExposure
};

struct FrameTimestampMetadata {
    FrameTimestampClockDomain clock_domain = FrameTimestampClockDomain::Unknown;
    FrameTimestampSource source = FrameTimestampSource::Unknown;
};

inline FrameTimestampMetadata frame_timestamp_metadata_from_v4l2_flags(
    uint32_t flags) noexcept {
    FrameTimestampMetadata metadata;

    switch (flags & V4L2_BUF_FLAG_TIMESTAMP_MASK) {
        case V4L2_BUF_FLAG_TIMESTAMP_MONOTONIC:
            metadata.clock_domain = FrameTimestampClockDomain::Monotonic;
            break;
        case V4L2_BUF_FLAG_TIMESTAMP_COPY:
            metadata.clock_domain = FrameTimestampClockDomain::Copied;
            break;
        default:
            metadata.clock_domain = FrameTimestampClockDomain::Unknown;
            break;
    }

    switch (flags & V4L2_BUF_FLAG_TSTAMP_SRC_MASK) {
        case V4L2_BUF_FLAG_TSTAMP_SRC_EOF:
            metadata.source = FrameTimestampSource::EndOfFrame;
            break;
        case V4L2_BUF_FLAG_TSTAMP_SRC_SOE:
            metadata.source = FrameTimestampSource::StartOfExposure;
            break;
        default:
            metadata.source = FrameTimestampSource::Unknown;
            break;
    }

    return metadata;
}

} // namespace fpv_streamer
