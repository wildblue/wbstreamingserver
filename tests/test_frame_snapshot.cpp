#include "video/frame_snapshot.h"

#include <cstdlib>
#include <iostream>
#include <type_traits>
#include <utility>

using namespace fpv_streamer;

namespace {
bool check(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << "\n";
    return condition;
}
}

int main() {
    static_assert(std::is_const_v<
        std::remove_reference_t<decltype(*std::declval<FrameSnapshotRef>().get()->pixels)>>,
        "snapshot pixel storage must be const");

    VideoFrame source(640, 480, 7, 123456789ULL, 42);
    source.data = {0, 1, 2, 3, 4, 5};
    source.is_keyframe = true;
    source.timestamp_metadata.clock_domain = FrameTimestampClockDomain::Monotonic;
    source.timestamp_metadata.source = FrameTimestampSource::StartOfExposure;

    const FrameSnapshotRef snapshot = FrameSnapshot::copy_from(source);
    if (!check(snapshot != nullptr, "snapshot created") ||
        !check(snapshot->width == 640 && snapshot->height == 480, "dimensions preserved") ||
        !check(snapshot->pixel_format == 7, "pixel format preserved") ||
        !check(snapshot->capture_timestamp == 123456789ULL, "capture timestamp preserved") ||
        !check(snapshot->sequence == 42, "sequence preserved") ||
        !check(snapshot->is_keyframe, "keyframe metadata preserved") ||
        !check(snapshot->timestamp_metadata.clock_domain == FrameTimestampClockDomain::Monotonic,
               "timestamp clock domain preserved") ||
        !check(snapshot->timestamp_metadata.source == FrameTimestampSource::StartOfExposure,
               "timestamp source preserved") ||
        !check(snapshot->pixels && *snapshot->pixels == source.data, "pixel bytes copied")) {
        return EXIT_FAILURE;
    }

    // Legacy processors may still mutate VideoFrame. The captured snapshot
    // must remain byte-for-byte unchanged after that mutation.
    source.data[0] = 99;
    source.data.push_back(6);
    if (!check((*snapshot->pixels == std::vector<uint8_t>{0, 1, 2, 3, 4, 5}),
               "source mutation cannot alter snapshot")) {
        return EXIT_FAILURE;
    }

    const auto second = FrameSnapshot::copy_from(source);
    if (!check(second->pixels != snapshot->pixels, "each snapshot owns an independent pixel copy") ||
        !check(snapshot->sequence == 42, "earlier snapshot metadata remains stable")) {
        return EXIT_FAILURE;
    }

    std::cout << "Immutable frame snapshot tests passed\n";
    return EXIT_SUCCESS;
}
