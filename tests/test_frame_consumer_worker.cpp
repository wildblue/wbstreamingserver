#include "video/frame_consumer_worker.h"

#include <cstdlib>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <vector>

using namespace fpv_streamer;

namespace {
bool check(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << "\n";
    return condition;
}

FrameSnapshotRef make_snapshot(uint32_t sequence) {
    VideoFrame frame(2, 2, 7, 1000 + sequence, sequence);
    frame.data = {1, 2, 3, 4};
    return FrameSnapshot::copy_from(frame);
}

bool test_worker_drains_queue_on_stop() {
    auto queue = std::make_shared<BoundedFrameQueue>(
        4, 16, FrameQueueOverflowPolicy::DropNewest);
    std::mutex seen_mutex;
    std::vector<uint32_t> seen;

    FrameConsumerWorker worker(queue, [&](const FrameSnapshotRef& frame) {
        std::lock_guard<std::mutex> lock(seen_mutex);
        seen.push_back(frame->sequence);
    });

    if (!check(worker.start(), "worker starts once") ||
        !check(!worker.start(), "worker rejects a second start")) {
        return false;
    }

    queue->try_push(make_snapshot(1));
    queue->try_push(make_snapshot(2));
    queue->try_push(make_snapshot(3));
    worker.stop();

    const auto stats = worker.stats();
    return check(seen == std::vector<uint32_t>{1, 2, 3},
                 "stop drains accepted frames in FIFO order") &&
           check(stats.processed_frames == 3 && stats.failed_frames == 0,
                 "worker reports successful processing") &&
           check(stats.last_sequence == 3 && stats.started && stats.stopped,
                 "worker reports lifecycle and last sequence") &&
           check(queue->stats().closed, "stop closes its consumer queue");
}

bool test_handler_failure_is_isolated() {
    auto queue = std::make_shared<BoundedFrameQueue>(
        4, 16, FrameQueueOverflowPolicy::DropNewest);
    std::mutex mutex;
    std::vector<uint32_t> successful;
    std::vector<uint32_t> errors;

    FrameConsumerWorker worker(
        queue,
        [&](const FrameSnapshotRef& frame) {
            if (frame->sequence == 2) {
                throw std::runtime_error("synthetic sink failure");
            }
            std::lock_guard<std::mutex> lock(mutex);
            successful.push_back(frame->sequence);
        },
        [&](uint32_t sequence, std::exception_ptr error) {
            std::lock_guard<std::mutex> lock(mutex);
            if (error) errors.push_back(sequence);
            throw std::runtime_error("error observer failure");
        });

    worker.start();
    queue->try_push(make_snapshot(1));
    queue->try_push(make_snapshot(2));
    queue->try_push(make_snapshot(3));
    worker.stop();

    const auto stats = worker.stats();
    return check(successful == std::vector<uint32_t>{1, 3},
                 "one sink exception does not stop later frames") &&
           check(errors == std::vector<uint32_t>{2},
                 "error observer receives failed source sequence") &&
           check(stats.processed_frames == 2 && stats.failed_frames == 1,
                 "worker accounts for sink failures") &&
           check(stats.last_sequence == 3,
                 "last successful frame sequence is retained");
}

bool test_stop_before_start_is_terminal() {
    auto queue = std::make_shared<BoundedFrameQueue>(
        1, 4, FrameQueueOverflowPolicy::DropNewest);
    FrameConsumerWorker worker(queue, [](const FrameSnapshotRef&) {});
    worker.stop();

    return check(!worker.start(), "stopped worker cannot start later") &&
           check(queue->stats().closed, "stop-before-start closes queue") &&
           check(worker.stats().stopped && !worker.stats().started,
                 "stop-before-start reports terminal state");
}

bool test_external_queue_close_wakes_worker() {
    auto queue = std::make_shared<BoundedFrameQueue>(
        1, 4, FrameQueueOverflowPolicy::DropNewest);
    FrameConsumerWorker worker(queue, [](const FrameSnapshotRef&) {});
    worker.start();
    queue->close();
    worker.stop();
    return check(worker.stats().stopped,
                 "external queue close wakes and terminates worker");
}
}

int main() {
    if (!test_worker_drains_queue_on_stop() ||
        !test_handler_failure_is_isolated() ||
        !test_stop_before_start_is_terminal() ||
        !test_external_queue_close_wakes_worker()) {
        return EXIT_FAILURE;
    }
    std::cout << "Frame consumer worker tests passed\n";
    return EXIT_SUCCESS;
}
