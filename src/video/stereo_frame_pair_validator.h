#pragma once

#include <cstdint>

#include "video/frame_timestamp.h"

namespace fpv_streamer {

enum class StereoFramePairingStatus : uint8_t {
    WithinSkew,
    NonComparableTimestampKind,
    UnknownTimestampSource,
    MismatchedTimestampSource,
    SkewExceeded
};

struct StereoFramePairingResult {
    StereoFramePairingStatus status = StereoFramePairingStatus::NonComparableTimestampKind;
    bool has_comparable_timestamps = false;
    bool right_is_later = false;
    uint64_t absolute_skew_us = 0;

    bool accepted() const noexcept {
        return status == StereoFramePairingStatus::WithinSkew;
    }
};

// Validates one candidate left/right pair. It does not acquire frames, buffer
// candidates, retry stale frames or guarantee synchronized exposure.
class StereoFramePairValidator {
public:
    // The skew limit is mandatory: the caller must choose a policy explicitly.
    explicit StereoFramePairValidator(uint64_t max_skew_us) noexcept
        : max_skew_us_(max_skew_us) {}

    StereoFramePairingResult evaluate(
        uint64_t left_timestamp_us,
        const FrameTimestampMetadata& left_metadata,
        uint64_t right_timestamp_us,
        const FrameTimestampMetadata& right_metadata) const noexcept {
        StereoFramePairingResult result;

        // Only explicitly monotonic timestamps can be compared directly.
        // Copied timestamps do not identify their underlying clock domain.
        if (left_metadata.kind != FrameTimestampKind::Monotonic ||
            right_metadata.kind != FrameTimestampKind::Monotonic) {
            result.status = StereoFramePairingStatus::NonComparableTimestampKind;
            return result;
        }

        // Compare timestamps only when both drivers identify the same capture
        // point (SOE/SOE or EOF/EOF).
        if (left_metadata.source == FrameTimestampSource::Unknown ||
            right_metadata.source == FrameTimestampSource::Unknown) {
            result.status = StereoFramePairingStatus::UnknownTimestampSource;
            return result;
        }
        if (left_metadata.source != right_metadata.source) {
            result.status = StereoFramePairingStatus::MismatchedTimestampSource;
            return result;
        }

        result.has_comparable_timestamps = true;
        if (right_timestamp_us >= left_timestamp_us) {
            result.right_is_later = true;
            result.absolute_skew_us = right_timestamp_us - left_timestamp_us;
        } else {
            result.right_is_later = false;
            result.absolute_skew_us = left_timestamp_us - right_timestamp_us;
        }

        result.status = result.absolute_skew_us <= max_skew_us_
            ? StereoFramePairingStatus::WithinSkew
            : StereoFramePairingStatus::SkewExceeded;
        return result;
    }

    uint64_t max_skew_us() const noexcept {
        return max_skew_us_;
    }

private:
    uint64_t max_skew_us_;
};

} // namespace fpv_streamer
