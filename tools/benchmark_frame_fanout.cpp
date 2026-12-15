#include "video/frame_fanout.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace fpv_streamer;

namespace {
using Clock = std::chrono::steady_clock;

struct BenchmarkResult {
    int width = 0;
    int height = 0;
    size_t consumers = 0;
    size_t iterations = 0;
    size_t payload_bytes = 0;
    double mean_us = 0.0;
    double p50_us = 0.0;
    double p95_us = 0.0;
    double p99_us = 0.0;
    double publish_frames_per_second = 0.0;
    double loop_frames_per_second = 0.0;
    double publish_copy_mib_per_second = 0.0;
    uint64_t snapshot_copies = 0;
    uint64_t accepted_deliveries = 0;
};

double percentile(const std::vector<double>& sorted, double p) {
    if (sorted.empty()) return 0.0;
    const size_t index = static_cast<size_t>(
        std::ceil(p * static_cast<double>(sorted.size()))) - 1;
    return sorted[std::min(index, sorted.size() - 1)];
}

BenchmarkResult run_case(int width, int height, size_t consumers, size_t iterations) {
    const size_t payload_bytes =
        static_cast<size_t>(width) * static_cast<size_t>(height) * 3u / 2u;

    VideoFrame frame(width, height, V4L2_PIX_FMT_YUV420, 0, 0);
    frame.data.resize(payload_bytes, 0x5a);

    FrameFanout fanout;
    std::vector<std::shared_ptr<BoundedFrameQueue>> queues;
    queues.reserve(consumers);
    for (size_t i = 0; i < consumers; ++i) {
        queues.push_back(fanout.subscribe(
            1, payload_bytes, FrameQueueOverflowPolicy::DropNewest));
    }

    std::vector<double> samples;
    samples.reserve(iterations);
    const auto total_start = Clock::now();

    for (size_t i = 0; i < iterations; ++i) {
        frame.sequence = static_cast<uint32_t>(i);
        frame.timestamp = static_cast<uint64_t>(i) * 16667u;

        const auto start = Clock::now();
        const size_t accepted = fanout.publish(frame);
        const auto finish = Clock::now();

        if (accepted != consumers) {
            throw std::runtime_error("fan-out accepted an unexpected number of deliveries");
        }
        samples.push_back(
            std::chrono::duration<double, std::micro>(finish - start).count());

        FrameSnapshotRef first;
        for (const auto& queue : queues) {
            FrameSnapshotRef snapshot = queue->try_pop();
            if (!snapshot || snapshot->sequence != i) {
                throw std::runtime_error("consumer did not receive the expected frame");
            }
            if (!first) {
                first = snapshot;
            } else if (first != snapshot) {
                throw std::runtime_error("consumers did not share one immutable snapshot");
            }
        }
    }

    const auto total_finish = Clock::now();
    const double elapsed_seconds =
        std::chrono::duration<double>(total_finish - total_start).count();

    std::sort(samples.begin(), samples.end());
    double sum = 0.0;
    for (double value : samples) sum += value;

    const FrameFanoutStats stats = fanout.stats();
    BenchmarkResult result;
    result.width = width;
    result.height = height;
    result.consumers = consumers;
    result.iterations = iterations;
    result.payload_bytes = payload_bytes;
    result.mean_us = sum / static_cast<double>(samples.size());
    result.p50_us = percentile(samples, 0.50);
    result.p95_us = percentile(samples, 0.95);
    result.p99_us = percentile(samples, 0.99);
    const double publish_seconds = sum / 1000000.0;
    result.publish_frames_per_second =
        publish_seconds > 0.0 ? static_cast<double>(iterations) / publish_seconds : 0.0;
    result.loop_frames_per_second =
        elapsed_seconds > 0.0 ? static_cast<double>(iterations) / elapsed_seconds : 0.0;
    result.publish_copy_mib_per_second =
        publish_seconds > 0.0
            ? (static_cast<double>(stats.snapshot_copies) *
               static_cast<double>(payload_bytes) / (1024.0 * 1024.0)) / publish_seconds
            : 0.0;
    result.snapshot_copies = stats.snapshot_copies;
    result.accepted_deliveries = stats.accepted_deliveries;
    return result;
}

size_t parse_iterations(int argc, char** argv) {
    if (argc < 2) return 100;
    char* end = nullptr;
    const unsigned long value = std::strtoul(argv[1], &end, 10);
    if (!end || *end != '\0' || value == 0 || value > 10000) {
        throw std::invalid_argument("iterations must be an integer from 1 to 10000");
    }
    return static_cast<size_t>(value);
}

void print(const BenchmarkResult& r) {
    std::cout << r.width << "x" << r.height << ","
              << r.consumers << ","
              << r.iterations << ","
              << r.payload_bytes << ","
              << std::fixed << std::setprecision(2)
              << r.mean_us << ","
              << r.p50_us << ","
              << r.p95_us << ","
              << r.p99_us << ","
              << r.publish_frames_per_second << ","
              << r.loop_frames_per_second << ","
              << r.publish_copy_mib_per_second << ","
              << r.snapshot_copies << ","
              << r.accepted_deliveries << "\n";
}
}

int main(int argc, char** argv) {
    try {
        const size_t iterations = parse_iterations(argc, argv);
        std::cout << "# FrameFanout microbenchmark; producer-side publish latency only\n";
        std::cout << "# No worker threads, capture, transforms, encoder, disk or network are included\n";
        std::cout << "# iterations=" << iterations << "\n";
        std::cout << "resolution,consumers,iterations,payload_bytes,mean_publish_us,p50_publish_us,p95_publish_us,p99_publish_us,publish_frames_per_second,loop_frames_per_second,publish_copy_MiB_per_second,snapshot_copies,accepted_deliveries\\n";

        const int resolutions[][2] = {
            {640, 480},
            {1280, 720},
            {1920, 1080},
            {3200, 1200}
        };
        for (const auto& resolution : resolutions) {
            for (size_t consumers : {size_t{0}, size_t{1}, size_t{2}}) {
                print(run_case(resolution[0], resolution[1], consumers, iterations));
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "frame fan-out benchmark: " << error.what() << "\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
