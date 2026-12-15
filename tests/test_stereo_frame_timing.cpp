#include "video/capture.h"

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
    VideoFrame left(2, 2, V4L2_PIX_FMT_YUV420, 1001, 17);
    left.timestamp_metadata.kind = FrameTimestampKind::Monotonic;
    left.timestamp_metadata.source = FrameTimestampSource::StartOfExposure;

    VideoFrame right(2, 2, V4L2_PIX_FMT_YUV420, 2002, 29);
    right.timestamp_metadata.kind = FrameTimestampKind::Copied;
    right.timestamp_metadata.source = FrameTimestampSource::EndOfFrame;

    StereoFrame stereo;
    stereo.set_source_timing(left, &right);

    if (!check(stereo.left_capture_timestamp == 1001,
               "left source timestamp is preserved") ||
        !check(stereo.right_capture_timestamp == 2002,
               "right source timestamp is preserved") ||
        !check(stereo.left_sequence == 17 && stereo.right_sequence == 29,
               "per-camera source sequences are preserved") ||
        !check(stereo.left_timestamp_metadata.kind == FrameTimestampKind::Monotonic &&
               stereo.left_timestamp_metadata.source == FrameTimestampSource::StartOfExposure,
               "left timestamp kind and source are preserved") ||
        !check(stereo.right_timestamp_metadata.kind == FrameTimestampKind::Copied &&
               stereo.right_timestamp_metadata.source == FrameTimestampSource::EndOfFrame,
               "right timestamp kind and source are preserved")) {
        return EXIT_FAILURE;
    }

    stereo.set_source_timing(left);
    if (!check(stereo.left_capture_timestamp == 1001 && stereo.left_sequence == 17,
               "single-camera mode retains left source timing") ||
        !check(stereo.right_capture_timestamp == 0 && stereo.right_sequence == 0,
               "single-camera mode clears absent right source timing") ||
        !check(stereo.right_timestamp_metadata.kind == FrameTimestampKind::Unknown &&
               stereo.right_timestamp_metadata.source == FrameTimestampSource::Unknown,
               "absent right camera metadata returns to unknown")) {
        return EXIT_FAILURE;
    }

    std::cout << "Stereo frame timing tests passed\n";
    return EXIT_SUCCESS;
}
