#include "video/capture.h"

#include <cstdlib>
#include <iostream>

using namespace fpv_streamer;

int main() {
    VideoConfig video;
    video.device_path = "/dev/wbstreamer-no-such-camera-left";
    video.width = 64;
    video.height = 64;
    video.camera2_width = 64;
    video.camera2_height = 64;
    video.fps = 30;

    StereoConfig stereo;
    stereo.enable_stereo = true;
    stereo.enable_timestamp_pairing = true;
    stereo.max_pair_skew_us = 100;
    stereo.camera2_device = 987654;

    DualCameraManager manager(video, stereo);
    if (manager.initialize()) {
        std::cerr << "timestamp pairing accepted synthetic sample sources\n";
        return EXIT_FAILURE;
    }
    if (!manager.get_camera1() || !manager.get_camera2()) {
        std::cerr << "camera objects were not retained for diagnostics\n";
        return EXIT_FAILURE;
    }
    if (!manager.get_camera1()->is_using_sample_images() ||
        !manager.get_camera2()->is_using_sample_images()) {
        std::cerr << "test did not exercise sample fallback on both cameras\n";
        return EXIT_FAILURE;
    }

    manager.shutdown();
    std::cout << "DualCameraManager rejects successful sample fallback initialization\n";
    return EXIT_SUCCESS;
}
