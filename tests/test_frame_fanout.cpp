#include "video/frame_fanout.h"

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace fpv_streamer;

namespace {
bool check(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << "\n";
    return condition;
}

VideoFrame make_frame(uint32_t sequence, uint8_t value) {
    VideoFrame frame(2, 2, 7, 1000 + sequence, sequence);
    frame.data = {value, value, value, value};
    return frame;
}

bool test_shared_snapshot_and_no_consumer_copy() {
    FrameFanout empty;
    const auto unused = make_frame(1, 1);
    if (!check(empty.publish(unused) == 0, "no-consumer publish has no deliveries") ||
        !check(empty.stats().snapshot_copies == 0, "no-consumer publish avoids pixel copy")) {
        return false;
    }

    FrameFanout fanout;
    auto first = fanout.subscribe(2, 16, FrameQueueOverflowPolicy::DropNewest);
    auto second = fanout.subscribe(2, 16, FrameQueueOverflowPolicy::DropNewest);
    auto source = make_frame(2, 22);
    if (!check(fanout.publish(source) == 2, "one snapshot is accepted by both consumers")) {
        return false;
    }

    source.data[0] = 99;
    const auto a = first->try_pop();
    const auto b = second->try_pop();
    return check(a && b, "both consumers receive a frame") &&
           check(a == b, "consumers share the same immutable snapshot") &&
           check(a->sequence == 2 && (*a->pixels == std::vector<uint8_t>{22, 22, 22, 22}),
                 "raw snapshot remains independent from later source mutation") &&
           check(fanout.stats().snapshot_copies == 1 &&
                 fanout.stats().accepted_deliveries == 2,
                 "fan-out statistics count one copy and two deliveries");
}

bool test_raw_and_processed_branches_are_independent() {
    FrameFanout raw_branch;
    FrameFanout processed_branch;
    auto raw_queue = raw_branch.subscribe(2, 8, FrameQueueOverflowPolicy::DropNewest);
    auto processed_queue = processed_branch.subscribe(2, 8, FrameQueueOverflowPolicy::DropNewest);

    auto working = make_frame(30, 30);
    if (!check(raw_branch.publish(working) == 1, "raw branch accepts captured frame")) {
        return false;
    }

    // Model an in-place transform on the legacy working VideoFrame.
    working.data[0] = 77;
    if (!check(processed_branch.publish(working) == 1,
               "processed branch accepts transformed frame")) {
        return false;
    }

    const auto raw = raw_queue->try_pop();
    const auto processed = processed_queue->try_pop();
    return check(raw && processed, "both branches receive their own snapshot") &&
           check(raw->sequence == processed->sequence &&
                 raw->capture_timestamp == processed->capture_timestamp,
                 "raw and processed branches preserve source identity") &&
           check((*raw->pixels)[0] == 30 && (*processed->pixels)[0] == 77,
                 "in-place transform cannot alter raw branch pixels") &&
           check(raw_branch.stats().snapshot_copies == 1 &&
                 processed_branch.stats().snapshot_copies == 1,
                 "branches maintain independent snapshot accounting");
}

bool test_slow_consumer_is_isolated() {
    FrameFanout fanout;
    auto slow = fanout.subscribe(1, 4, FrameQueueOverflowPolicy::DropOldest);
    auto fast = fanout.subscribe(3, 12, FrameQueueOverflowPolicy::DropNewest);

    if (!check(fanout.publish(make_frame(10, 10)) == 2, "first frame reaches both queues") ||
        !check(fanout.publish(make_frame(11, 11)) == 2, "second frame reaches both queues")) {
        return false;
    }

    const auto slow_latest = slow->try_pop();
    const auto fast_first = fast->try_pop();
    const auto fast_second = fast->try_pop();
    return check(slow_latest && slow_latest->sequence == 11,
                 "slow consumer keeps its newest frame") &&
           check(slow->stats().dropped_frames == 1,
                 "slow consumer records its own overflow") &&
           check(fast_first && fast_first->sequence == 10 &&
                 fast_second && fast_second->sequence == 11,
                 "fast consumer retains its independent FIFO history");
}

bool test_close_consumers_allows_resubscribe() {
    FrameFanout fanout;
    auto first = fanout.subscribe(2, 8, FrameQueueOverflowPolicy::DropNewest);
    std::atomic<bool> received{false};
    std::atomic<bool> exited{false};
    std::thread consumer([&] {
        const auto frame = first->wait_pop();
        received.store(frame && frame->sequence == 15);
        const auto end = first->wait_pop();
        exited.store(!end);
    });

    fanout.publish(make_frame(15, 15));
    fanout.close_consumers();
    consumer.join();

    if (!check(first->stats().closed, "producer shutdown closes existing consumer queue") ||
        !check(received.load(), "consumer drains accepted frame before shutdown") ||
        !check(exited.load(), "blocked consumer wakes and exits after queue drain") ||
        !check(fanout.stats().active_consumers == 0, "shutdown clears active subscriptions")) {
        return false;
    }

    auto restarted = fanout.subscribe(2, 8, FrameQueueOverflowPolicy::DropNewest);
    if (!check(fanout.publish(make_frame(16, 16)) == 1,
               "fan-out accepts a new subscription after producer restart")) {
        return false;
    }
    const auto frame = restarted->try_pop();
    return check(frame && frame->sequence == 16,
                 "new consumer receives frames after restart");
}

bool test_closed_consumer_and_fanout_shutdown() {
    FrameFanout fanout;
    auto queue = fanout.subscribe(2, 8, FrameQueueOverflowPolicy::DropNewest);
    queue->close();
    if (!check(fanout.publish(make_frame(20, 20)) == 0,
               "closed consumer receives no further frames") ||
        !check(fanout.stats().active_consumers == 0,
               "closed consumer is not counted as active")) {
        return false;
    }

    auto remaining = fanout.subscribe(2, 8, FrameQueueOverflowPolicy::DropNewest);
    fanout.publish(make_frame(21, 21));
    fanout.close();
    if (!check(remaining->stats().closed, "fan-out shutdown closes consumer queues")) {
        return false;
    }

    bool rejected = false;
    try {
        fanout.subscribe(1, 4, FrameQueueOverflowPolicy::DropNewest);
    } catch (const std::logic_error&) {
        rejected = true;
    }
    return check(rejected, "closed fan-out rejects new subscribers");
}
}

int main() {
    if (!test_shared_snapshot_and_no_consumer_copy() ||
        !test_raw_and_processed_branches_are_independent() ||
        !test_slow_consumer_is_isolated() ||
        !test_close_consumers_allows_resubscribe() ||
        !test_closed_consumer_and_fanout_shutdown()) {
        return EXIT_FAILURE;
    }
    std::cout << "Frame fan-out tests passed\n";
    return EXIT_SUCCESS;
}
