#include "video/stereo_frame_pairer.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>

using namespace fpv_streamer;

namespace {
bool check(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << "\n";
    return condition;
}

std::unique_ptr<VideoFrame> make_frame(
    std::uint64_t timestamp, std::uint32_t sequence,
    FrameTimestampKind kind = FrameTimestampKind::Monotonic,
    FrameTimestampSource source = FrameTimestampSource::StartOfExposure) {
    auto frame = std::make_unique<VideoFrame>(2, 2, 0,
                                               timestamp, sequence);
    frame->timestamp_metadata.kind = kind;
    frame->timestamp_metadata.source = source;
    return frame;
}
}

int main() {
    {
        StereoFramePairer pairer(10, 4);
        if (!check(pairer.push_left(make_frame(100, 1)), "left candidate accepted") ||
            !check(!pairer.try_pop_pair().has_value(), "one-sided queue cannot emit a pair") ||
            !check(pairer.push_right(make_frame(110, 2)), "right candidate accepted")) {
            return EXIT_FAILURE;
        }
        auto pair = pairer.try_pop_pair();
        if (!check(pair.has_value(), "exact skew boundary emits a pair") ||
            !check(pair->absolute_skew_us == 10, "pair reports exact skew") ||
            !check(pair->left->sequence == 1 && pair->right->sequence == 2,
                   "pair transfers original frame ownership")) {
            return EXIT_FAILURE;
        }
    }

    {
        StereoFramePairer pairer(0, 2);
        pairer.push_left(make_frame(500, 7));
        pairer.push_right(make_frame(500, 8));
        auto pair = pairer.try_pop_pair();
        if (!check(pair.has_value() && pair->absolute_skew_us == 0,
                   "equal timestamps pair at zero skew") ||
            !check(pair->left->timestamp_metadata.source == FrameTimestampSource::StartOfExposure,
                   "source metadata remains attached to transferred frame")) {
            return EXIT_FAILURE;
        }
    }

    {
        StereoFramePairer pairer(10, 4);
        pairer.push_left(make_frame(100, 1));
        pairer.push_left(make_frame(200, 2));
        pairer.push_right(make_frame(205, 3));
        auto pair = pairer.try_pop_pair();
        const auto stats = pairer.stats();
        if (!check(pair.has_value(), "newer left candidate pairs after stale discard") ||
            !check(pair->left->sequence == 2 && pair->right->sequence == 3,
                   "stale left candidate is not emitted") ||
            !check(stats.left_frames_dropped == 1,
                   "older left candidate drop is counted")) {
            return EXIT_FAILURE;
        }
    }

    {
        StereoFramePairer pairer(10, 4);
        pairer.push_left(make_frame(205, 1));
        pairer.push_right(make_frame(100, 2));
        pairer.push_right(make_frame(200, 3));
        auto pair = pairer.try_pop_pair();
        const auto stats = pairer.stats();
        if (!check(pair.has_value(), "newer right candidate pairs after stale discard") ||
            !check(pair->left->sequence == 1 && pair->right->sequence == 3,
                   "stale right candidate is not emitted") ||
            !check(stats.right_frames_dropped == 1,
                   "older right candidate drop is counted")) {
            return EXIT_FAILURE;
        }
    }

    {
        StereoFramePairer pairer(100, 4);
        pairer.push_left(make_frame(100, 1, FrameTimestampKind::Copied));
        pairer.push_right(make_frame(101, 2));
        if (!check(!pairer.try_pop_pair().has_value(),
                   "copied timestamp is not compared to monotonic timestamp")) {
            return EXIT_FAILURE;
        }
        auto stats = pairer.stats();
        if (!check(stats.non_comparable_candidates == 1 &&
                   stats.left_frames_dropped == 1 && stats.right_frames_dropped == 1,
                   "incomparable candidate pair is rejected and counted")) {
            return EXIT_FAILURE;
        }
    }

    {
        StereoFramePairer pairer(100, 2);
        pairer.push_left(make_frame(100, 1, FrameTimestampKind::Monotonic,
                                    FrameTimestampSource::Unknown));
        pairer.push_right(make_frame(101, 2));
        if (!check(!pairer.try_pop_pair().has_value(),
                   "unknown capture point is not compared")) {
            return EXIT_FAILURE;
        }
        auto stats = pairer.stats();
        if (!check(stats.non_comparable_candidates == 1,
                   "unknown capture point increments incomparable count")) {
            return EXIT_FAILURE;
        }
    }

    {
        StereoFramePairer pairer(100, 2);
        pairer.push_left(make_frame(100, 1, FrameTimestampKind::Monotonic,
                                    FrameTimestampSource::StartOfExposure));
        pairer.push_right(make_frame(101, 2, FrameTimestampKind::Monotonic,
                                     FrameTimestampSource::EndOfFrame));
        if (!check(!pairer.try_pop_pair().has_value(),
                   "mismatched capture points are not compared") ||
            !check(pairer.stats().non_comparable_candidates == 1,
                   "mismatched capture points are counted as incomparable")) {
            return EXIT_FAILURE;
        }
    }

    {
        StereoFramePairer pairer(100, 2);
        pairer.push_left(make_frame(1, 1));
        pairer.push_left(make_frame(2, 2));
        pairer.push_left(make_frame(3, 3));
        auto stats = pairer.stats();
        if (!check(stats.pending_left == 2 && stats.left_frames_dropped == 1,
                   "per-camera queue capacity is enforced")) {
            return EXIT_FAILURE;
        }
        pairer.push_right(make_frame(3, 4));
        auto pair = pairer.try_pop_pair();
        if (!check(pair.has_value() && pair->left->sequence == 2,
                   "queue overflow drops only the oldest pending candidate")) {
            return EXIT_FAILURE;
        }
    }

    std::cout << "Stereo frame pairer tests passed\n";
    return EXIT_SUCCESS;
}
