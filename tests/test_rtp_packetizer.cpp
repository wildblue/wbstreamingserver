#include "streaming/h264_rtp_packetizer.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

using fpv_streamer::rtp::H264PayloadPacket;
using fpv_streamer::rtp::make_rtp_packet;
using fpv_streamer::rtp::packetize_h264_annexb;

namespace {
int failures = 0;
void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}
}

int main() {
    // Mixed 4-byte and 3-byte start codes; marker belongs only to the last NAL.
    std::vector<uint8_t> mixed = {
        0,0,0,1, 0x67,0x42,0x00,0x1e,
        0,0,1, 0x68,0xce,0x06
    };
    std::vector<H264PayloadPacket> packets;
    std::string error;
    check(packetize_h264_annexb(mixed, packets, &error), "mixed Annex-B start codes accepted");
    check(packets.size() == 2, "two NAL units produce two single-NAL packets");
    if (packets.size() == 2) {
        check(!packets[0].marker, "first NAL marker is clear");
        check(packets[1].marker, "last NAL marker is set");
        check(packets[0].payload[0] == 0x67, "first NAL header preserved");
        check(packets[1].payload[0] == 0x68, "second NAL header preserved");
    }

    // One large NAL forces FU-A fragmentation. Reassemble payload bytes and
    // verify start/end bits and exact preservation of the original NAL body.
    std::vector<uint8_t> large = {0,0,0,1,0x65};
    for (size_t i = 0; i < 2500; ++i) large.push_back(static_cast<uint8_t>((i % 251) + 1));
    check(packetize_h264_annexb(large, packets, &error), "large NAL packetizes");
    check(packets.size() == 3, "large NAL becomes three FU-A packets at 1200-byte MTU");
    std::vector<uint8_t> reconstructed;
    if (packets.size() == 3) {
        for (size_t i = 0; i < packets.size(); ++i) {
            const auto& p = packets[i];
            check(p.payload.size() <= 1188, "RTP payload respects 1200-byte packet ceiling");
            check((p.payload[0] & 0x1f) == 28, "fragment uses FU-A indicator");
            const uint8_t fu = p.payload[1];
            check(((fu & 0x80) != 0) == (i == 0), "FU-A start bit only on first fragment");
            check(((fu & 0x40) != 0) == (i + 1 == packets.size()), "FU-A end bit only on final fragment");
            check(p.marker == (i + 1 == packets.size()), "marker only on final access-unit packet");
            reconstructed.insert(reconstructed.end(), p.payload.begin() + 2, p.payload.end());
        }
        check(reconstructed.size() == large.size() - 5, "FU-A reconstruction has original body size");
        check(std::equal(reconstructed.begin(), reconstructed.end(), large.begin() + 5),
              "FU-A reconstruction preserves all NAL bytes after header");
    }

    // RTP header fields and 16-bit sequence-number wrap.
    H264PayloadPacket tiny{{0x65,0xaa}, true};
    const auto last = make_rtp_packet(tiny, 65535, 0x12345678, 0x90abcdef);
    const auto wrapped = make_rtp_packet(tiny, static_cast<uint16_t>(65535 + 1), 0x12345678, 0x90abcdef);
    check(last.size() == 14 && last[0] == 0x80 && last[1] == 0x80 + 96,
          "RTP v2 header and marker/payload type encoded");
    check(last[2] == 0xff && last[3] == 0xff, "sequence 65535 encoded");
    check(wrapped[2] == 0 && wrapped[3] == 0, "sequence wraps to zero");
    check(last[4] == 0x12 && last[7] == 0x78, "timestamp encoded big-endian");
    check(last[8] == 0x90 && last[11] == 0xef, "SSRC encoded big-endian");

    check(!packetize_h264_annexb({0x65,0xaa}, packets, &error),
          "raw NAL without Annex-B start code rejected");
    check(packets.empty(), "failed packetization clears partial output");
    check(!packetize_h264_annexb({0,0,1,0x80}, packets, &error),
          "forbidden-zero-bit NAL rejected");
    check(!packetize_h264_annexb(mixed, packets, &error, 13),
          "packet-size limit too small for FU-A rejected");

    if (failures != 0) {
        std::cerr << failures << " RTP packetizer test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "PASS: RTP/H.264 packetizer unit tests\n";
    return EXIT_SUCCESS;
}
