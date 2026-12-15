#include "video/frame_queue.h"

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

using namespace fpv_streamer;

namespace {
bool check(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << "\n";
    return condition;
}

FrameSnapshotRef make_frame(uint32_t sequence, size_t bytes, uint8_t value) {
    auto frame = std::make_shared<FrameSnapshot>();
    frame->sequence = sequence;
    frame->pixels = std::make_shared<const std::vector<uint8_t>>(bytes, value);
    return frame;
}

bool test_drop_newest_and_fifo() {
    BoundedFrameQueue queue(2, 8, FrameQueueOverflowPolicy::DropNewest);
    const auto a = make_frame(1, 4, 1);
    const auto b = make_frame(2, 4, 2);
    const auto c = make_frame(3, 4, 3);
    if (!check(queue.try_push(a), "drop-newest accepts first frame") ||
        !check(queue.try_push(b), "drop-newest accepts second frame") ||
        !check(!queue.try_push(c), "drop-newest rejects incoming frame at capacity")) {
        return false;
    }
    const auto before = queue.stats();
    if (!check(before.queued_frames == 2 && before.queued_bytes == 8,
               "count and byte budgets are enforced") ||
        !check(before.high_watermark_frames == 2 && before.high_watermark_bytes == 8,
               "high-water metrics are recorded") ||
        !check(before.dropped_frames == 1 && before.accepted_frames == 2,
               "drop and acceptance metrics are recorded")) {
        return false;
    }
    const auto first = queue.try_pop();
    const auto second = queue.try_pop();
    return check(first && first->sequence == 1, "FIFO returns oldest accepted frame first") &&
           check(second && second->sequence == 2, "FIFO returns second accepted frame") &&
           check(!queue.try_pop(), "empty try_pop is non-blocking");
}

bool test_drop_oldest() {
    BoundedFrameQueue queue(2, 8, FrameQueueOverflowPolicy::DropOldest);
    if (!check(queue.try_push(make_frame(10, 4, 10)), "drop-oldest accepts first") ||
        !check(queue.try_push(make_frame(11, 4, 11)), "drop-oldest accepts second") ||
        !check(queue.try_push(make_frame(12, 4, 12)), "drop-oldest accepts replacement")) {
        return false;
    }
    const auto stats = queue.stats();
    const auto first = queue.try_pop();
    const auto second = queue.try_pop();
    return check(stats.dropped_frames == 1 && stats.queued_frames == 2,
                 "drop-oldest counts evicted frame") &&
           check(first && first->sequence == 11, "drop-oldest removes stale head") &&
           check(second && second->sequence == 12, "drop-oldest retains newest frame");
}

bool test_byte_budget_and_oversized_frame() {
    BoundedFrameQueue newest(4, 5, FrameQueueOverflowPolicy::DropNewest);
    if (!check(newest.try_push(make_frame(20, 3, 20)), "byte budget accepts fitting frame") ||
        !check(!newest.try_push(make_frame(21, 3, 21)), "byte budget rejects overflow")) {
        return false;
    }
    const auto rejected = newest.stats();
    if (!check(rejected.queued_bytes == 3 && rejected.dropped_frames == 1,
               "byte-budget rejection leaves queue unchanged")) {
        return false;
    }

    BoundedFrameQueue oldest(4, 5, FrameQueueOverflowPolicy::DropOldest);
    if (!check(oldest.try_push(make_frame(30, 3, 30)), "drop-oldest byte queue accepts first") ||
        !check(oldest.try_push(make_frame(31, 3, 31)), "drop-oldest byte queue evicts to fit")) {
        return false;
    }
    const auto kept = oldest.try_pop();
    if (!check(kept && kept->sequence == 31, "byte overflow evicts oldest until frame fits") ||
        !check(!oldest.try_push(make_frame(32, 6, 32)), "single frame larger than budget is rejected")) {
        return false;
    }
    return check(oldest.stats().dropped_frames == 2,
                 "byte eviction and oversized frame are both counted");
}

bool test_invalid_and_close_behavior() {
    BoundedFrameQueue queue(2, 8, FrameQueueOverflowPolicy::DropNewest);
    if (!check(!queue.try_push({}), "null frame is rejected") ||
        !check(!queue.try_push(make_frame(40, 0, 0)), "frame without pixel bytes is rejected") ||
        !check(queue.try_push(make_frame(41, 4, 41)), "valid frame accepted before close")) {
        return false;
    }
    queue.close();
    if (!check(!queue.try_push(make_frame(42, 4, 42)), "closed queue rejects new frames")) {
        return false;
    }
    const auto drained = queue.wait_pop();
    const auto empty = queue.wait_pop();
    const auto stats = queue.stats();
    return check(drained && drained->sequence == 41, "closed queue still drains accepted frame") &&
           check(!empty, "closed and drained wait_pop returns empty") &&
           check(stats.closed && stats.rejected_frames == 3,
                 "invalid and closed pushes are counted as rejected");
}

bool test_wait_pop_drains_and_exits_after_close() {
    BoundedFrameQueue queue(2, 8, FrameQueueOverflowPolicy::DropNewest);
    std::atomic<uint32_t> received{0};
    std::thread consumer([&] {
        auto frame = queue.wait_pop();
        if (frame) received.store(frame->sequence);
        auto end = queue.wait_pop();
        if (end) received.store(999);
    });
    if (!check(queue.try_push(make_frame(50, 4, 50)), "producer enqueues frame for consumer")) {
        queue.close();
        consumer.join();
        return false;
    }
    queue.close();
    consumer.join();
    return check(received.load() == 50, "wait_pop returns queued frame and exits after close/drain");
}

bool test_invalid_limits() {
    bool zero_frames_rejected = false;
    bool zero_bytes_rejected = false;
    try {
        BoundedFrameQueue invalid(0, 8, FrameQueueOverflowPolicy::DropNewest);
    } catch (const std::invalid_argument&) {
        zero_frames_rejected = true;
    }
    try {
        BoundedFrameQueue invalid(2, 0, FrameQueueOverflowPolicy::DropNewest);
    } catch (const std::invalid_argument&) {
        zero_bytes_rejected = true;
    }
    return check(zero_frames_rejected && zero_bytes_rejected,
                 "zero queue limits are rejected at construction");
}

}

int main() {
    if (!test_drop_newest_and_fifo() ||
        !test_drop_oldest() ||
        !test_byte_budget_and_oversized_frame() ||
        !test_invalid_and_close_behavior() ||
        !test_invalid_limits() ||
        !test_wait_pop_drains_and_exits_after_close()) {
        return EXIT_FAILURE;
    }
    std::cout << "Bounded frame queue tests passed\n";
    return EXIT_SUCCESS;
}
