#include "video/stereo_capture_policy.h"

#include <cstdlib>
#include <iostream>

using fpv_streamer::timestamp_pairing_sources_are_live;

int main() {
    // initialize() may return true even when a camera selected sample fallback.
    if (timestamp_pairing_sources_are_live(true, true, true, false)) return EXIT_FAILURE;
    if (timestamp_pairing_sources_are_live(true, false, true, true)) return EXIT_FAILURE;
    if (timestamp_pairing_sources_are_live(false, false, true, false)) return EXIT_FAILURE;
    if (!timestamp_pairing_sources_are_live(true, false, true, false)) return EXIT_FAILURE;

    std::cout << "Stereo capture source eligibility tests passed\n";
    return EXIT_SUCCESS;
}
