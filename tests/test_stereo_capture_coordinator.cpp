#include "video/stereo_capture_coordinator.h"

#include <cstdint>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <memory>
#include <utility>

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

class FakeFrameSource final : public IVideoFrameSource {
public:
    void enqueue(std::unique_ptr<VideoFrame> frame) {
        frames_.push_back(std::move(frame));
    }

    std::unique_ptr<VideoFrame> try_capture_frame() override {
        ++calls_;
        if (frames_.empty()) return nullptr;
        auto frame = std::move(frames_.front());
        frames_.pop_front();
        return frame;
    }

    std::size_t calls() const { return calls_; }

private:
    std::deque<std::unique_ptr<VideoFrame>> frames_;
    std::size_t calls_ = 0;
};
}

int main() {
    {
        FakeFrameSource left;
        FakeFrameSource right;
        StereoCaptureCoordinator coordinator(left, right, 5, 3);

        left.enqueue(make_frame(100, 1));
        auto first = coordinator.poll_once();
        if (!check(!first.has_value(), "left-only availability does not emit a pair") ||
            !check(left.calls() == 1 && right.calls() == 1,
                   "both sources are polled when only left has a frame")) {
            return EXIT_FAILURE;
        }

        right.enqueue(make_frame(105, 2));
        auto second = coordinator.poll_once();
        if (!check(second.has_value(), "right frame pairs with pending left candidate") ||
            !check(second->left->sequence == 1 && second->right->sequence == 2,
                   "coordinator transfers original frame ownership") ||
            !check(second->absolute_skew_us == 5, "coordinator preserves measured skew")) {
            return EXIT_FAILURE;
        }
    }

    {
        FakeFrameSource left;
        FakeFrameSource right;
        StereoCaptureCoordinator coordinator(left, right, 5, 3);

        right.enqueue(make_frame(200, 1));
        if (!check(!coordinator.poll_once().has_value(),
                   "right-only availability does not emit a pair")) {
            return EXIT_FAILURE;
        }
        left.enqueue(make_frame(203, 2));
        auto pair = coordinator.poll_once();
        if (!check(pair.has_value() && pair->left->sequence == 2 &&
                   pair->right->sequence == 1,
                   "left frame pairs with pending right candidate")) {
            return EXIT_FAILURE;
        }
    }

    {
        FakeFrameSource left;
        FakeFrameSource right;
        StereoCaptureCoordinator coordinator(left, right, 10, 3);

        left.enqueue(make_frame(100, 1));
        left.enqueue(make_frame(200, 2));
        right.enqueue(make_frame(205, 3));

        if (!check(!coordinator.poll_once().has_value(),
                   "first stale candidate is discarded without blocking")) {
            return EXIT_FAILURE;
        }
        auto pair = coordinator.poll_once();
        if (!check(pair.has_value() && pair->left->sequence == 2 &&
                   pair->right->sequence == 3,
                   "coordinator retries newer candidate against pending frame") ||
            !check(coordinator.stats().left_frames_dropped == 1,
                   "coordinator exposes pairer drop counters")) {
            return EXIT_FAILURE;
        }
    }

    {
        FakeFrameSource left;
        FakeFrameSource right;
        StereoCaptureCoordinator coordinator(left, right, 100, 2);
        left.enqueue(make_frame(10, 1, FrameTimestampKind::Copied));
        right.enqueue(make_frame(11, 2));

        if (!check(!coordinator.poll_once().has_value(),
                   "incomparable timestamps do not produce a pair") ||
            !check(coordinator.stats().non_comparable_candidates == 1,
                   "incomparable timestamp rejection is observable")) {
            return EXIT_FAILURE;
        }
    }

    {
        FakeFrameSource left;
        FakeFrameSource right;
        StereoCaptureCoordinator coordinator(left, right, 100, 2);

        if (!check(!coordinator.poll_once().has_value(),
                   "empty sources produce no pair") ||
            !check(left.calls() == 1 && right.calls() == 1,
                   "empty poll still advances both sources")) {
            return EXIT_FAILURE;
        }
    }

    std::cout << "Stereo capture coordinator tests passed\n";
    return EXIT_SUCCESS;
}
