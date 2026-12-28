#include "video/stereo_capture_policy.h"

#include <cstdlib>
#include <iostream>

using fpv_streamer::timestamp_pairing_sources_are_live;

int main() {
    // initialize() may return true even when either camera selected sample fallback.
    if (timestamp_pairing_sources_are_live(true, true, true, false)) {
        std::cerr << "sample-backed left camera was accepted\n";
        return EXIT_FAILURE;
    }
    if (timestamp_pairing_sources_are_live(true, false, true, true)) {
        std::cerr << "sample-backed right camera was accepted\n";
        return EXIT_FAILURE;
    }
    if (timestamp_pairing_sources_are_live(true, true, true, true)) {
        std::cerr << "two sample-backed cameras were accepted\n";
        return EXIT_FAILURE;
    }
    if (timestamp_pairing_sources_are_live(false, false, true, false)) {
        std::cerr << "failed camera initialization was accepted\n";
        return EXIT_FAILURE;
    }
    if (!timestamp_pairing_sources_are_live(true, false, true, false)) {
        std::cerr << "two live initialized cameras were rejected\n";
        return EXIT_FAILURE;
    }

    std::cout << "Stereo capture source eligibility tests passed\n";
    return EXIT_SUCCESS;
}
