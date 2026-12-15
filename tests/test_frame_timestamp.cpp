#include "video/frame_timestamp.h"

#include <cstdlib>
#include <iostream>

using namespace fpv_streamer;

namespace {
bool check(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << "\n";
    return condition;
}
}

int main() {
    const auto monotonic_soe = frame_timestamp_metadata_from_v4l2_flags(
        V4L2_BUF_FLAG_TIMESTAMP_MONOTONIC |
        V4L2_BUF_FLAG_TSTAMP_SRC_SOE |
        V4L2_BUF_FLAG_KEYFRAME);
    if (!check(monotonic_soe.clock_domain == FrameTimestampClockDomain::Monotonic,
               "monotonic V4L2 clock flag is preserved") ||
        !check(monotonic_soe.source == FrameTimestampSource::StartOfExposure,
               "start-of-exposure timestamp source is preserved")) {
        return EXIT_FAILURE;
    }

    const auto copied_eof = frame_timestamp_metadata_from_v4l2_flags(
        V4L2_BUF_FLAG_TIMESTAMP_COPY | V4L2_BUF_FLAG_TSTAMP_SRC_EOF);
    if (!check(copied_eof.clock_domain == FrameTimestampClockDomain::Copied,
               "copied timestamp clock flag is preserved") ||
        !check(copied_eof.source == FrameTimestampSource::EndOfFrame,
               "end-of-frame timestamp source is preserved")) {
        return EXIT_FAILURE;
    }

    const auto unknown = frame_timestamp_metadata_from_v4l2_flags(
        V4L2_BUF_FLAG_TIMESTAMP_UNKNOWN | V4L2_BUF_FLAG_TSTAMP_SRC_EOF);
    if (!check(unknown.clock_domain == FrameTimestampClockDomain::Unknown,
               "unknown clock domain is not guessed") ||
        !check(unknown.source == FrameTimestampSource::EndOfFrame,
               "known source is retained even when clock domain is unknown")) {
        return EXIT_FAILURE;
    }

    std::cout << "Frame timestamp metadata tests passed\n";
    return EXIT_SUCCESS;
}
