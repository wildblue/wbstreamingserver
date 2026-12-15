#include "video/stereo_capture_waiter.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>

using namespace fpv_streamer;

namespace {
bool check(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << "\\n";
    return condition;
}

std::unique_ptr<VideoFrame> make_frame(std::uint64_t timestamp, std::uint32_t sequence) {
    auto frame = std::make_unique<VideoFrame>(2, 2, 0, timestamp, sequence);
    frame->timestamp_metadata.kind = FrameTimestampKind::Monotonic;
    frame->timestamp_metadata.source = FrameTimestampSource::StartOfExposure;
    return frame;
}

class ScriptedSource final : public IVideoFrameSource {
public:
    ScriptedSource(int available_on_call, std::unique_ptr<VideoFrame> frame,
                   std::atomic<bool>* stop_on_first_call = nullptr)
        : available_on_call_(available_on_call), frame_(std::move(frame)),
          stop_on_first_call_(stop_on_first_call) {}

    std::unique_ptr<VideoFrame> try_capture_frame() override {
        ++calls_;
        if (stop_on_first_call_ && calls_ == 1) stop_on_first_call_->store(true);
        if (calls_ < available_on_call_ || !frame_) return nullptr;
        return std::move(frame_);
    }

    int calls() const { return calls_; }

private:
    int available_on_call_;
    std::unique_ptr<VideoFrame> frame_;
    std::atomic<bool>* stop_on_first_call_;
    int calls_ = 0;
};
}

int main() {
    const StereoCaptureWaiter waiter;
    {
        std::atomic<bool> stop{false};
        ScriptedSource left(1, make_frame(100, 1));
        ScriptedSource right(2, make_frame(101, 2));
        StereoCaptureCoordinator coordinator(left, right, 5, 2);
        auto pair = waiter.wait_for_pair(coordinator, std::chrono::milliseconds(50), stop);
        if (!check(pair.has_value(), "waiter returns a pair that becomes ready before timeout") ||
            !check(pair->left->sequence == 1 && pair->right->sequence == 2,
                   "waiter preserves the coordinator's selected frame ownership") ||
            !check(left.calls() == 2 && right.calls() == 2,
                   "waiter polls both sources on each pass")) return EXIT_FAILURE;
    }
    {
        std::atomic<bool> stop{false};
        ScriptedSource left(1, nullptr);
        ScriptedSource right(1, nullptr);
        StereoCaptureCoordinator coordinator(left, right, 5, 2);
        auto pair = waiter.wait_for_pair(coordinator, std::chrono::milliseconds(3), stop);
        if (!check(!pair.has_value(), "waiter returns no pair after the consumer timeout") ||
            !check(left.calls() > 0 && right.calls() > 0,
                   "timeout still polls both non-blocking sources")) return EXIT_FAILURE;
    }
    {
        std::atomic<bool> stop{true};
        ScriptedSource left(1, make_frame(100, 1));
        ScriptedSource right(1, make_frame(101, 2));
        StereoCaptureCoordinator coordinator(left, right, 5, 2);
        auto pair = waiter.wait_for_pair(coordinator, std::chrono::milliseconds(50), stop);
        if (!check(!pair.has_value(), "pre-requested stop cancels the wait") ||
            !check(left.calls() == 0 && right.calls() == 0,
                   "pre-requested stop avoids polling either source")) return EXIT_FAILURE;
    }
    {
        std::atomic<bool> stop{false};
        ScriptedSource left(10, nullptr, &stop);
        ScriptedSource right(10, nullptr);
        StereoCaptureCoordinator coordinator(left, right, 5, 2);
        auto pair = waiter.wait_for_pair(coordinator, std::chrono::milliseconds(50), stop);
        if (!check(!pair.has_value(), "stop requested during polling cancels the wait") ||
            !check(left.calls() == 1 && right.calls() == 1,
                   "both sources finish the current poll before cancellation returns")) return EXIT_FAILURE;
    }
    std::cout << "Stereo capture waiter tests passed\\n";
    return EXIT_SUCCESS;
}
