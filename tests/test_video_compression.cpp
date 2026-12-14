#include "video/compression.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << std::endl;
        std::exit(1);
    }
}

void test_contour_mask_type_and_threshold_values() {
    cv::Mat saliency(1, 3, CV_32FC1);
    saliency.at<float>(0, 0) = 0.6f;
    saliency.at<float>(0, 1) = 0.8f;
    saliency.at<float>(0, 2) = 1.2f;
    const cv::Mat mask = fpv_streamer::detail::make_contour_mask(saliency, 0.7);
    require(mask.type() == CV_8UC1, "contour mask must be CV_8UC1");
    require(mask.at<uint8_t>(0, 0) == 0, "values below threshold must be zero");
    require(mask.at<uint8_t>(0, 1) == 255, "values above threshold must be 255");
    require(mask.at<uint8_t>(0, 2) == 255, "high saliency must remain foreground");
}

void test_adaptive_compression_with_two_frames() {
    fpv_streamer::VideoConfig config;
    config.width = 320;
    config.height = 240;
    config.enable_region_compression = true;
    fpv_streamer::CompressionEngine engine(config);
    require(engine.initialize(), "compression engine initializes");

    const size_t y_size = static_cast<size_t>(config.width) * config.height;
    const size_t frame_size = y_size * 3 / 2;
    fpv_streamer::VideoFrame first(config.width, config.height, 0, 1, 1);
    fpv_streamer::VideoFrame second(config.width, config.height, 0, 2, 2);
    first.data.assign(frame_size, 128);
    second.data.assign(frame_size, 128);
    std::fill(first.data.begin(), first.data.begin() + y_size, 40);
    for (int y = 0; y < config.height; ++y) {
        for (int x = 0; x < config.width; ++x) {
            second.data[static_cast<size_t>(y) * config.width + x] =
                ((x / 16 + y / 16) % 2) ? 235 : 16;
        }
    }

    engine.process_frame(first);
    engine.process_frame(second);
    require(engine.get_frames_processed() == 2, "both synthetic frames processed");
    require(second.data.size() == frame_size, "processed I420 frame retains expected size");
    engine.stop();
}
} // namespace

int main() {
    test_contour_mask_type_and_threshold_values();
    test_adaptive_compression_with_two_frames();
    std::cout << "All video compression tests passed" << std::endl;
    return 0;
}
