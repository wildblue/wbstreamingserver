#include "video/stereo_frame_pair_validator.h"

#include <cstdlib>
#include <iostream>

using namespace fpv_streamer;

namespace {
bool check(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << "\n";
    return condition;
}

FrameTimestampMetadata metadata(FrameTimestampKind kind, FrameTimestampSource source) {
    FrameTimestampMetadata result;
    result.kind = kind;
    result.source = source;
    return result;
}
}

int main() {
    const auto monotonic_soe = metadata(
        FrameTimestampKind::Monotonic, FrameTimestampSource::StartOfExposure);
    const auto monotonic_eof = metadata(
        FrameTimestampKind::Monotonic, FrameTimestampSource::EndOfFrame);

    StereoFramePairValidator validator(250);
    const auto right_later = validator.evaluate(1000, monotonic_soe, 1250, monotonic_soe);
    if (!check(right_later.accepted(), "pair at the skew boundary is accepted") ||
        !check(right_later.has_comparable_timestamps && right_later.right_is_later,
               "right-after-left ordering is reported") ||
        !check(right_later.absolute_skew_us == 250,
               "absolute timestamp skew is reported")) {
        return EXIT_FAILURE;
    }

    const auto equal_timestamps = validator.evaluate(1000, monotonic_soe, 1000, monotonic_soe);
    if (!check(equal_timestamps.accepted(), "equal timestamps are within the skew limit") ||
        !check(!equal_timestamps.right_is_later && equal_timestamps.absolute_skew_us == 0,
               "equal timestamps do not report either camera as later")) {
        return EXIT_FAILURE;
    }

    const auto left_later = validator.evaluate(2000, monotonic_eof, 1800, monotonic_eof);
    if (!check(left_later.accepted(), "pair below skew limit is accepted") ||
        !check(!left_later.right_is_later && left_later.absolute_skew_us == 200,
               "left-after-right ordering is reported")) {
        return EXIT_FAILURE;
    }

    const auto too_far = validator.evaluate(1000, monotonic_soe, 1251, monotonic_soe);
    if (!check(too_far.status == StereoFramePairingStatus::SkewExceeded,
               "pair above skew limit is rejected") ||
        !check(too_far.has_comparable_timestamps && too_far.absolute_skew_us == 251,
               "rejected comparable pair retains skew measurement")) {
        return EXIT_FAILURE;
    }

    const auto unknown_kind = validator.evaluate(
        1000, metadata(FrameTimestampKind::Unknown, FrameTimestampSource::StartOfExposure),
        1001, monotonic_soe);
    if (!check(unknown_kind.status == StereoFramePairingStatus::NonComparableTimestampKind &&
               !unknown_kind.has_comparable_timestamps,
               "unknown timestamp kind is never compared")) {
        return EXIT_FAILURE;
    }

    const auto copied_kind = validator.evaluate(
        1000, metadata(FrameTimestampKind::Copied, FrameTimestampSource::StartOfExposure),
        1001, metadata(FrameTimestampKind::Copied, FrameTimestampSource::StartOfExposure));
    if (!check(copied_kind.status == StereoFramePairingStatus::NonComparableTimestampKind,
               "copied timestamp kind is not assumed to be a shared clock")) {
        return EXIT_FAILURE;
    }

    const auto unknown_source = validator.evaluate(
        1000, metadata(FrameTimestampKind::Monotonic, FrameTimestampSource::Unknown),
        1001, monotonic_soe);
    if (!check(unknown_source.status == StereoFramePairingStatus::UnknownTimestampSource,
               "unknown capture point is not compared")) {
        return EXIT_FAILURE;
    }

    const auto mismatched_source = validator.evaluate(
        1000, monotonic_soe, 1001, monotonic_eof);
    if (!check(mismatched_source.status == StereoFramePairingStatus::MismatchedTimestampSource,
               "SOE and EOF timestamps are not compared as equivalent")) {
        return EXIT_FAILURE;
    }

    std::cout << "Stereo frame pair validator tests passed\n";
    return EXIT_SUCCESS;
}
