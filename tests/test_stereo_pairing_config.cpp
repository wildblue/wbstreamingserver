#include "config/config_manager.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using namespace fpv_streamer;

namespace {
bool check(bool ok, const char* message) {
    if (!ok) std::cerr << "FAIL: " << message << "\n";
    return ok;
}
}

int main() {
    ConfigManager defaults;
    if (!check(!defaults.get_stereo_config().enable_timestamp_pairing,
               "timestamp pairing is disabled by default") ||
        !check(!defaults.get_stereo_config().max_pair_skew_us.has_value(),
               "no implicit maximum timestamp skew is supplied")) return EXIT_FAILURE;

    const std::string input = "/tmp/wbstreamer-stereo-pairing-test.conf";
    const std::string output = "/tmp/wbstreamer-stereo-pairing-roundtrip.conf";
    {
        std::ofstream file(input);
        file << "stereo.enable=true\n"
             << "stereo.timestamp_pairing=true\n"
             << "stereo.max_pair_skew_us=0\n"
             << "stereo.pair_queue_capacity=7\n"
             << "stereo.pair_wait_timeout_ms=23\n";
    }
    ConfigManager configured;
    if (!check(configured.load_from_file(input), "pairing configuration parses")) return EXIT_FAILURE;
    const auto& stereo = configured.get_stereo_config();
    if (!check(stereo.enable_timestamp_pairing, "timestamp pairing opt-in parses") ||
        !check(stereo.max_pair_skew_us.has_value() && *stereo.max_pair_skew_us == 0,
               "zero skew is retained as an intentional exact-timestamp policy") ||
        !check(stereo.pair_queue_capacity == 7, "candidate queue capacity parses") ||
        !check(stereo.pair_wait_timeout_ms == 23, "consumer wait timeout parses independently")) return EXIT_FAILURE;
    if (!check(configured.save_to_file(output), "pairing configuration saves")) return EXIT_FAILURE;
    std::ifstream saved(output);
    const std::string content((std::istreambuf_iterator<char>(saved)), std::istreambuf_iterator<char>());
    if (!check(content.find("stereo.timestamp_pairing=true") != std::string::npos,
               "timestamp pairing opt-in round-trips") ||
        !check(content.find("stereo.max_pair_skew_us=0") != std::string::npos,
               "explicit zero skew round-trips") ||
        !check(content.find("stereo.pair_queue_capacity=7") != std::string::npos,
               "queue capacity round-trips") ||
        !check(content.find("stereo.pair_wait_timeout_ms=23") != std::string::npos,
               "consumer timeout round-trips")) return EXIT_FAILURE;

    const auto rejects_skew = [&](const std::string& value) {
        std::ofstream file(input, std::ios::trunc);
        file << "stereo.max_pair_skew_us=" << value << "\\n";
        file.close();
        ConfigManager invalid;
        return !invalid.load_from_file(input);
    };
    if (!check(rejects_skew("-1"), "negative skew is rejected") ||
        !check(rejects_skew("100us"), "trailing characters are rejected") ||
        !check(rejects_skew("18446744073709551616"), "uint64 overflow is rejected")) {
        std::remove(input.c_str());
        std::remove(output.c_str());
        return EXIT_FAILURE;
    }
    std::remove(input.c_str());
    std::remove(output.c_str());

    std::cout << "Stereo pairing configuration tests passed\n";
    return EXIT_SUCCESS;
}
